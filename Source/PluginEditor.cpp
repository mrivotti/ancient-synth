#include "PluginEditor.h"
#include "Presets.h"

AncientSynthPanel::AncientSynthPanel (AncientSynthProcessor& p)
    : synth (p),
      envGraph (p.apvts, ancient::theme::phosphor),
      mpeKeyboard (p),
      mpeZone (p)
{
    setLookAndFeel (&laf);

    // The controls go in a scaled child; resized() sets the scale from the panel width, so resizing scales everything.
    addAndMakeVisible (canvas);

    canvas.addAndMakeVisible (title);

    // The preset browser down the left, and the name of the loaded preset at the top. Clicking a preset in the
    // browser loads it; this editor only shows what changed.
    browser = std::make_unique<PresetBrowser> (synth);
    browser->onPresetLoaded = [this] { programChanged(); };
    canvas.addAndMakeVisible (*browser);

    presetName.setFont (ancient::theme::mono (18.0f));
    presetName.setJustificationType (juce::Justification::centredLeft);
    presetName.setMinimumHorizontalScale (0.6f);
    canvas.addAndMakeVisible (presetName);
    for (auto* b : { &prevPresetButton, &nextPresetButton })
    {
        b->setWantsKeyboardFocus (false);
        canvas.addAndMakeVisible (*b);
    }
    prevPresetButton.setTooltip ("Previous preset");
    nextPresetButton.setTooltip ("Next preset");
    prevPresetButton.onClick = [this] { browser->step (-1); };
    nextPresetButton.onClick = [this] { browser->step (1); };

    // The settings button, at the right of the top row. Its panel holds the skin picker.
    settingsButton.setWantsKeyboardFocus (false);
    settingsButton.setTooltip ("Settings");
    settingsButton.onClick = [this] { showSettings(); };
    canvas.addAndMakeVisible (settingsButton);

    // Left and right arrows step through the presets, so the editor needs the keyboard.
    setWantsKeyboardFocus (true);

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
    static constexpr int historyLength = 96;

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
        controls.push_back (std::make_unique<ChoiceRow> (p.apvts, ancient::randomKeyId (i), "PHASE"));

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

    // The macros: a knob each, shown in the panel beside a bar at its level.
    for (int i = 0; i < ancient::numMacros; ++i)
    {
        const int s = ancient::macroSource (i);
        const juce::Colour c = sourceColour (s);

        auto tile = std::make_unique<SourceTile> (c, "DRAG ONTO A KNOB",
            [this, s] (juce::Point<int> pos, bool dropped) { sourceDragged (pos, dropped, s); },
            nullptr,
            [proc, s, c] (juce::Graphics& g, juce::Rectangle<float> wave)
            {
                const float level = proc->sourceOut[(size_t) s].load();
                g.setColour (c.withAlpha (0.25f));
                g.drawRect (wave, 1.0f);
                g.setColour (c);
                g.fillRect (wave.withWidth (wave.getWidth() * level));
            });

        std::vector<std::unique_ptr<juce::Component>> controls;
        controls.push_back (std::make_unique<Knob> (p, ancient::macroId (i), "VALUE", c, false));

        macroPanels.push_back (std::make_unique<SourcePanel> (p, s, ancient::sourceName (s), std::move (tile),
                                                              std::move (controls), nullptr));
        canvas.addAndMakeVisible (*macroPanels.back());
        sourcePanels.push_back (macroPanels.back().get());
        highlightPanel[s] = [p = macroPanels.back().get()] (const juce::String& id) { p->highlightTarget (id); };
    }

    // Tabs: LFO 1-3, then RND 1-3, then ADSR 1-3, then MACRO 1-4, each in its colour.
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

    programChanged();
}

AncientSynthPanel::~AncientSynthPanel()
{
    // The look and feel is a member, so detach it before it is destroyed.
    setLookAndFeel (nullptr);
}

// Follows the LFO tile's pointer: highlights the knob under it, and assigns the LFO on release.
// Shows the synth (0) or the effects (1). Every synth control hides with the synth page.
void AncientSynthPanel::showPage (int pageIndex)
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
void AncientSynthPanel::showSource (int sourceIndex)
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

