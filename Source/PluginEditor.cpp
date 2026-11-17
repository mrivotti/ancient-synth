#include "PluginEditor.h"
#include "Presets.h"

AncientSynthEditor::AncientSynthEditor (AncientSynthProcessor& p)
    : AudioProcessorEditor (&p),
      synth (p),
      envGraph (p.apvts, ancient::theme::phosphor),
      mpeKeyboard (p),
      mpeZone (p)
{
    setLookAndFeel (&laf);

    // Fit the design to the primary display's usable area. Only ever shrinks, never
    // enlarges past the design size. The margins leave room for the window frame and
    // for the Dock, which the usable area can still include on macOS.
    constexpr float fitMarginWidth = 40.0f;
    constexpr float fitMarginHeight = 120.0f;

    float scale = 1.0f;
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = display->userBounds;
        const float fitWidth  = (area.getWidth() - fitMarginWidth) / (float) designWidth;
        const float fitHeight = (area.getHeight() - fitMarginHeight) / (float) designHeight;
        scale = juce::jmin (1.0f, fitWidth, fitHeight);
    }

    // The editor itself must not be transformed, so the controls go in a scaled child.
    canvas.setTransform (juce::AffineTransform::scale (scale));
    addAndMakeVisible (canvas);

    canvas.addAndMakeVisible (title);

    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setFont (ancient::theme::mono (13.0f));
    presetLabel.setColour (juce::Label::textColourId, ancient::theme::phosphor);
    canvas.addAndMakeVisible (presetLabel);

    presetBox.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
    presetBox.setColour (juce::ComboBox::textColourId, ancient::theme::text);
    presetBox.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
    presetBox.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);

    // Search narrows the dropdown to the presets whose names contain the text.
    presetSearch.setTextToShowWhenEmpty ("search presets", ancient::theme::text.withAlpha (0.4f));
    presetSearch.setFont (ancient::theme::mono (13.0f));
    presetSearch.setColour (juce::TextEditor::backgroundColourId, ancient::theme::box.brighter (0.05f));
    presetSearch.setColour (juce::TextEditor::textColourId, ancient::theme::text);
    presetSearch.setColour (juce::TextEditor::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
    presetSearch.onTextChange = [this] { refreshPresetList(); };
    canvas.addAndMakeVisible (presetSearch);

    // < and > step through the presets one at a time, as the arrow keys do.
    for (auto* button : { &presetPrev, &presetNext })
    {
        button->setColour (juce::TextButton::buttonColourId, ancient::theme::box.brighter (0.05f));
        button->setColour (juce::TextButton::buttonOnColourId, ancient::theme::phosphor.darker (0.55f));
        button->setColour (juce::TextButton::textColourOffId, ancient::theme::text);
        button->setColour (juce::TextButton::textColourOnId, ancient::theme::background);
    }
    presetPrev.setButtonText ("<");
    presetNext.setButtonText (">");
    presetPrev.onClick = [this] { stepPreset (false); };
    presetNext.onClick = [this] { stepPreset (true); };
    canvas.addAndMakeVisible (presetPrev);
    canvas.addAndMakeVisible (presetNext);

    // Left and right arrows step through the presets, so the editor needs the keyboard.
    setWantsKeyboardFocus (true);

    refreshPresetList();
    startTimerHz (10);

    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedId() - 1;
        if (index >= 0)
            synth.loadPreset (index);
    };
    canvas.addAndMakeVisible (presetBox);


    // Each wave gets its own section colour from the ancient-fx palette.

    for (int i = 0; i < ancient::numOscs; ++i)
    {
        oscPanels.push_back (std::make_unique<OscPanel> (p, i, ancient::theme::waveColour (i)));
        canvas.addAndMakeVisible (*oscPanels.back());

        filterPanels.push_back (std::make_unique<FilterPanel> (p, i, ancient::theme::filterColour (i)));
        canvas.addAndMakeVisible (*filterPanels.back());
    }

    canvas.addAndMakeVisible (envGraph);

    // The modulation column: a panel per source, with a tab for each. The tabs show one panel at a time.
    // The panels hold the processor by pointer, which outlives the editor.
    AncientSynthProcessor* proc = &p;
    constexpr int historyLength = 96;

    for (int l = 0; l < ancient::numLfos; ++l)
    {
        lfoPanels.push_back (std::make_unique<LfoPanel> (p, l, [this, l] (juce::Point<int> pos, bool dropped)
                                                             { sourceDragged (pos, dropped, l); }));
        canvas.addAndMakeVisible (*lfoPanels.back());
        sourcePanels.push_back (lfoPanels.back().get());
        highlightPanel[l] = [p = lfoPanels.back().get()] (const juce::String& id) { p->highlightTarget (id); };
    }

    for (int i = 0; i < ancient::numRandoms; ++i)
    {
        const int s = ancient::randomSource (i);
        const juce::Colour c = sourceColour (s);

        // The preview traces the last few values the source has produced.
        auto history = std::make_shared<std::vector<float>> ((size_t) historyLength, 0.0f);
        auto head = std::make_shared<int> (0);

        auto tile = std::make_unique<SourceTile> (c, "DRAG ONTO A KNOB",
            [this, s] (juce::Point<int> pos, bool dropped) { sourceDragged (pos, dropped, s); },
            [proc, s, history, head]
            {
                (*history)[(size_t) *head] = proc->sourceOut[(size_t) s].load();
                *head = (*head + 1) % historyLength;
            },
            [history, head, c] (juce::Graphics& g, juce::Rectangle<float> wave)
            {
                juce::Path path;
                for (int k = 0; k < historyLength; ++k)
                {
                    const float x = wave.getX() + wave.getWidth() * (float) k / (float) (historyLength - 1);
                    const float v = (*history)[(size_t) ((*head + k) % historyLength)];
                    const float y = wave.getCentreY() - v * wave.getHeight() * 0.45f;
                    if (k == 0) path.startNewSubPath (x, y);
                    else        path.lineTo (x, y);
                }
                g.setColour (c);
                g.strokePath (path, juce::PathStrokeType (1.6f));
            });

        std::vector<std::unique_ptr<juce::Component>> controls;
        controls.push_back (std::make_unique<ParamRow> (p.apvts, ancient::randomRateId (i), "RATE", c,
                                                        [] (double v) { return juce::String (v, 2) + " Hz"; }));
        controls.push_back (std::make_unique<ParamRow> (p.apvts, ancient::randomSmoothId (i), "SMOOTH", c,
                                                        [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; }));

        randomPanels.push_back (std::make_unique<SourcePanel> (p, s, ancient::sourceName (s), std::move (tile),
                                                               std::move (controls), nullptr));
        canvas.addAndMakeVisible (*randomPanels.back());
        sourcePanels.push_back (randomPanels.back().get());
        highlightPanel[s] = [p = randomPanels.back().get()] (const juce::String& id) { p->highlightTarget (id); };
    }

    for (int i = 0; i < ancient::numAdsrs; ++i)
    {
        const int s = ancient::adsrSource (i);
        const juce::Colour c = sourceColour (s);

        // The preview draws the envelope from its sliders, with a bar at the live level.
        auto tile = std::make_unique<SourceTile> (c, "DRAG ONTO A KNOB",
            [this, s] (juce::Point<int> pos, bool dropped) { sourceDragged (pos, dropped, s); },
            nullptr,
            [proc, i, s, c] (juce::Graphics& g, juce::Rectangle<float> wave)
            {
                const float delay   = proc->apvts.getRawParameterValue (ancient::adsrDelayId (i))->load();
                const float attack  = proc->apvts.getRawParameterValue (ancient::adsrAttackId (i))->load();
                const float decay   = proc->apvts.getRawParameterValue (ancient::adsrDecayId (i))->load();
                const float sustain = proc->apvts.getRawParameterValue (ancient::adsrSustainId (i))->load();
                const float release = proc->apvts.getRawParameterValue (ancient::adsrReleaseId (i))->load();
                const float level   = proc->sourceOut[(size_t) s].load();

                // Segment widths follow the times. The sustain hold takes a fixed share of the width.
                constexpr float holdShare = 0.2f;
                const float total = std::max (delay + attack + decay + release, 0.001f);
                const float wDel = (1.0f - holdShare) * delay / total;
                const float wA = (1.0f - holdShare) * attack / total;
                const float wD = (1.0f - holdShare) * decay / total;
                const float x0 = wave.getX(), w = wave.getWidth();
                auto yFor = [&wave] (float v) { return wave.getBottom() - v * wave.getHeight(); };

                // The delay is flat at zero before the attack starts.
                juce::Path path;
                path.startNewSubPath (x0, yFor (0.0f));
                path.lineTo (x0 + w * wDel, yFor (0.0f));
                path.lineTo (x0 + w * (wDel + wA), yFor (1.0f));
                path.lineTo (x0 + w * (wDel + wA + wD), yFor (sustain));
                path.lineTo (x0 + w * (wDel + wA + wD + holdShare), yFor (sustain));
                path.lineTo (x0 + w, yFor (0.0f));

                g.setColour (c);
                g.strokePath (path, juce::PathStrokeType (1.6f));
                g.fillRect (juce::Rectangle<float> (x0 - 6.0f, yFor (level), 4.0f, 2.0f));
            });

        // HOLD runs the envelope while it is pressed, and releases it when let go.
        auto hold = std::make_unique<juce::TextButton> ("HOLD");
        hold->setColour (juce::TextButton::buttonColourId, ancient::theme::box.brighter (0.05f));
        hold->setColour (juce::TextButton::buttonOnColourId, c.darker (0.55f));
        hold->setColour (juce::TextButton::textColourOffId, ancient::theme::text);
        hold->setColour (juce::TextButton::textColourOnId, ancient::theme::background);
        hold->onStateChange = [proc, i, btn = hold.get()] { proc->setAdsrGate (i, btn->isDown()); };

        std::vector<std::unique_ptr<juce::Component>> controls;
        controls.push_back (std::make_unique<ParamRow> (p.apvts, ancient::adsrDelayId (i), "DELAY", c,
                                                        [] (double v) { return juce::String (v, 2) + " s"; }));
        controls.push_back (std::make_unique<ParamRow> (p.apvts, ancient::adsrAttackId (i), "ATTACK", c,
                                                        [] (double v) { return juce::String (v, 2) + " s"; }));
        controls.push_back (std::make_unique<ParamRow> (p.apvts, ancient::adsrDecayId (i), "DECAY", c,
                                                        [] (double v) { return juce::String (v, 2) + " s"; }));
        controls.push_back (std::make_unique<ParamRow> (p.apvts, ancient::adsrSustainId (i), "SUSTAIN", c,
                                                        [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; }));
        controls.push_back (std::make_unique<ParamRow> (p.apvts, ancient::adsrReleaseId (i), "RELEASE", c,
                                                        [] (double v) { return juce::String (v, 2) + " s"; }));

        adsrPanels.push_back (std::make_unique<SourcePanel> (p, s, ancient::sourceName (s), std::move (tile),
                                                             std::move (controls), std::move (hold)));
        canvas.addAndMakeVisible (*adsrPanels.back());
        sourcePanels.push_back (adsrPanels.back().get());
        highlightPanel[s] = [p = adsrPanels.back().get()] (const juce::String& id) { p->highlightTarget (id); };
    }

    // Tabs: LFO 1-3, then RND 1-3, then ADSR 1-3, each in its colour.
    for (int s = 0; s < ancient::numSources; ++s)
    {
        auto& tab = sourceTabs[s];
        tab.setButtonText (shortSourceName (s));
        tab.setColour (juce::TextButton::buttonColourId, ancient::theme::box.brighter (0.05f));
        tab.setColour (juce::TextButton::buttonOnColourId, sourceColour (s).darker (0.55f));
        tab.setColour (juce::TextButton::textColourOffId, ancient::theme::text);
        tab.setColour (juce::TextButton::textColourOnId, ancient::theme::text);
        tab.onClick = [this, s] { showSource (s); };
        canvas.addAndMakeVisible (tab);
    }
    showSource (0);

    // The effects page, and the tabs in the top right that choose between the synth and the effects.
    voicePanel = std::make_unique<VoicePanel> (p);
    canvas.addAndMakeVisible (*voicePanel);

    effectsPage = std::make_unique<EffectsPage> (p);
    canvas.addChildComponent (*effectsPage);

    synthTab.setButtonText ("SYNTH");
    effectsTab.setButtonText ("EFFECTS");
    for (auto* tab : { &synthTab, &effectsTab })
    {
        tab->setColour (juce::TextButton::buttonColourId, ancient::theme::box.brighter (0.05f));
        tab->setColour (juce::TextButton::buttonOnColourId, ancient::theme::phosphor.darker (0.55f));
        tab->setColour (juce::TextButton::textColourOffId, ancient::theme::text);
        tab->setColour (juce::TextButton::textColourOnId, ancient::theme::text);
    }
    synthTab.onClick = [this] { showPage (0); };
    effectsTab.onClick = [this] { showPage (1); };
    canvas.addAndMakeVisible (synthTab);
    canvas.addAndMakeVisible (effectsTab);
    showPage (0);
    canvas.addAndMakeVisible (mpeKeyboard);
    canvas.addAndMakeVisible (mpeZone);

    const std::pair<const char*, const char*> bottom[] {
        { "amp_attack",  "Attack" },
        { "amp_decay",   "Decay" },
        { "amp_sustain", "Sustain" },
        { "amp_release", "Release" },
        { "master",      "Master" },
    };

    for (const auto& [id, caption] : bottom)
    {
        bottomKnobs.push_back (std::make_unique<Knob> (p, id, caption, ancient::theme::phosphor));
        canvas.addAndMakeVisible (*bottomKnobs.back());
    }

    // Every knob an LFO can be dropped on: the wave knobs, then the envelope and master.
    for (auto& panel : oscPanels)
        panel->gatherKnobs (modKnobs);
    for (auto& panel : filterPanels)
        panel->gatherKnobs (modKnobs);
    for (auto& knob : bottomKnobs)
        modKnobs.push_back (knob.get());
    mpeZone.gatherKnobs (modKnobs);

    // A click on a knob's automator chip opens that automator's panel.
    for (auto* knob : modKnobs)
        knob->onChipClicked = [this] (int source, const juce::String& id)
        {
            showSource (source);
            highlightPanel[source] (id);
        };

    // The scanline overlay goes on top of everything.
    addAndMakeVisible (overlay);

    // Set the size last: this runs resized(), which needs all children in place.
    setSize (juce::roundToInt ((float) designWidth * scale),
             juce::roundToInt ((float) designHeight * scale));
}

