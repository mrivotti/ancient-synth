#include "PluginEditor.h"
#include "Presets.h"

namespace
{
void setParam (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float value)
{
    if (auto* param = apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void applyPreset (juce::AudioProcessorValueTreeState& apvts, const ancient::Preset& preset)
{
    using namespace ancient;

    for (int o = 0; o < numOscs; ++o)
    {
        const auto& s = preset.osc[o];
        setParam (apvts, oscId (o, "wave"),        (float) s.wave);
        setParam (apvts, oscId (o, "voices"),      (float) s.voices);
        setParam (apvts, oscId (o, "detune"),      s.detune);
        setParam (apvts, oscId (o, "pitch"),       s.pitch);
        setParam (apvts, oscId (o, "level"),       s.level);
        setParam (apvts, oscId (o, "filter_type"), (float) s.filter);
        setParam (apvts, oscId (o, "cutoff"),      s.cutoff);
        setParam (apvts, oscId (o, "resonance"),   s.resonance);
        setParam (apvts, oscId (o, "table"),       (float) s.table);
        setParam (apvts, oscId (o, "position"),    s.position);
    }

    setParam (apvts, "amp_attack",  preset.attack);
    setParam (apvts, "amp_decay",   preset.decay);
    setParam (apvts, "amp_sustain", preset.sustain);
    setParam (apvts, "amp_release", preset.release);
    setParam (apvts, "master",      preset.master);

    for (int o = 0; o < numOscs; ++o)
        setParam (apvts, oscRouteId (o), (float) preset.routes[o]);

    // An LFO the preset uses gets its speed and shape, and its assignments reset to exactly the preset's.
    for (int l = 0; l < numLfos; ++l)
    {
        const auto& lfo = preset.lfos[l];
        if (! lfo.used)
            continue;

        setParam (apvts, lfoShapeId (l),    (float) lfo.shape);
        setParam (apvts, lfoModeId (l),     (float) lfo.mode);
        setParam (apvts, lfoRateId (l),     lfo.rate);
        setParam (apvts, lfoDivisionId (l), (float) lfo.division);

        for (const auto& target : modTargets())
            setParam (apvts, modId (target.paramId, l), 0.0f);

        for (const auto& assign : lfo.assigns)
        {
            if (assign.param == nullptr)
                break;
            setParam (apvts, modId (assign.param, l), assign.amount);
        }
    }

    setParam (apvts, "mpe_bend",     preset.depth.bend);
    setParam (apvts, "mpe_pressure", preset.depth.pressure);
    setParam (apvts, "mpe_slide",    preset.depth.slide);
    setParam (apvts, "mpe_morph",    preset.depth.morph);
}
}

AncientSynthEditor::AncientSynthEditor (AncientSynthProcessor& p)
    : AudioProcessorEditor (&p),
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

    refreshPresetList();

    presetBox.onChange = [this, &p]
    {
        const int index = presetBox.getSelectedId() - 1;
        if (index >= 0)
            applyPreset (p.apvts, ancient::presetList[index]);
    };
    canvas.addAndMakeVisible (presetBox);

    // Three radio buttons side by side: ALL, MPE, NON-MPE.
    const char* filterLabels[] { "ALL", "MPE", "NON-MPE" };
    for (int i = 0; i < 3; ++i)
    {
        auto& button = presetFilterButtons[i];
        button.setButtonText (filterLabels[i]);
        button.setColour (juce::TextButton::buttonColourId, ancient::theme::box.brighter (0.05f));
        button.setColour (juce::TextButton::buttonOnColourId, ancient::theme::phosphor.darker (0.55f));
        button.setColour (juce::TextButton::textColourOffId, ancient::theme::text);
        button.setColour (juce::TextButton::textColourOnId, ancient::theme::background);
        button.onClick = [this, i]
        {
            presetFilter = (ancient::PresetFilter) i;
            for (int j = 0; j < 3; ++j)
                presetFilterButtons[j].setToggleState (j == i, juce::dontSendNotification);
            refreshPresetList();
        };
        canvas.addAndMakeVisible (button);
    }
    presetFilterButtons[0].setToggleState (true, juce::dontSendNotification);

    // Each wave gets its own section colour from the ancient-fx palette.

    for (int i = 0; i < ancient::numOscs; ++i)
    {
        oscPanels.push_back (std::make_unique<OscPanel> (p, i, ancient::theme::waveColour (i)));
        canvas.addAndMakeVisible (*oscPanels.back());

        filterPanels.push_back (std::make_unique<FilterPanel> (p, i, ancient::theme::filterColour (i)));
        canvas.addAndMakeVisible (*filterPanels.back());
    }

    canvas.addAndMakeVisible (envGraph);
    // One LFO panel per LFO, with a tab for each. The tabs show one panel at a time.
    for (int l = 0; l < ancient::numLfos; ++l)
    {
        lfoPanels.push_back (std::make_unique<LfoPanel> (p, l, [this, l] (juce::Point<int> pos, bool dropped)
                                                             { lfoDragged (pos, dropped, l); }));
        canvas.addAndMakeVisible (*lfoPanels.back());

        auto& tab = lfoTabs[l];
        tab.setButtonText ("LFO " + juce::String (l + 1));
        tab.setColour (juce::TextButton::buttonColourId, ancient::theme::box.brighter (0.05f));
        tab.setColour (juce::TextButton::buttonOnColourId, ancient::theme::lfoColour (l).darker (0.55f));
        tab.setColour (juce::TextButton::textColourOffId, ancient::theme::text);
        tab.setColour (juce::TextButton::textColourOnId, ancient::theme::text);
        tab.onClick = [this, l] { showLfo (l); };
        canvas.addAndMakeVisible (tab);
    }
    showLfo (0);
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

    // The scanline overlay goes on top of everything.
    addAndMakeVisible (overlay);

    // Set the size last: this runs resized(), which needs all children in place.
    setSize (juce::roundToInt ((float) designWidth * scale),
             juce::roundToInt ((float) designHeight * scale));
}

AncientSynthEditor::~AncientSynthEditor()
{
    // The look and feel is a member, so detach it before it is destroyed.
    setLookAndFeel (nullptr);
}

// Follows the LFO tile's pointer: highlights the knob under it, and assigns the LFO on release.
void AncientSynthEditor::showLfo (int lfoIndex)
{
    for (int l = 0; l < (int) lfoPanels.size(); ++l)
        lfoPanels[(size_t) l]->setVisible (l == lfoIndex);
    // Set every tab explicitly, so exactly the selected one is lit.
    for (int l = 0; l < ancient::numLfos; ++l)
        lfoTabs[l].setToggleState (l == lfoIndex, juce::dontSendNotification);
}

void AncientSynthEditor::lfoDragged (juce::Point<int> screenPos, bool dropped, int lfoIndex)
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
        target->assignLfo (lfoIndex);
}