void AncientSynthPanel::sourceDragged (juce::Point<int> screenPos, bool dropped, int sourceIndex)
{
    AncientSynthPanel::Knob* target = nullptr;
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

// A preset was loaded, from the browser, its buttons, the arrow keys or the host: show its name, and its
// effects on the effects page. A saved preset isn't one of the effect presets, so those show as none.
void AncientSynthPanel::programChanged()
{
    const auto current = synth.getCurrentPreset();
    presetName.setText ((current.category.isEmpty() ? juce::String() : current.category + ": ") + current.name,
                        juce::dontSendNotification);
    presetName.setColour (juce::Label::textColourId, current.user ? ancient::theme::amber : ancient::theme::phosphor);

    if (effectsPage)
    {
        if (current.user)
        {
            effectsPage->selectPresets (-1, -1, -1, -1);
        }
        else
        {
            const auto& fx = ancient::presetList[juce::jlimit (0, ancient::numPresets - 1, synth.getCurrentProgram())].fx;
            effectsPage->selectPresets (fx.reverb, fx.delay, fx.chorus, fx.drive);
        }
    }
}

// The left and right arrow keys do the same as the < and > buttons.
bool AncientSynthPanel::keyPressed (const juce::KeyPress& key)
{
    if (key.isKeyCode (juce::KeyPress::leftKey))
    {
        browser->step (-1);
        return true;
    }
    if (key.isKeyCode (juce::KeyPress::rightKey))
    {
        browser->step (1);
        return true;
    }
    return false;
}

namespace
{
// The content of the settings pop-up. Add a row here for each new setting.
class SettingsContent : public juce::Component
{
public:
    SettingsContent (std::function<void (int)> onSkin, std::function<void (int)> onFontSize)
    {
        setLookAndFeel (&laf);   // the pop-up is its own window, so it does not inherit the panel's look
        skinLabel.setText ("Skin", juce::dontSendNotification);
        skinLabel.setColour (juce::Label::textColourId, ancient::theme::text);
        addAndMakeVisible (skinLabel);

        for (int i = 0; i < ancient::theme::numSkins; ++i)
            skinBox.addItem (juce::String (ancient::theme::skins[i].name), i + 1);
        skinBox.setSelectedId (ancient::theme::currentSkin + 1, juce::dontSendNotification);
        skinBox.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
        skinBox.setColour (juce::ComboBox::textColourId, ancient::theme::text);
        skinBox.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
        skinBox.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);
        skinBox.onChange = [this, onSkin = std::move (onSkin)]
        {
            const int index = skinBox.getSelectedId() - 1;
            if (index < 0)
                return;
            onSkin (index);   // the panel is rebuilt after this returns, so close the pop-up with it
            if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
                box->dismiss();
        };
        addAndMakeVisible (skinBox);

        fontLabel.setText ("Font", juce::dontSendNotification);
        fontLabel.setColour (juce::Label::textColourId, ancient::theme::text);
        addAndMakeVisible (fontLabel);

        for (int i = 0; i < ancient::theme::numFontSizes; ++i)
            fontBox.addItem (ancient::theme::fontSizeNames[i], i + 1);
        fontBox.setSelectedId (ancient::theme::fontSizeIndex + 1, juce::dontSendNotification);
        fontBox.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
        fontBox.setColour (juce::ComboBox::textColourId, ancient::theme::text);
        fontBox.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
        fontBox.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);
        fontBox.onChange = [this, onFontSize = std::move (onFontSize)]
        {
            const int index = fontBox.getSelectedId() - 1;
            if (index < 0)
                return;
            onFontSize (index);
            if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
                box->dismiss();
        };
        addAndMakeVisible (fontBox);
        setSize (260, 92);
    }

    ~SettingsContent() override
    {
        if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
            box->setLookAndFeel (nullptr);   // the box borrowed our look, which goes away with us
        setLookAndFeel (nullptr);
    }

    // A panel in the skin's own surface, like the sections of the main window.
    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat().reduced (1.0f);
        ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (ancient::theme::amber, 0.07f));
        g.setColour (ancient::theme::boxOutline);
        ancient::theme::outlineSurface (g, b, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (10);
        auto skinRow = r.removeFromTop (32);
        skinLabel.setBounds (skinRow.removeFromLeft (60));
        skinBox.setBounds (skinRow);
        r.removeFromTop (6);
        fontLabel.setBounds (r.removeFromLeft (60));
        fontBox.setBounds (r);
    }