AncientSynthEditor::~AncientSynthEditor()
{
    stopTimer();
    // The look and feel is a member, so detach it before it is destroyed.
    setLookAndFeel (nullptr);
}

// Follows the LFO tile's pointer: highlights the knob under it, and assigns the LFO on release.
// Shows the synth (0) or the effects (1). Every synth control hides with the synth page.
void AncientSynthEditor::showPage (int pageIndex)
{
    page = pageIndex;
    const bool synthOn = pageIndex == 0;

    for (auto& panel : oscPanels)
        panel->setVisible (synthOn);
    for (auto& panel : filterPanels)
        panel->setVisible (synthOn);
    envGraph.setVisible (synthOn);
    for (auto& knob : bottomKnobs)
        knob->setVisible (synthOn);
    mpeKeyboard.setVisible (synthOn);
    mpeZone.setVisible (synthOn);
    voicePanel->setVisible (synthOn);
    for (auto& tab : sourceTabs)
        tab.setVisible (synthOn);

    // The automator panels keep their own selection, so the synth page shows the selected ones.
    if (synthOn)
        showSource (firstOfType (0) + typeSelection[0]);
    else
        for (auto* panel : sourcePanels)
            panel->setVisible (false);

    effectsPage->setVisible (! synthOn);
    synthTab.setToggleState (synthOn, juce::dontSendNotification);
    effectsTab.setToggleState (! synthOn, juce::dontSendNotification);
}