// Fills the dropdown with the presets that pass the filter. Item IDs stay the
// preset's index in presetList, so onChange can look the preset up directly.
void AncientSynthEditor::refreshPresetList()
{
    const int previous = presetBox.getSelectedId();

    presetBox.clear (juce::dontSendNotification);

    const int numPresets = (int) (sizeof (ancient::presetList) / sizeof (ancient::presetList[0]));
    bool previousShown = false;

    for (int i = 0; i < numPresets; ++i)
    {
        const auto& preset = ancient::presetList[i];
        if (! ancient::presetMatches (preset, presetFilter))
            continue;

        const juce::String category (preset.category);
        presetBox.addItem (category.isEmpty() ? juce::String (preset.name)
                                              : category + ": " + preset.name,
                           i + 1);

        if (i + 1 == previous)
            previousShown = true;
    }

    // Keep the current selection if the filter still shows it. Otherwise leave the
    // box blank rather than claiming a preset that is not loaded.
    presetBox.setSelectedId (previousShown ? previous : 0, juce::dontSendNotification);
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
    title.setBounds (top.removeFromLeft (330));
    top.removeFromLeft (16);
    presetLabel.setBounds (top.removeFromLeft (80));
    presetBox.setBounds (top.removeFromLeft (260).reduced (0, 6));
    top.removeFromLeft (8);
    const int filterWidths[] { 56, 68, 96 };
    for (int i = 0; i < 3; ++i)
        presetFilterButtons[i].setBounds (top.removeFromLeft (filterWidths[i]).reduced (2, 6));
    area.removeFromTop (8);

    // The MPE display spans the full width along the bottom.
    mpeKeyboard.setBounds (area.removeFromBottom (120));
    area.removeFromBottom (10);

    // The LFO column runs down the right-hand side, beside the wave panels.
    // The LFO column: a row of tabs, then the selected LFO's panel.
    auto lfoColumn = area.removeFromRight (520);

    // The MPE zone sits at the foot of the column, level with the envelope row.
    mpeZone.setBounds (lfoColumn.removeFromBottom (170));
    lfoColumn.removeFromBottom (10);

    auto tabRow = lfoColumn.removeFromTop (26);
    const int tabWidth = tabRow.getWidth() / ancient::numLfos;
    for (auto& tab : lfoTabs)
        tab.setBounds (tabRow.removeFromLeft (tabWidth).reduced (2, 0));
    lfoColumn.removeFromTop (6);
    for (auto& panel : lfoPanels)
        panel->setBounds (lfoColumn);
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

    // Envelope graph on the left of the bottom row, knobs on the right.
    envGraph.setBounds (bottom.removeFromLeft (340).reduced (6, 10));

    const int knobWidth = bottom.getWidth() / (int) bottomKnobs.size();
    for (auto& knob : bottomKnobs)
        knob->setBounds (bottom.removeFromLeft (knobWidth));

    overlay.setBounds (getLocalBounds());
}
