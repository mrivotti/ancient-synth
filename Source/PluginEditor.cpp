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
    }

    setParam (apvts, "amp_attack",  preset.attack);
    setParam (apvts, "amp_decay",   preset.decay);
    setParam (apvts, "amp_sustain", preset.sustain);
    setParam (apvts, "amp_release", preset.release);
    setParam (apvts, "master",      preset.master);
}
}

AncientSynthEditor::AncientSynthEditor (AncientSynthProcessor& p)
    : AudioProcessorEditor (&p),
      envGraph (p.apvts, ancient::theme::phosphor),
      lfoPanel (p.apvts, [this] (juce::Point<int> pos, bool dropped) { lfoDragged (pos, dropped); })
{
    setLookAndFeel (&laf);

    addAndMakeVisible (title);

    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setFont (ancient::theme::mono (13.0f));
    presetLabel.setColour (juce::Label::textColourId, ancient::theme::phosphor);
    addAndMakeVisible (presetLabel);

    presetBox.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
    presetBox.setColour (juce::ComboBox::textColourId, ancient::theme::text);
    presetBox.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
    presetBox.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);

    const int numPresets = (int) (sizeof (ancient::presetList) / sizeof (ancient::presetList[0]));
    for (int i = 0; i < numPresets; ++i)
    {
        const auto& preset = ancient::presetList[i];
        const juce::String category (preset.category);
        presetBox.addItem (category.isEmpty() ? juce::String (preset.name)
                                              : category + ": " + preset.name,
                           i + 1);
    }
    presetBox.setSelectedId (1, juce::dontSendNotification);

    presetBox.onChange = [this, &p]
    {
        const int index = presetBox.getSelectedId() - 1;
        if (index >= 0)
            applyPreset (p.apvts, ancient::presetList[index]);
    };
    addAndMakeVisible (presetBox);

    // Each wave gets its own section colour from the ancient-fx palette.
    const juce::Colour waveColours[] { ancient::theme::amber, ancient::theme::cyan, ancient::theme::glitch };

    for (int i = 0; i < ancient::numOscs; ++i)
    {
        oscPanels.push_back (std::make_unique<OscPanel> (p.apvts, i, waveColours[i]));
        addAndMakeVisible (*oscPanels.back());
    }

    addAndMakeVisible (envGraph);
    addAndMakeVisible (lfoPanel);

    const std::pair<const char*, const char*> bottom[] {
        { "amp_attack",  "Attack" },
        { "amp_decay",   "Decay" },
        { "amp_sustain", "Sustain" },
        { "amp_release", "Release" },
        { "master",      "Master" },
    };

    for (const auto& [id, caption] : bottom)
    {
        bottomKnobs.push_back (std::make_unique<Knob> (p.apvts, id, caption, ancient::theme::phosphor));
        addAndMakeVisible (*bottomKnobs.back());
    }

    // Every knob an LFO can be dropped on: the wave knobs, then the envelope and master.
    for (auto& panel : oscPanels)
        panel->gatherKnobs (modKnobs);
    for (auto& knob : bottomKnobs)
        modKnobs.push_back (knob.get());

    // The scanline overlay goes on top of everything.
    addAndMakeVisible (overlay);

    // Set the size last: this runs resized(), which needs all children in place.
    setSize (1240, 836);
}

AncientSynthEditor::~AncientSynthEditor()
{
    // The look and feel is a member, so detach it before it is destroyed.
    setLookAndFeel (nullptr);
}

// Follows the LFO tile's pointer: highlights the knob under it, and assigns the LFO on release.
void AncientSynthEditor::lfoDragged (juce::Point<int> screenPos, bool dropped)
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
        target->assignLfo();
}

void AncientSynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (ancient::theme::background);
}

void AncientSynthEditor::resized()
{
    auto area = getLocalBounds().reduced (12);

    // Top row: glitching title on the left, preset dropdown on the right.
    auto top = area.removeFromTop (44);
    title.setBounds (top.removeFromLeft (330));
    top.removeFromLeft (16);
    presetLabel.setBounds (top.removeFromLeft (80));
    presetBox.setBounds (top.removeFromLeft (260).reduced (0, 6));
    area.removeFromTop (8);

    // The LFO column runs down the right-hand side, beside the wave panels.
    lfoPanel.setBounds (area.removeFromRight (260));
    area.removeFromRight (10);

    auto bottom = area.removeFromBottom (170);
    area.removeFromBottom (10);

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