// Selects a source within its type. Each type keeps its own selection, so every group shows one panel.
void AncientSynthEditor::showSource (int sourceIndex)
{
    // Switching panels clears every highlighted row. A chip click highlights its row after this.
    for (auto& highlight : highlightPanel)
        if (highlight)
            highlight ({});

    const int type = typeOf (sourceIndex);
    typeSelection[type] = sourceIndex - firstOfType (type);

    for (int s = 0; s < ancient::numSources; ++s)
    {
        const int t = typeOf (s);
        const bool selected = s == firstOfType (t) + typeSelection[t];
        sourcePanels[(size_t) s]->setVisible (selected);
        // Set every tab explicitly, so exactly the selected one of each type is lit.
        sourceTabs[s].setToggleState (selected, juce::dontSendNotification);
    }
}

void AncientSynthEditor::sourceDragged (juce::Point<int> screenPos, bool dropped, int sourceIndex)
{
    AncientSynthEditor::Knob* target = nullptr;
    for (auto* knob : modKnobs)
        if (knob->containsScreenPoint (screenPos))
        {
            target = knob;
            break;
        }


    for (auto* knob : modKnobs)
        knob->setDropHighlight (knob == target && ! dropped);

    if (dropped && target != nullptr)
        target->assignSource (sourceIndex);
}