private:
    ancient::theme::LookAndFeel laf;
    juce::Label skinLabel, fontLabel;
    juce::ComboBox skinBox, fontBox;
};
}

void AncientSynthPanel::showSettings()
{
    auto content = std::make_unique<SettingsContent> (
        [safe = juce::Component::SafePointer<AncientSynthPanel> (this)] (int index)
        {
            if (safe != nullptr && safe->onSkinChosen)
                safe->onSkinChosen (index);
        },
        [safe = juce::Component::SafePointer<AncientSynthPanel> (this)] (int index)
        {
            if (safe != nullptr && safe->onFontSizeChosen)
                safe->onFontSizeChosen (index);
        });
    // Inside the editor, so the pop-up stays within the plugin window instead of spilling over its edges.
    auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
    auto area = settingsButton.getScreenBounds();
    if (editor != nullptr)
        area = editor->getLocalArea (nullptr, area);
    auto* look = &content->getLookAndFeel();
    auto& box = juce::CallOutBox::launchAsynchronously (std::move (content), area, editor);
    box.setLookAndFeel (look);
}

void AncientSynthPanel::paint (juce::Graphics& g)
{
    ancient::theme::paintBackdrop (g, getLocalBounds().toFloat());
}

void AncientSynthPanel::resized()
{
    // Everything below is laid out in design coordinates; the canvas scales it to the window.
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) designWidth));
    canvas.setBounds (0, 0, designWidth, designHeight);
    auto area = canvas.getLocalBounds().reduced (12);

    // Top row: the title as wide as the preset browser below it, then the loaded preset's name, the page tabs
    // and the settings button on the right.
    auto top = area.removeFromTop (44);
    title.setBounds (top.removeFromLeft (browserWidth - 10));
    top.removeFromLeft (10);

    settingsButton.setBounds (top.removeFromRight (110).reduced (2, 8));
    top.removeFromRight (8);
    auto pageTabs = top.removeFromRight (260).withTrimmedTop (10);
    synthTab.setBounds (pageTabs.removeFromLeft (130).reduced (2, 0));
    effectsTab.setBounds (pageTabs.reduced (2, 0));
    auto nameArea = top.reduced (16, 6);
    prevPresetButton.setBounds (nameArea.removeFromLeft (34));   // both buttons stay put, so clicking next
    nameArea.removeFromLeft (4);                                  // repeatedly never moves the pointer
    nextPresetButton.setBounds (nameArea.removeFromLeft (34));
    nameArea.removeFromLeft (10);
    presetName.setBounds (nameArea);
    area.removeFromTop (8);

    // The preset browser runs down the left, beside both the synth and the effects.
    browser->setBounds (area.removeFromLeft (browserWidth - 10));
    area.removeFromLeft (10);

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

    // Four groups, one per source type: a row of its tabs, then the panel of the selected source.
    // The groups share the column's height equally.
    constexpr int tabHeight = 26, tabsGap = 4, groupGap = 8;
    const int panelHeight = (lfoColumn.getHeight() - numTypes * (tabHeight + tabsGap) - (numTypes - 1) * groupGap) / numTypes;

    for (int t = 0; t < numTypes; ++t)
    {
        auto tabRow = lfoColumn.removeFromTop (tabHeight);
        const int tabWidth = tabRow.getWidth() / countOfType (t);
        for (int k = 0; k < countOfType (t); ++k)
            sourceTabs[firstOfType (t) + k].setBounds (tabRow.removeFromLeft (tabWidth).reduced (1, 0));
        lfoColumn.removeFromTop (tabsGap);

        const auto panelArea = lfoColumn.removeFromTop (panelHeight);
        for (int k = 0; k < countOfType (t); ++k)
            sourcePanels[(size_t) (firstOfType (t) + k)]->setBounds (panelArea);

        if (t < numTypes - 1)
            lfoColumn.removeFromTop (groupGap);
    }
    area.removeFromRight (10);

    auto bottom = area.removeFromBottom (170);
    area.removeFromBottom (10);

    // The shared filters run in a row under the wave panels.
    auto filterRow = area.removeFromBottom (430);
    area.removeFromBottom (10);

    // Panels run flush to the edges of the section, with a gap only between neighbours.
    static constexpr int panelGap = 12;   // static, so the generic lambda below uses it without a capture (MSVC insists)
    auto placeRow = [] (auto& panels, juce::Rectangle<int> row)
    {
        const int n = (int) panels.size();
        const int w = (row.getWidth() - (n - 1) * panelGap) / n;
        for (int i = 0; i < n; ++i)
        {
            panels[(size_t) i]->setBounds (i == n - 1 ? row : row.removeFromLeft (w));
            row.removeFromLeft (panelGap);
        }
    };
    placeRow (filterPanels, filterRow);
    placeRow (oscPanels, area);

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