// Fills the dropdown with the presets that pass the filter and selects the loaded
// one. Item IDs are the preset's index in presetList plus one, so onChange can look
// the preset up directly.
void AncientSynthEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    visiblePresets.clear();

    const int current = synth.getCurrentProgram();
    const auto search = presetSearch.getText().trim();
    bool currentShown = false;

    for (int i = 0; i < ancient::numPresets; ++i)
    {
        const auto name = synth.getProgramName (i);
        if (search.isNotEmpty() && ! name.containsIgnoreCase (search))
            continue;

        presetBox.addItem (name, i + 1);
        visiblePresets.push_back (i);

        if (i == current)
            currentShown = true;
    }

    // A search that hides the loaded preset leaves the box blank rather than showing another one.
    presetBox.setSelectedId (currentShown ? current + 1 : 0, juce::dontSendNotification);
    shownProgram = current;
}

// A preset was loaded, from the dropdown, the buttons, the arrow keys or the host.
void AncientSynthEditor::programChanged()
{
    refreshPresetList();

    const int current = synth.getCurrentProgram();
    if (effectsPage)
        if (const auto* fx = ancient::presetEffectsFor (ancient::presetList[current].name))
            effectsPage->selectPresets (fx->reverb, fx->delay, fx->chorus, fx->drive);
}

// Steps to the previous or next preset in the visible list.
void AncientSynthEditor::stepPreset (bool forward)
{
    if (visiblePresets.empty())
        return;

    const int current = synth.getCurrentProgram();
    int position = -1;
    for (size_t k = 0; k < visiblePresets.size(); ++k)
        if (visiblePresets[k] == current)
            position = (int) k;

    // If the loaded preset is hidden by the search, start from the nearest end.
    int next = position < 0 ? (forward ? 0 : (int) visiblePresets.size() - 1)
                            : (forward ? position + 1 : position - 1);
    next = juce::jlimit (0, (int) visiblePresets.size() - 1, next);

    synth.loadPreset (visiblePresets[(size_t) next]);
    programChanged();
}

// The left and right arrow keys do the same as the < and > buttons.
bool AncientSynthEditor::keyPressed (const juce::KeyPress& key)
{
    if (key.isKeyCode (juce::KeyPress::leftKey))
    {
        stepPreset (false);
        return true;
    }
    if (key.isKeyCode (juce::KeyPress::rightKey))
    {
        stepPreset (true);
        return true;
    }
    return false;
}


// The host can change the program from its own preset menu, so follow it.
void AncientSynthEditor::timerCallback()
{
    const int current = synth.getCurrentProgram();
    if (current == shownProgram)
        return;

    programChanged();
}

void AncientSynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (ancient::theme::background);
}