// The window around the panel. It owns the size, so a rebuilt panel keeps it.
AncientSynthEditor::AncientSynthEditor (AncientSynthProcessor& p)
    : AudioProcessorEditor (&p), synth (p)
{
    constexpr int designWidth = AncientSynthPanel::designWidth, designHeight = AncientSynthPanel::designHeight;

    // Open as large as the primary display's usable area allows, from a shrunk window on a small screen up to
    // twice the design size on a big one. The margins leave room for the window frame and for the Dock,
    // which the usable area can still include on macOS.
    constexpr float fitMarginWidth = 40.0f;
    constexpr float fitMarginHeight = 100.0f;

    float scale = 1.0f;
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = display->userBounds;
        const float fitWidth  = (area.getWidth() - fitMarginWidth) / (float) designWidth;
        const float fitHeight = (area.getHeight() - fitMarginHeight) / (float) designHeight;
        scale = juce::jlimit (minScale, maxScale, juce::jmin (fitWidth, fitHeight));
    }

    buildPanel();

    // The window can be dragged to any size from 40% to 200% of the design, keeping its proportions.
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (designWidth * minScale), juce::roundToInt (designHeight * minScale),
                     juce::roundToInt (designWidth * maxScale), juce::roundToInt (designHeight * maxScale));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) designWidth / (double) designHeight);

    // Set the size last: this runs resized(), which needs the panel in place.
    setSize (juce::roundToInt ((float) designWidth * scale),
             juce::roundToInt ((float) designHeight * scale));
}

void AncientSynthEditor::buildPanel()
{
    ancient::theme::ensureSkin();
    panel = std::make_unique<AncientSynthPanel> (synth);
    addAndMakeVisible (*panel);
    panel->setBounds (getLocalBounds());

    // The picker is inside the panel that is replaced, so swap it after the call returns.
    panel->onSkinChosen = [safe = juce::Component::SafePointer<AncientSynthEditor> (this)] (int index)
    {
        ancient::theme::saveSkinChoice (index);
        juce::MessageManager::callAsync ([safe, index]
        {
            if (safe == nullptr)
                return;
            ancient::theme::applySkin (index);
            safe->buildPanel();
            safe->panel->grabKeyboardFocus();
        });
    };

    panel->onFontSizeChosen = [safe = juce::Component::SafePointer<AncientSynthEditor> (this)] (int index)
    {
        ancient::theme::saveFontSizeChoice (index);
        juce::MessageManager::callAsync ([safe, index]
        {
            if (safe == nullptr)
                return;
            ancient::theme::applyFontSize (index);
            safe->buildPanel();
            safe->panel->grabKeyboardFocus();
        });
    };
}

void AncientSynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (ancient::theme::background);
}

void AncientSynthEditor::resized()
{
    if (panel != nullptr)
        panel->setBounds (getLocalBounds());
}