void AncientSynthEditor::resized()
{
    // Everything below is laid out in design coordinates; the canvas scales it to the window.
    canvas.setBounds (0, 0, designWidth, designHeight);
    auto area = canvas.getLocalBounds().reduced (12);

    // Top row: glitching title on the left, preset dropdown on the right.
    auto top = area.removeFromTop (44);
    auto pageTabs = top.removeFromRight (250).reduced (0, 6);
    synthTab.setBounds (pageTabs.removeFromLeft (120).reduced (2, 0));
    effectsTab.setBounds (pageTabs.reduced (2, 0));

    title.setBounds (top.removeFromLeft (330));
    top.removeFromLeft (16);
    presetLabel.setBounds (top.removeFromLeft (80));
    presetPrev.setBounds (top.removeFromLeft (30).reduced (0, 6));
    presetBox.setBounds (top.removeFromLeft (220).reduced (2, 6));
    presetNext.setBounds (top.removeFromLeft (30).reduced (0, 6));
    top.removeFromLeft (8);
    presetSearch.setBounds (top.removeFromLeft (160).reduced (0, 6));
    area.removeFromTop (8);
    if (effectsPage)
        effectsPage->setBounds (area);

    // The MPE display spans the full width along the bottom.
    mpeKeyboard.setBounds (area.removeFromBottom (120));
    area.removeFromBottom (10);

    // The LFO column runs down the right-hand side, beside the wave panels.
    // The LFO column: a row of tabs, then the selected LFO's panel.
    auto lfoColumn = area.removeFromRight (520);

    // The MPE zone sits at the foot of the column, level with the envelope row.
    mpeZone.setBounds (lfoColumn.removeFromBottom (170));
    lfoColumn.removeFromBottom (10);

    // Three groups, one per source type: a row of its tabs, then the panel of the selected source.
    // The groups share the column's height equally.
    constexpr int tabHeight = 26, tabsGap = 4, groupGap = 8;
    const int panelHeight = (lfoColumn.getHeight() - 3 * (tabHeight + tabsGap) - 2 * groupGap) / 3;

    for (int t = 0; t < 3; ++t)
    {
        auto tabRow = lfoColumn.removeFromTop (tabHeight);
        const int tabWidth = tabRow.getWidth() / countOfType (t);
        for (int k = 0; k < countOfType (t); ++k)
            sourceTabs[firstOfType (t) + k].setBounds (tabRow.removeFromLeft (tabWidth).reduced (2, 0));
        lfoColumn.removeFromTop (tabsGap);

        const auto panelArea = lfoColumn.removeFromTop (panelHeight);
        for (int k = 0; k < countOfType (t); ++k)
            sourcePanels[(size_t) (firstOfType (t) + k)]->setBounds (panelArea);

        if (t < 2)
            lfoColumn.removeFromTop (groupGap);
    }
    area.removeFromRight (10);

    auto bottom = area.removeFromBottom (170);
    area.removeFromBottom (10);

    // The shared filters run in a row under the wave panels.
    auto filterRow = area.removeFromBottom (336);
    area.removeFromBottom (10);

    const int filterWidth = filterRow.getWidth() / ancient::numOscs;
    for (auto& panel : filterPanels)
        panel->setBounds (filterRow.removeFromLeft (filterWidth).reduced (6));

    const int panelWidth = area.getWidth() / ancient::numOscs;
    for (auto& panel : oscPanels)
        panel->setBounds (area.removeFromLeft (panelWidth).reduced (6));

    // Master on the far left, wider so its dial is larger. Then the envelope graph, then the
    // envelope knobs. Master is the last of bottomKnobs.
    constexpr int masterWidth = 140;
    bottomKnobs.back()->setBounds (bottom.removeFromLeft (masterWidth));

    envGraph.setBounds (bottom.removeFromLeft (150).reduced (6, 10));

    // The voice controls at the right end of the row; the envelope knobs share what is left.
    voicePanel->setBounds (bottom.removeFromRight (288).reduced (4, 4));

    const int knobWidth = bottom.getWidth() / (int) (bottomKnobs.size() - 1);
    for (size_t i = 0; i + 1 < bottomKnobs.size(); ++i)
        bottomKnobs[i]->setBounds (bottom.removeFromLeft (knobWidth));

    overlay.setBounds (getLocalBounds());
}
