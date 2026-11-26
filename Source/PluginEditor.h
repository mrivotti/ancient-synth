#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "Graphs.h"
#include "PluginProcessor.h"
#include "PresetBrowser.h"
#include "Presets.h"
#include "Theme.h"

// The whole interface, drawn in the current skin. Colours are read when the controls are built, so a skin change
// builds a new panel (see AncientSynthEditor below, which owns one).
class AncientSynthPanel : public juce::Component
{
public:
    explicit AncientSynthPanel (AncientSynthProcessor&);
    ~AncientSynthPanel() override;

    std::function<void (int skin)> onSkinChosen;   // a skin was picked in the settings
    std::function<void (int size)> onFontSizeChosen;   // a font size was picked in the settings

    static constexpr int browserWidth = 290;   // the preset browser down the left, plus the gap beside it
    static constexpr int designWidth = 1500 + browserWidth;
    static constexpr int designHeight = 1400;

    void paint (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress& key) override;
    void resized() override;

private:
    AncientSynthProcessor& synth;


    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    // The controls are laid out at this size on the canvas, then the canvas is scaled
    // down if the screen is too small for the whole window. Declared before every
    // control so the controls are destroyed first.
    juce::Component canvas;
    juce::TextButton settingsButton { "Settings" };   // opens a small panel with the skin picker (more settings to come)
    void showSettings();
    juce::TextButton prevPresetButton { "<" }, nextPresetButton { ">" };   // step through the presets, beside the name

    // Called by a source tile while it is dragged (dropped == false) and when released (dropped == true).
    using DragCallback = std::function<void (juce::Point<int> screenPos, bool dropped)>;

    // The colour of a modulation source: LFOs, Random and ADSR each have their own three.
    static juce::Colour sourceColour (int source)
    {
        if (source < ancient::numLfos)
            return ancient::theme::lfoColour (source);
        if (source < ancient::numLfos + ancient::numRandoms)
            return ancient::theme::randomColour (source - ancient::numLfos);
        if (source < ancient::numLfos + ancient::numRandoms + ancient::numAdsrs)
            return ancient::theme::adsrColour (source - ancient::numLfos - ancient::numRandoms);
        return ancient::theme::macroColour (source - ancient::numLfos - ancient::numRandoms - ancient::numAdsrs);
    }

    // The four source types, in the order their groups appear: 0 LFO, 1 Random, 2 ADSR, 3 Macro.
    static constexpr int numTypes = 4;

    static int typeOf (int source)
    {
        if (source < ancient::numLfos)
            return 0;
        if (source < ancient::numLfos + ancient::numRandoms)
            return 1;
        return source < ancient::numLfos + ancient::numRandoms + ancient::numAdsrs ? 2 : 3;
    }

    static int firstOfType (int type)
    {
        const int firsts[] { 0, ancient::numLfos, ancient::numLfos + ancient::numRandoms,
                             ancient::numLfos + ancient::numRandoms + ancient::numAdsrs };
        return firsts[type];
    }

    static int countOfType (int type)
    {
        const int counts[] { ancient::numLfos, ancient::numRandoms, ancient::numAdsrs, ancient::numMacros };
        return counts[type];
    }

    // Short label for a source, used on the tabs and on the knob chips: LFO 1, RND 1, ADSR 1.
    static juce::String shortSourceName (int source)
    {
        if (source < ancient::numLfos)
            return "LFO " + juce::String (source + 1);
        if (source < ancient::numLfos + ancient::numRandoms)
            return "RND " + juce::String (source - ancient::numLfos + 1);
        if (source < ancient::numLfos + ancient::numRandoms + ancient::numAdsrs)
            return "ADSR " + juce::String (source - ancient::numLfos - ancient::numRandoms + 1);
        return "MACRO " + juce::String (source - ancient::numLfos - ancient::numRandoms - ancient::numAdsrs + 1);
    }

    void sourceDragged (juce::Point<int> screenPos, bool dropped, int sourceIndex);
    void showSource (int sourceIndex);

    // A rotary knob in a boxed cell with corner brackets and a value bar. Knobs
    // that can be modulated accept an LFO dropped onto them, and light up when assigned.
    struct Knob : juce::Component,
                  juce::SettableTooltipClient,
                  private juce::Timer
    {
        Knob (AncientSynthProcessor& processor, const juce::String& id,
              const juce::String& caption, juce::Colour colour, bool modulatable = true)
            : proc (processor), apvts (processor.apvts), paramId (id), accent (colour), canModulate (modulatable)
        {
            slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            // The dial is the slider itself, drawn by the look and feel. Its value is shown beside it.
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
            slider.setColour (juce::Slider::rotarySliderOutlineColourId, ancient::theme::boxOutline);
            slider.setColour (juce::Slider::thumbColourId, ancient::theme::text);
            slider.setColour (juce::Slider::textBoxTextColourId, ancient::theme::text);
            slider.setColour (juce::Slider::textBoxBackgroundColourId, ancient::theme::background);
            slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);

            label.setText (caption.toUpperCase(), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (ancient::theme::mono (12.0f));
            label.setColour (juce::Label::textColourId, ancient::theme::text);

            addAndMakeVisible (label);
            addAndMakeVisible (slider);

            attachment = std::make_unique<SliderAttachment> (apvts, paramId, slider);

            // A right click on the dial opens the MIDI learn menu too.
            slider.addMouseListener (this, false);

            startTimerHz (15);
        }

        ~Knob() override { stopTimer(); }

        // The cell is split in two. The left half (60%) stacks the name, the dial and the value
        // down one centre line. The automator chips stack down the right half.
        static constexpr int nameRowHeight = 16, valueRowHeight = 16;

        // The left half is always 60% of the cell, so the dial is the same size whether or not the
        // knob has automators. With automators it sits on the left; without, it is centred.
        juce::Rectangle<int> nameAndValueArea() const
        {
            const auto area = getLocalBounds().reduced (10, 8);
            const int width = (int) (area.getWidth() * 0.6f);
            if (assignedShown)
                return area.withWidth (width);
            return area.withWidth (width).withX (area.getX() + (area.getWidth() - width) / 2);
        }

        // The name has the whole width when there are no chips beside it, so a long name isn't cut short.
        juce::Rectangle<int> nameArea() const
        {
            if (! assignedShown)
                return getLocalBounds().reduced (4, 8).removeFromTop (nameRowHeight);
            return nameAndValueArea().removeFromTop (nameRowHeight);
        }

        // The value has the whole width too when there are no chips, so its unit isn't cut off.
        juce::Rectangle<int> valueArea() const
        {
            auto area = assignedShown ? nameAndValueArea() : getLocalBounds().reduced (4, 8);
            return area.removeFromBottom (valueRowHeight);
        }

        // The dial: as big as the space between the name and the value allows, centred.
        juce::Rectangle<int> dialArea() const
        {
            auto middle = nameAndValueArea();
            middle.removeFromTop (nameRowHeight);
            middle.removeFromBottom (valueRowHeight);
            const int size = juce::jmin (middle.getHeight(), middle.getWidth());
            return middle.withSizeKeepingCentre (size, size);
        }

        juce::Rectangle<int> chipArea() const
        {
            auto area = getLocalBounds().reduced (10, 8);
            area.removeFromLeft ((int) (area.getWidth() * 0.6f) + 6);
            return area;
        }

        void resized() override
        {
            label.setBounds (nameArea());
            slider.setBounds (dialArea());
        }

        void paint (juce::Graphics& g) override
        {
            const float v = (float) slider.valueToProportionOfLength (slider.getValue());
            auto b = getLocalBounds().toFloat().reduced (1.0f);

            // Background glows in the section colour as the value rises.
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (accent, 0.04f + 0.30f * v));
            g.setColour (ancient::theme::boxOutline.interpolatedWith (accent, 0.15f + 0.6f * v));
            ancient::theme::outlineSurface (g, b, 1.0f);

            if (ancient::theme::squareCorners())   // brackets suit square corners only
            {
                // Corner brackets in the section colour, brighter at high values.
                g.setColour (accent.withAlpha (0.85f + 0.15f * v));
                const float len = 9.0f, thick = 2.0f;
                const auto r = b.reduced (3.0f);
                g.drawLine (r.getX(), r.getY(), r.getX() + len, r.getY(), thick);
                g.drawLine (r.getX(), r.getY(), r.getX(), r.getY() + len, thick);
                g.drawLine (r.getRight(), r.getY(), r.getRight() - len, r.getY(), thick);
                g.drawLine (r.getRight(), r.getY(), r.getRight(), r.getY() + len, thick);
                g.drawLine (r.getX(), r.getBottom(), r.getX() + len, r.getBottom(), thick);
                g.drawLine (r.getX(), r.getBottom(), r.getX(), r.getBottom() - len, thick);
                g.drawLine (r.getRight(), r.getBottom(), r.getRight() - len, r.getBottom(), thick);
                g.drawLine (r.getRight(), r.getBottom(), r.getRight(), r.getBottom() - len, thick);
            }

            // Value bar along the bottom edge.
            auto bar = b.reduced (6.0f, 0.0f).withY (b.getBottom() - 6.0f).withHeight (3.0f);
            g.setColour (ancient::theme::boxOutline);
            g.fillRect (bar);
            g.setColour (accent);
            g.fillRect (bar.withWidth (bar.getWidth() * v));

            // The value, under the name.
            g.setColour (ancient::theme::text);
            g.setFont (ancient::theme::mono (12.0f));
            g.drawText (learning ? juce::String ("MOVE A KNOB") : slider.getTextFromValue (slider.getValue()),
                        valueArea().toFloat(), juce::Justification::centred, false);

            // The CC tied to this knob, bottom right.
            if (shownCc >= 0)
            {
                g.setColour (ancient::theme::phosphor);
                g.setFont (ancient::theme::mono (10.0f));
                g.drawText ("CC" + juce::String (shownCc), juce::Rectangle<float> (b.getRight() - 44.0f, b.getBottom() - 22.0f, 40.0f, 12.0f),
                            juce::Justification::centredRight, false);
            }

            // Waiting for a CC: a bright frame.
            if (learning)
            {
                g.setColour (ancient::theme::phosphor);
                g.drawRect (b.reduced (2.0f), 2.0f);
            }

            // Has automators: a border in the first one's colour, and a chip for each stacked on the right.
            if (assignedShown)
            {
                g.setColour (assignedColour());
                g.drawRect (b, 2.0f);

                const auto chips = chipArea().toFloat();
                const int count = chipCount();
                const bool overflowing = (int) shownSources.size() > count;
                for (int k = 0; k < count; ++k)
                {
                    const bool overflow = overflowing && k == count - 1;
                    const auto chip = juce::Rectangle<float> (chips.getX(), chips.getY() + (float) k * (chipHeight + chipGap),
                                                              chips.getWidth(), (float) chipHeight);
                    g.setColour (overflow ? ancient::theme::text : sourceColour (shownSources[(size_t) k]));
                    g.fillRoundedRectangle (chip, 3.0f);

                    g.setColour (ancient::theme::background);
                    g.setFont (ancient::theme::mono (10.5f));
                    const juce::String text = overflow ? "+" + juce::String ((int) shownSources.size() - k)
                                                       : shortSourceName (shownSources[(size_t) k]);
                    g.drawText (text, chip, juce::Justification::centred, false);
                }
            }

            // Highlight while an LFO is hovering over this knob.
            if (hover)
            {
                g.setColour (accent);
                g.drawRect (b.reduced (2.0f), 2.0f);
            }
        }

        // A click on a chip opens that automator's panel. A right click or a double click removes it.
        void mouseDown (const juce::MouseEvent& e) override
        {
            // A right click anywhere but on a chip is the MIDI learn menu.
            const bool onChip = e.eventComponent == this && assignedShown && chipArea().contains (e.getPosition());
            if (e.mods.isPopupMenu() && ! onChip)
            {
                if (midiLearnMenuEnabled)
                    showLearnMenu();
                return;
            }

            if (e.eventComponent != this || ! onChip)
                return;

            const int k = (e.y - chipArea().getY()) / (chipHeight + chipGap);
            if (k < 0 || k >= chipCount())
                return;

            const int source = shownSources[(size_t) k];
            if (e.mods.isPopupMenu() || e.getNumberOfClicks() >= 2)
            {
                if (auto* amount = apvts.getParameter (ancient::modId (paramId, source)))
                    amount->setValueNotifyingHost (amount->convertTo0to1 (0.0f));
                return;
            }

            if (onChipClicked)
                onChipClicked (source, paramId);
        }

        // Called by the editor while an LFO is dragged over this knob.
        void setDropHighlight (bool on)
        {
            if (hover != on)
            {
                hover = on;
                repaint();
            }
        }

        bool canAcceptLfo() const { return canModulate; }

        bool containsScreenPoint (juce::Point<int> screenPos) const
        {
            return canModulate && getScreenBounds().contains (screenPos);
        }

        // Assigns the source at 50% when the knob has none; the amount is then
        // adjusted in the assignment list.
        void assignSource (int source)
        {
            hover = false;
            if (auto* amount = apvts.getParameter (ancient::modId (paramId, source)))
                if (amountValue (source) == 0.0f)
                    amount->setValueNotifyingHost (amount->convertTo0to1 (0.5f));
            repaint();
        }

        float amountValue (int source) const
        {
            return apvts.getRawParameterValue (ancient::modId (paramId, source))->load();
        }

        // The colour of the lowest-numbered source on this knob, or purple if there is none.
        juce::Colour assignedColour() const
        {
            for (int s = 0; s < ancient::numSources; ++s)
                if (amountValue (s) != 0.0f)
                    return sourceColour (s);
            return ancient::theme::purple;
        }

        bool anyAssigned() const
        {
            return ! assignedSources().empty();
        }

        // The sources with a non-zero amount on this knob, in source order.
        std::vector<int> assignedSources() const
        {
            std::vector<int> out;
            for (int s = 0; s < ancient::numSources; ++s)
                if (amountValue (s) != 0.0f)
                    out.push_back (s);
            return out;
        }

        // How many chips fit down the right half. When they don't all fit, the last one reads "+n".
        int chipRows() const
        {
            return juce::jmax (1, (chipArea().getHeight() + chipGap) / (chipHeight + chipGap));
        }

        int chipCount() const
        {
            const int n = (int) shownSources.size();
            return n <= chipRows() ? n : chipRows();
        }

        // Hover text: each automator and its amount, one per line.
        void updateTooltip()
        {
            juce::String text;
            for (const int s : shownSources)
            {
                if (text.isNotEmpty())
                    text += "\n";
                text += ancient::sourceName (s) + ": " + juce::String (juce::roundToInt (amountValue (s) * 100.0f)) + "%";
            }

            if (text != tooltipText)
            {
                tooltipText = text;
                setTooltip (text);
            }
        }

        void showLearnMenu()
        {
            juce::PopupMenu menu;
            menu.addItem (1, learning ? "Cancel MIDI learn" : "MIDI learn (then move a knob on your controller)");
            if (shownCc >= 0)
                menu.addItem (2, "Forget CC " + juce::String (shownCc));

            menu.showMenuAsync (juce::PopupMenu::Options(), [safe = juce::Component::SafePointer<Knob> (this)] (int choice)
            {
                if (safe == nullptr)
                    return;
                if (choice == 1)
                    safe->proc.armMidiLearn (safe->learning ? juce::String() : safe->paramId);
                else if (choice == 2)
                    safe->proc.forgetCc (safe->paramId);
            });
        }

    private:
        void timerCallback() override
        {
            const int mapRevision = proc.getMidiMapRevision();
            if (mapRevision != seenMapRevision)
            {
                seenMapRevision = mapRevision;
                shownCc = proc.getCcFor (paramId);
                learning = proc.getMidiLearnTarget() == paramId;
                repaint();
            }

            // Show the knob where the synth is actually playing it: the stored value, moved by
            // the LFO if one is assigned. Skipped while dragging, so the drag stays in control.
            if (! slider.isMouseButtonDown())
                if (auto* param = apvts.getParameter (paramId))
                {
                    const double target = param->convertFrom0to1 (canModulate ? proc.displayNormalised (paramId)
                                                                               : param->getValue());
                    if (std::abs (target - slider.getValue()) > 1.0e-9)
                        slider.setValue (target, juce::dontSendNotification);
                }

            // Repaint while the value moves, so the bar follows the knob including automation.
            const float v = (float) slider.valueToProportionOfLength (slider.getValue());
            if (std::abs (v - lastValue) > 0.0005f)
            {
                lastValue = v;
                repaint();
            }

            if (canModulate)
            {
                // The automators changed: redraw the chips and the label colour.
                const auto now = assignedSources();
                if (now != shownSources)
                {
                    shownSources = now;
                    assignedShown = ! now.empty();
                    label.setColour (juce::Label::textColourId,
                                     assignedShown ? assignedColour() : ancient::theme::text);
                    resized();
                    repaint();
                }
                updateTooltip();
            }
        }


        AncientSynthProcessor& proc;
        juce::AudioProcessorValueTreeState& apvts;
        juce::String paramId;
        juce::Colour accent;
        bool canModulate = true;
        bool hover = false;
        bool assignedShown = false;
        std::vector<int> shownSources;  // the automators on this knob, as last drawn
        juce::String tooltipText;
    public:
        std::function<void (int source, const juce::String& paramId)> onChipClicked;  // set by the editor
    private:
        static constexpr int chipHeight = 14, chipGap = 3;
        float lastValue = -1.0f;
        int shownCc = -1, seenMapRevision = -1;
        bool learning = false;

        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAttachment> attachment;
    };

    // A dropdown with a caption above it, bound to a choice parameter.
    struct Choice : juce::Component
    {
        Choice (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& caption)
        {
            label.setText (caption.toUpperCase(), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (ancient::theme::mono (12.0f));
            label.setColour (juce::Label::textColourId, ancient::theme::text);

            combo.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
            combo.setColour (juce::ComboBox::textColourId, ancient::theme::text);
            combo.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
            combo.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);

            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramId)))
                combo.addItemList (param->choices, 1);

            addAndMakeVisible (label);
            addAndMakeVisible (combo);

            attachment = std::make_unique<ComboAttachment> (apvts, paramId, combo);
        }

        void resized() override
        {
            auto b = getLocalBounds();
            label.setBounds (b.removeFromTop (18));
            combo.setBounds (b.reduced (2, 4));
        }

        juce::Label label;
        juce::ComboBox combo;
        std::unique_ptr<ComboAttachment> attachment;
    };

    // A choice button drawn like the filter's power pad: a lit pad in the section colour when chosen, a dark outlined
    // one with a lamp when not.
    struct TypeButton : juce::Button
    {
        TypeButton (const juce::String& text, juce::Colour colour) : juce::Button (text), accent (colour)
        {
            setClickingTogglesState (true);
            setRadioGroupId (1);
        }

        void paintButton (juce::Graphics& g, bool highlighted, bool /*down*/) override
        {
            const bool on = getToggleState();
            const auto b = getLocalBounds().toFloat().reduced (2.0f);

            // The skins with their own button shapes: the pad, a lamp and the name.
            if (ancient::theme::usesPads())
            {
                ancient::theme::drawPad (g, b, on, accent, highlighted);
                ancient::theme::drawLamp (g, juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ b.getX() + 12.0f, b.getCentreY() }), on, accent);
                g.setFont (ancient::theme::mono (11.0f));
                g.setColour (ancient::theme::padTextColour (on, highlighted));
                g.drawText (getButtonText(), b.withTrimmedLeft (16.0f), juce::Justification::centred, false);
                return;
            }

            // Water: rounded tabs with a round lamp. CRT: the square pad below.
            if (ancient::theme::skin().button != ancient::theme::padButton)
            {
                const bool pill = ancient::theme::skin().button == ancient::theme::pillButton;
                const float r = pill ? b.getHeight() * 0.5f : 4.0f;
                if (on && pill)
                    for (float grow : { 4.0f, 2.0f })
                    {
                        g.setColour (accent.withAlpha (0.16f));
                        g.fillRoundedRectangle (b.expanded (grow), r + grow);
                    }
                g.setColour (on ? accent : ancient::theme::box);
                g.fillRoundedRectangle (b, r);
                g.setColour (on ? accent : ancient::theme::boxOutline.brighter (highlighted ? 0.6f : 0.3f));
                g.drawRoundedRectangle (b, r, 1.6f);

                g.setColour (on ? ancient::theme::background : ancient::theme::boxOutline.brighter (0.4f));
                g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ b.getX() + (pill ? 12.0f : 10.0f), b.getCentreY() }));
                g.setFont (ancient::theme::mono (11.0f));
                g.setColour (on ? ancient::theme::background : ancient::theme::text.withAlpha (highlighted ? 0.9f : 0.6f));
                g.drawText (getButtonText(), b.withTrimmedLeft (16.0f), juce::Justification::centred, false);
                return;
            }

            if (on)
            {
                g.setColour (accent.withAlpha (0.25f));
                g.fillRect (b.expanded (2.0f));
            }

            g.setColour (on ? accent : ancient::theme::background);
            g.fillRect (b);
            g.setColour (on ? accent : ancient::theme::boxOutline.brighter (highlighted ? 0.6f : 0.3f));
            g.drawRect (b, 2.0f);

            // The lamp, then the name beside it.
            const auto lamp = juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ b.getX() + 9.0f, b.getCentreY() });
            g.setColour (on ? ancient::theme::background : ancient::theme::boxOutline.brighter (0.4f));
            g.fillRect (lamp);

            g.setFont (ancient::theme::mono (11.0f));
            g.setColour (on ? ancient::theme::background : ancient::theme::text.withAlpha (highlighted ? 0.9f : 0.6f));
            g.drawText (getButtonText(), b.withTrimmedLeft (14.0f), juce::Justification::centred, false);
        }

        juce::Colour accent;
    };

    // The oscillator's source: a WAVE / WAVETABLE / NOISE toggle, and one dropdown that lists only the
    // options for the chosen kind (none for noise). All kinds use the oscillator's wave and table parameters.
    struct WavePicker : juce::Component,
                        private juce::Timer
    {
        static constexpr int wavetableIndex = 4;  // the Wavetable entry of the wave parameter
        static constexpr int noiseIndex = 5;      // the Noise entry
        static constexpr int basicWaves = 4;      // Saw, Square, Sine, Triangle

        WavePicker (juce::AudioProcessorValueTreeState& state, int oscIndex, juce::Colour accent)
            : apvts (state),
              waveId (ancient::oscId (oscIndex, "wave")),
              tableId (ancient::oscId (oscIndex, "table")),
              waveButton ("WAVE", accent),
              wavetableButton ("TABLE", accent),
              noiseButton ("NOISE", accent)
        {
            waveButton.onClick = [this] { choose (basicIndex); };
            wavetableButton.onClick = [this] { choose (wavetableIndex); };
            noiseButton.onClick = [this] { choose (noiseIndex); };

            combo.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
            combo.setColour (juce::ComboBox::textColourId, ancient::theme::text);
            combo.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
            combo.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);
            combo.onChange = [this] { pick (combo.getSelectedItemIndex()); };

            addAndMakeVisible (waveButton);
            addAndMakeVisible (wavetableButton);
            addAndMakeVisible (noiseButton);
            addAndMakeVisible (combo);

            refresh();
            startTimerHz (10);
        }

        ~WavePicker() override { stopTimer(); }

        // The picker covers its whole parent and lets the parent say where the three buttons and the dropdown go
        // (in the parent's coordinates), so they can sit in different places: the buttons in the card's header.
        void setLayout (juce::Rectangle<int> buttonsArea, juce::Rectangle<int> comboArea)
        {
            constexpr int gap = 4;
            const int w = (buttonsArea.getWidth() - 2 * gap) / 3;
            waveButton.setBounds (buttonsArea.removeFromLeft (w));
            buttonsArea.removeFromLeft (gap);
            wavetableButton.setBounds (buttonsArea.removeFromLeft (w));
            buttonsArea.removeFromLeft (gap);
            noiseButton.setBounds (buttonsArea);
            combo.setBounds (comboArea);
        }

    private:
        int paramValue (const juce::String& id) const
        {
            return juce::roundToInt (apvts.getRawParameterValue (id)->load());
        }

        bool isWavetable() const
        {
            return paramValue (waveId) == wavetableIndex;
        }

        bool isNoise() const
        {
            return paramValue (waveId) == noiseIndex;
        }

        void setParam (const juce::String& id, int index)
        {
            if (auto* param = apvts.getParameter (id))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) index));
        }

        // TABLE selects the Wavetable wave and NOISE the Noise wave. WAVE goes back to the basic wave used last.
        static constexpr int basicIndex = -1;
        void choose (int kind)
        {
            setParam (waveId, kind == basicIndex ? lastWave : kind);
            refresh();
        }

        // In wavetable mode the dropdown picks a table; otherwise it picks a basic wave.
        void pick (int index)
        {
            if (index >= 0)
                setParam (isWavetable() ? tableId : waveId, index);
        }

        // Brings the toggle and the dropdown in line with the parameters. Runs on the timer, so
        // presets and automation show up too.
        void refresh()
        {
            const bool wavetable = isWavetable(), noise = isNoise();
            if (! wavetable && ! noise)
                lastWave = juce::jlimit (0, basicWaves - 1, paramValue (waveId));

            waveButton.setToggleState (! wavetable && ! noise, juce::dontSendNotification);
            wavetableButton.setToggleState (wavetable, juce::dontSendNotification);
            noiseButton.setToggleState (noise, juce::dontSendNotification);
            combo.setVisible (! noise);

            // The list is rebuilt only when its kind changes: the basic waves, or the tables.
            const int kind = wavetable ? 1 : 0;
            if (kind != shownKind)
            {
                shownKind = kind;
                combo.clear (juce::dontSendNotification);
                if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (wavetable ? tableId : waveId)))
                {
                    const int count = wavetable ? param->choices.size() : basicWaves;
                    for (int i = 0; i < count; ++i)
                        combo.addItem (param->choices[i], i + 1);
                }
            }

            const int current = wavetable ? paramValue (tableId) : lastWave;
            if (combo.getSelectedItemIndex() != current)
                combo.setSelectedItemIndex (current, juce::dontSendNotification);
        }

        void timerCallback() override
        {
            refresh();
        }

        juce::AudioProcessorValueTreeState& apvts;
        juce::String waveId, tableId;
        TypeButton waveButton, wavetableButton, noiseButton;
        juce::ComboBox combo;
        int lastWave = 0;
        int shownKind = -1;
    };

    // One wave: its graph, the WAVE / WAVETABLE picker and Route, the wave's knobs, and Position.
    struct OscPanel : juce::Component,
                      private juce::Timer
    {
        OscPanel (AncientSynthProcessor& processor, int index, juce::Colour accent)
            : titleBox ("WAVE " + juce::String (index + 1), accent, 14.0f),
              sectionColour (accent),
              waveGraph (processor.apvts, index, accent, processor.displayPosition[(size_t) index]),
              graphPosition (processor, ancient::oscId (index, "position"), "Position", accent),
              source (processor.apvts, index, accent),
              route (processor.apvts, ancient::oscRouteId (index), "Route"),
              fmSource (processor.apvts, ancient::oscId (index, "fm_source"), "Mod from"),
              fm (processor, ancient::oscId (index, "fm"), "FM", accent),
              ring (processor, ancient::oscId (index, "ring"), "Ring", accent),
              voices (processor, ancient::oscId (index, "voices"), "Voices", accent),
              detune (processor, ancient::oscId (index, "detune"), "Detune", accent),
              pitch  (processor, ancient::oscId (index, "pitch"), "Pitch", accent),
              level  (processor, ancient::oscId (index, "level"), "Level", accent)
        {
            addAndMakeVisible (titleBox);
            addAndMakeVisible (waveGraph);
            addAndMakeVisible (graphPosition);
            source.setInterceptsMouseClicks (false, true);   // it covers the card; only its buttons and dropdown take clicks
            addAndMakeVisible (source);
            addAndMakeVisible (route);
            addAndMakeVisible (fmSource);
            addAndMakeVisible (fm);
            addAndMakeVisible (ring);
            addAndMakeVisible (voices);
            addAndMakeVisible (detune);
            addAndMakeVisible (pitch);
            addAndMakeVisible (level);

            waveId = ancient::oscId (index, "wave");
            apvts = &processor.apvts;
            refreshNoise();
            startTimerHz (10);
        }

        ~OscPanel() override { stopTimer(); }

        void paint (juce::Graphics& g) override
        {
            // Dim background tinted with the section colour.
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (sectionColour, 0.10f));
            g.setColour (sectionColour.withAlpha (0.75f));
            ancient::theme::outlineSurface (g, b, 1.5f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (10);
            // The header: the name, and the three wave type buttons to its right.
            auto header = b.removeFromTop (30);
            auto buttonsArea = header.removeFromRight (196);
            header.removeFromRight (4);
            titleBox.setBounds (header);
            b.removeFromTop (6);

            // The knobs and dropdowns have fixed sizes, the same as the filter's; the graph takes what is left,
            // so a taller window makes the graph bigger, not the knobs.
            constexpr int knobRowHeight = 100, routeHeight = 44, fmHeight = 84, gap = 4, comboHeight = 28;
            const int graphHeight = b.getHeight() - routeHeight - fmHeight - 2 * knobRowHeight - 3 * gap;

            // The graph, and to its right the wave type (the buttons and the dropdown) above the Position knob.
            auto graphRow = b.removeFromTop (graphHeight).reduced (0, 3);
            auto side = graphRow.removeFromRight (graphRow.getWidth() * 30 / 100);   // the graph has 70% of the row
            graphRow.removeFromRight (gap);
            const auto comboArea = side.removeFromTop (comboHeight);
            side.removeFromTop (gap);
            graphPosition.setBounds (side);
            waveGraph.setBounds (graphRow);
            source.setBounds (getLocalBounds());
            source.setLayout (buttonsArea, comboArea);

            // Which wave modulates this one, and how far: FM bends its phase, Ring multiplies it.
            auto fmRow = b.removeFromTop (fmHeight);
            fmSource.setBounds (fmRow.removeFromLeft (fmRow.getWidth() * 30 / 100).reduced (2, 0).withTrimmedTop (22));
            fm.setBounds (fmRow.removeFromLeft (fmRow.getWidth() / 2));
            ring.setBounds (fmRow);
            b.removeFromTop (gap);

            // Two rows: Voices and Detune, then Pitch and Level.
            auto top = b.removeFromTop (knobRowHeight);
            voices.setBounds (top.removeFromLeft (top.getWidth() / 2));
            detune.setBounds (top);

            auto pitchLevel = b.removeFromTop (knobRowHeight);
            pitch.setBounds (pitchLevel.removeFromLeft (pitchLevel.getWidth() / 2));
            level.setBounds (pitchLevel);

            // Which filter this wave feeds, at the foot of the card.
            b.removeFromTop (gap);
            route.setBounds (b.removeFromTop (routeHeight).reduced (4, 0));
        }

        // Adds this panel's modulatable knobs to the list the editor uses for LFO drops.
        void gatherKnobs (std::vector<Knob*>& out)
        {
            out.insert (out.end(), { &voices, &detune, &pitch, &level, &graphPosition, &fm, &ring });
        }

        // Noise has no pitch, unison or detune: those knobs are dimmed, and Position is its colour.
        void refreshNoise()
        {
            const bool noise = juce::roundToInt (apvts->getRawParameterValue (waveId)->load()) == WavePicker::noiseIndex;
            if (noise == shownNoise)
                return;
            shownNoise = noise;
            // Only dimmed: they still take clicks, so assignments can be removed and nothing is stuck.
            for (auto* knob : { &voices, &detune, &pitch })
                knob->setAlpha (noise ? 0.3f : 1.0f);
        }

        void timerCallback() override { refreshNoise(); }

        juce::AudioProcessorValueTreeState* apvts = nullptr;
        juce::String waveId;
        bool shownNoise = false;

        ancient::theme::Box titleBox;
        juce::Colour sectionColour;
        ancient::ui::WaveGraph waveGraph;
        Knob graphPosition;  // the same parameter as position, placed beside the graph
        WavePicker source;
        Choice route;
        Choice fmSource;
        Knob fm;
        Knob ring;
        Knob voices;
        Knob detune;
        Knob pitch;
        Knob level;
    };

    // One shared filter: its graph, type, and cutoff and resonance. Waves are routed to it.
    struct FilterPanel : juce::Component
    {
        FilterPanel (AncientSynthProcessor& processor, int index, juce::Colour accent)
            : titleBox ("FILTER " + juce::String (index + 1), accent, 14.0f),
              sectionColour (accent),
              filterGraph (processor.apvts, index, accent),
              powerAttachment (processor.apvts, ancient::oscId (index, "filter_on"), power),
              type (processor.apvts, ancient::oscId (index, "filter_type"), "Type"),
              slope (processor.apvts, ancient::oscId (index, "slope"), "Slope"),
              cutoff (processor, ancient::oscId (index, "cutoff"), "Cutoff", accent),
              resonance (processor, ancient::oscId (index, "resonance"), "Resonance", accent),
              keyTrack (processor, ancient::oscId (index, "keytrack"), "Key", accent, false),
              drive (processor, ancient::oscId (index, "drive"), "Drive", accent, false)
        {
            // The power button sits in the header. Off, the controls are dimmed (they still take clicks).
            power.setColour (juce::ToggleButton::tickColourId, accent);
            power.onStateChange = [this]
            {
                const float alpha = power.getToggleState() ? 1.0f : 0.4f;
                titleBox.setAlpha (alpha);
                for (auto* c : std::initializer_list<juce::Component*> { &filterGraph, &type, &slope, &cutoff, &resonance, &keyTrack, &drive })
                    c->setAlpha (alpha);
            };

            addAndMakeVisible (titleBox);
            addAndMakeVisible (power);
            addAndMakeVisible (filterGraph);
            addAndMakeVisible (type);
            addAndMakeVisible (slope);
            addAndMakeVisible (cutoff);
            addAndMakeVisible (resonance);
            addAndMakeVisible (keyTrack);
            addAndMakeVisible (drive);
            power.onStateChange();
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (sectionColour, 0.10f));
            g.setColour (sectionColour.withAlpha (0.75f));
            ancient::theme::outlineSurface (g, b, 1.5f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (10);
            auto header = b.removeFromTop (30);
            // The name and the button are two separate boxes, with a gap between them.
            power.setBounds (header.removeFromRight (74));
            header.removeFromRight (4);
            titleBox.setBounds (header);
            b.removeFromTop (6);

            // The knobs and dropdowns are fixed; the graph takes what is left.
            constexpr int knobRowHeight = 90, typeHeight = 44;
            filterGraph.setBounds (b.removeFromTop (b.getHeight() - typeHeight - 4 - 2 * knobRowHeight).reduced (0, 3));

            // The type and the slope side by side, then Cutoff and Resonance, then Key Track and Drive.
            auto typeRow = b.removeFromTop (typeHeight);
            type.setBounds (typeRow.removeFromLeft (typeRow.getWidth() * 55 / 100).reduced (4, 0));
            slope.setBounds (typeRow.reduced (4, 0));
            b.removeFromTop (4);

            auto knobRows = b;
            auto main = knobRows.removeFromTop (knobRowHeight);
            cutoff.setBounds (main.removeFromLeft (main.getWidth() / 2));
            resonance.setBounds (main);
            keyTrack.setBounds (knobRows.removeFromLeft (knobRows.getWidth() / 2));
            drive.setBounds (knobRows);
        }

        // Adds this filter's knobs to the list the editor uses for LFO drops.
        void gatherKnobs (std::vector<Knob*>& out)
        {
            out.insert (out.end(), { &cutoff, &resonance });
        }

        ancient::theme::Box titleBox;
        juce::Colour sectionColour;
        ancient::ui::FilterGraph filterGraph;
        juce::ToggleButton power;
        juce::AudioProcessorValueTreeState::ButtonAttachment powerAttachment;
        Choice type;
        Choice slope;
        Knob cutoff;
        Knob resonance;
        Knob keyTrack;
        Knob drive;
    };

    // The draggable LFO: a preview of its shape. Drag it onto any knob.
    struct LfoTile : juce::Component,
                     private juce::Timer
    {
        LfoTile (juce::AudioProcessorValueTreeState& state, int lfoIndex, DragCallback callback)
            : apvts (state), lfo (lfoIndex), onDrag (std::move (callback))
        {
            startTimerHz (15);
        }

        ~LfoTile() override { stopTimer(); }

        void paint (juce::Graphics& g) override
        {
            static const ancient::Wave shapes[] { ancient::Wave::Sine, ancient::Wave::Triangle,
                                                  ancient::Wave::Saw, ancient::Wave::Square };
            const int shapeIndex = juce::jlimit (0, 3, juce::roundToInt (apvts.getRawParameterValue (ancient::lfoShapeId (lfo))->load()));

            auto full = getLocalBounds().toFloat().reduced (1.0f);
            // Lit up while the pointer is over it, so it reads as something to drag.
            g.setColour (hovered ? ancient::theme::box.interpolatedWith (ancient::theme::lfoColour (lfo), 0.22f) : ancient::theme::box);
            g.fillRect (full);
            g.setColour (hovered ? ancient::theme::lfoColour (lfo) : ancient::theme::lfoColour (lfo).withAlpha (0.8f));
            g.drawRect (full, hovered ? 2.0f : 1.0f);
            g.setColour (ancient::theme::lfoColour (lfo).withAlpha (hovered ? 0.8f : 0.4f));
            g.drawRect (full.reduced (4.0f), 1.0f);

            auto wave = full.reduced (12.0f, 10.0f).withTrimmedBottom (14.0f);
            juce::Path path;
            constexpr int numPoints = 96;
            for (int i = 0; i < numPoints; ++i)
            {
                const double x = (double) i / (numPoints - 1);
                const float px = wave.getX() + wave.getWidth() * (float) x;
                const float py = wave.getCentreY() - ancient::oscSample (shapes[shapeIndex], x, 0.0) * wave.getHeight() * 0.45f;
                if (i == 0) path.startNewSubPath (px, py);
                else        path.lineTo (px, py);
            }
            g.setColour (hovered ? ancient::theme::text : ancient::theme::lfoColour (lfo));
            g.strokePath (path, juce::PathStrokeType (hovered ? 2.6f : 1.6f));

            g.setColour (ancient::theme::text.withAlpha (hovered ? 1.0f : 0.6f));
            g.setFont (ancient::theme::mono (10.0f, false));
            g.drawText ("DRAG ONTO A KNOB", full.removeFromBottom (16.0f), juce::Justification::centred, false);
        }

        void mouseEnter (const juce::MouseEvent&) override
        {
            hovered = true;
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            repaint();
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            hovered = false;
            setMouseCursor (juce::MouseCursor::NormalCursor);
            repaint();
        }

        // The tile keeps receiving mouse events while the button is held, even outside
        // its bounds, so the editor can follow the pointer over the knobs.
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (onDrag)
                onDrag (e.getScreenPosition(), false);
        }

        void mouseUp (const juce::MouseEvent& e) override
        {
            if (onDrag)
                onDrag (e.getScreenPosition(), true);
        }

    private:
        void timerCallback() override { repaint(); }

        juce::AudioProcessorValueTreeState& apvts;
        int lfo;
        DragCallback onDrag;
        bool hovered = false;
    };

    // One row in an LFO's assignment list: a knob name and its amount, from -100% to +100%.
    struct AssignRow : juce::Component
    {
        AssignRow (juce::AudioProcessorValueTreeState& state, int sourceIndex, const juce::String& id, const juce::String& name)
            : apvts (state), source (sourceIndex), paramId (id)
        {
            nameLabel.setText (name, juce::dontSendNotification);
            nameLabel.setFont (ancient::theme::mono (11.0f, false));
            nameLabel.setColour (juce::Label::textColourId, ancient::theme::text);

            slider.setSliderStyle (juce::Slider::LinearHorizontal);
            slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 18);
            slider.setRange (-1.0, 1.0, 0.01);
            slider.setDoubleClickReturnValue (true, 0.0);
            slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
            slider.setColour (juce::Slider::textBoxTextColourId, ancient::theme::text);
            slider.setColour (juce::Slider::textBoxBackgroundColourId, ancient::theme::background);
            slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            slider.setColour (juce::Slider::trackColourId, sourceColour (source));

            clearButton.setButtonText ("x");
            clearButton.onClick = [this] { slider.setValue (0.0, juce::sendNotificationSync); };

            addAndMakeVisible (nameLabel);
            addAndMakeVisible (slider);
            addAndMakeVisible (clearButton);

            attachment = std::make_unique<SliderAttachment> (apvts, ancient::modId (paramId, source), slider);
        }

        bool isFor (const juce::String& id) const
        {
            return paramId == id;
        }

        void setHighlighted (bool on)
        {
            if (highlighted != on)
            {
                highlighted = on;
                repaint();
            }
        }

        void paint (juce::Graphics& g) override
        {
            if (! highlighted)
                return;

            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (sourceColour (source).withAlpha (0.22f));
            g.fillRect (b);
            g.setColour (sourceColour (source));
            g.drawRect (b, 2.0f);
        }

        bool isAssigned() const
        {
            return apvts.getRawParameterValue (ancient::modId (paramId, source))->load() != 0.0f;
        }

        void resized() override
        {
            auto b = getLocalBounds();
            clearButton.setBounds (b.removeFromRight (22).reduced (2));
            nameLabel.setBounds (b.removeFromLeft (100));
            slider.setBounds (b);
        }

    private:
        juce::AudioProcessorValueTreeState& apvts;
        int source;
        juce::String paramId;
        bool highlighted = false;

        juce::Label nameLabel;
        juce::Slider slider;
        juce::TextButton clearButton;
        std::unique_ptr<SliderAttachment> attachment;
    };

    // One LFO's panel in the right-hand column: its title, the tile, rate and shape,
    // and the list of knobs it is assigned to. The editor shows one panel at a time.
    struct LfoPanel : juce::Component,
                      private juce::Timer
    {
        LfoPanel (AncientSynthProcessor& processor, int lfoIndex, DragCallback onDrag)
            : apvts (processor.apvts),
              lfo (lfoIndex),
              titleBox ("LFO " + juce::String (lfoIndex + 1), ancient::theme::lfoColour (lfo), 14.0f),
              tile (processor.apvts, lfoIndex, std::move (onDrag)),
              mode (processor.apvts, ancient::lfoModeId (lfoIndex), "Mode"),
              shape (processor.apvts, ancient::lfoShapeId (lfoIndex), "Shape"),
              phase (processor.apvts, ancient::lfoKeyId (lfoIndex), "Phase")
        {
            rateLabel.setText ("RATE", juce::dontSendNotification);
            rateLabel.setFont (ancient::theme::mono (11.0f));
            rateLabel.setColour (juce::Label::textColourId, ancient::theme::text);

            rateSlider.setSliderStyle (juce::Slider::LinearHorizontal);
            rateSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 66, 18);
            rateSlider.setColour (juce::Slider::trackColourId, ancient::theme::lfoColour (lfo));
            rateSlider.setColour (juce::Slider::thumbColourId, ancient::theme::text);
            rateSlider.setColour (juce::Slider::textBoxTextColourId, ancient::theme::text);
            rateSlider.setColour (juce::Slider::textBoxBackgroundColourId, ancient::theme::background);
            rateSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            rateAttachment = std::make_unique<SliderAttachment> (processor.apvts, ancient::lfoRateId (lfoIndex), rateSlider);

            // The value reads as Hz, or as seconds per cycle in Seconds mode.
            rateSlider.textFromValueFunction = [apvtsPtr = &processor.apvts, lfoIndex] (double v)
            {
                const int m = juce::roundToInt (apvtsPtr->getRawParameterValue (ancient::lfoModeId (lfoIndex))->load());
                return juce::String (v, 2) + (m == 1 ? " s" : " Hz");
            };

            // Tempo mode shows a division dropdown in the same place as the rate slider.
            divLabel.setText ("DIV", juce::dontSendNotification);
            divLabel.setFont (ancient::theme::mono (11.0f));
            divLabel.setColour (juce::Label::textColourId, ancient::theme::text);

            divBox.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
            divBox.setColour (juce::ComboBox::textColourId, ancient::theme::text);
            divBox.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
            divBox.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (ancient::lfoDivisionId (lfoIndex))))
                divBox.addItemList (param->choices, 1);
            divAttachment = std::make_unique<ComboAttachment> (processor.apvts, ancient::lfoDivisionId (lfoIndex), divBox);

            assignedTitle.setText ("ASSIGNED", juce::dontSendNotification);
            assignedTitle.setFont (ancient::theme::mono (12.0f));
            assignedTitle.setColour (juce::Label::textColourId, ancient::theme::lfoColour (lfo));

            for (const auto& target : ancient::modTargets())
            {
                rows.push_back (std::make_unique<AssignRow> (processor.apvts, lfoIndex, target.paramId, target.name));
                holder.addAndMakeVisible (*rows.back());
            }

            viewport.setViewedComponent (&holder, false);
            viewport.setScrollBarsShown (true, false);

            addAndMakeVisible (titleBox);
            addAndMakeVisible (tile);
            addAndMakeVisible (rateLabel);
            addAndMakeVisible (rateSlider);
            addAndMakeVisible (divLabel);
            addAndMakeVisible (divBox);
            addAndMakeVisible (mode);
            addAndMakeVisible (shape);
            addAndMakeVisible (phase);
            addAndMakeVisible (assignedTitle);
            addAndMakeVisible (viewport);

            startTimerHz (10);
        }

        ~LfoPanel() override { stopTimer(); }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (ancient::theme::lfoColour (lfo), 0.07f));
            g.setColour (ancient::theme::boxOutline);
            ancient::theme::outlineSurface (g, b, 1.0f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (10);
            titleBox.setBounds (b.removeFromTop (30));
            b.removeFromTop (6);

            // The wave preview on the left. On its right: Mode and Shape side by side, then
            // the rate slider (or the division dropdown in Tempo mode) on one line.
            auto row = b.removeFromTop (90);
            tile.setBounds (row.removeFromLeft (200).reduced (0, 2));
            row.removeFromLeft (8);

            auto top = row.removeFromTop (48);
            const int third = top.getWidth() / 3;
            mode.setBounds (top.removeFromLeft (third).reduced (2, 0));
            shape.setBounds (top.removeFromLeft (third).reduced (2, 0));
            phase.setBounds (top.reduced (2, 0));
            row.removeFromTop (6);

            auto syncRow = row.removeFromTop (26);
            auto caption = syncRow.removeFromLeft (56);
            rateLabel.setBounds (caption);
            divLabel.setBounds (caption);
            rateSlider.setBounds (syncRow);
            divBox.setBounds (syncRow);

            b.removeFromTop (8);
            assignedTitle.setBounds (b.removeFromTop (20));
            viewport.setBounds (b);

            layoutRows();
        }

    private:
        static constexpr int rowHeight = 26;

        // Only assigned targets are shown, so the list stays short.
        void layoutRows()
        {
            const int width = viewport.getMaximumVisibleWidth();
            int y = 0;

            for (auto& row : rows)
            {
                const bool on = row->isAssigned();
                row->setVisible (on);
                if (on)
                {
                    row->setBounds (0, y, width, rowHeight);
                    y += rowHeight;
                }
            }

            holder.setSize (width, juce::jmax (y, viewport.getHeight()));
        }

        // Shows the rate slider, or the division dropdown in Tempo mode, and names the slider.
        void refreshRateControls()
        {
            const int m = juce::roundToInt (apvts.getRawParameterValue (ancient::lfoModeId (lfo))->load());
            const bool tempo = m == 2;

            rateLabel.setText (m == 1 ? "PERIOD" : "RATE", juce::dontSendNotification);
            rateLabel.setVisible (! tempo);
            rateSlider.setVisible (! tempo);
            divLabel.setVisible (tempo);
            divBox.setVisible (tempo);
        }

    public:
        // Highlights the list row for one knob, and scrolls it into view.
        void highlightTarget (const juce::String& paramId)
        {
            for (auto& row : rows)
            {
                const bool on = row->isFor (paramId);
                row->setHighlighted (on);
                if (on && row->isVisible())
                    viewport.setViewPosition (0, juce::jmax (0, row->getY()));
            }
        }

    private:
        void timerCallback() override
        {
            refreshRateControls();

            std::vector<bool> state;
            state.reserve (rows.size());
            for (auto& row : rows)
                state.push_back (row->isAssigned());

            if (state != shownState)
            {
                shownState = state;
                layoutRows();
            }
        }

        juce::AudioProcessorValueTreeState& apvts;
        int lfo;

        ancient::theme::Box titleBox;
        LfoTile tile;
        juce::Label rateLabel;
        juce::Slider rateSlider;
        juce::Label divLabel;
        juce::ComboBox divBox;
        std::unique_ptr<ComboAttachment> divAttachment;
        Choice mode;
        Choice shape;
        Choice phase;   // Free, or Per note: every note has its own LFO that starts with it
        juce::Label assignedTitle;
        std::unique_ptr<SliderAttachment> rateAttachment;

        std::vector<std::unique_ptr<AssignRow>> rows;
        juce::Component holder;
        juce::Viewport viewport;

        std::vector<bool> shownState;
    };

    // The draggable preview of a Random or ADSR source. The owner paints it, and may update
    // it on the timer. Dragging works as it does on the LFO tile.
    struct SourceTile : juce::Component,
                        private juce::Timer
    {
        using Paint = std::function<void (juce::Graphics&, juce::Rectangle<float>)>;

        SourceTile (juce::Colour c, juce::String text, DragCallback callback, std::function<void()> tick, Paint draw)
            : colour (c), caption (std::move (text)), onDrag (std::move (callback)),
              onTick (std::move (tick)), drawWave (std::move (draw))
        {
            startTimerHz (15);
        }

        ~SourceTile() override { stopTimer(); }

        void paint (juce::Graphics& g) override
        {
            auto full = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (hovered ? ancient::theme::box.interpolatedWith (colour, 0.22f) : ancient::theme::box);
            g.fillRect (full);
            g.setColour (hovered ? colour : colour.withAlpha (0.8f));
            g.drawRect (full, hovered ? 2.0f : 1.0f);
            g.setColour (colour.withAlpha (hovered ? 0.8f : 0.4f));
            g.drawRect (full.reduced (4.0f), 1.0f);

            if (drawWave)
                drawWave (g, full.reduced (12.0f, 10.0f).withTrimmedBottom (14.0f));

            g.setColour (ancient::theme::text.withAlpha (hovered ? 1.0f : 0.6f));
            g.setFont (ancient::theme::mono (10.0f, false));
            g.drawText (caption, full.removeFromBottom (16.0f), juce::Justification::centred, false);
        }

        void mouseEnter (const juce::MouseEvent&) override
        {
            hovered = true;
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            repaint();
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            hovered = false;
            setMouseCursor (juce::MouseCursor::NormalCursor);
            repaint();
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (onDrag)
                onDrag (e.getScreenPosition(), false);
        }

        void mouseUp (const juce::MouseEvent& e) override
        {
            if (onDrag)
                onDrag (e.getScreenPosition(), true);
        }

    private:
        void timerCallback() override
        {
            if (onTick)
                onTick();
            repaint();
        }

        juce::Colour colour;
        juce::String caption;
        DragCallback onDrag;
        std::function<void()> onTick;
        Paint drawWave;
        bool hovered = false;
    };

    // A labelled slider bound to a parameter: one row of a source's controls.
    struct ParamRow : juce::Component
    {
        ParamRow (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& caption,
                  juce::Colour colour)
        {
            nameLabel.setText (caption, juce::dontSendNotification);
            nameLabel.setFont (ancient::theme::mono (11.0f));
            nameLabel.setColour (juce::Label::textColourId, ancient::theme::text);

            slider.setSliderStyle (juce::Slider::LinearHorizontal);
            slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 66, 18);
            slider.setColour (juce::Slider::trackColourId, colour);
            slider.setColour (juce::Slider::thumbColourId, ancient::theme::text);
            slider.setColour (juce::Slider::textBoxTextColourId, ancient::theme::text);
            slider.setColour (juce::Slider::textBoxBackgroundColourId, ancient::theme::background);
            slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            attachment = std::make_unique<SliderAttachment> (state, paramId, slider);

            addAndMakeVisible (nameLabel);
            addAndMakeVisible (slider);
        }

        void resized() override
        {
            auto b = getLocalBounds();
            nameLabel.setBounds (b.removeFromLeft (56));
            slider.setBounds (b);
        }

    private:
        juce::Label nameLabel;
        juce::Slider slider;
        std::unique_ptr<SliderAttachment> attachment;
    };

    // A caption and a dropdown on one row, to sit under the ParamRow sliders.
    struct ChoiceRow : juce::Component
    {
        ChoiceRow (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& caption)
        {
            nameLabel.setText (caption, juce::dontSendNotification);
            nameLabel.setFont (ancient::theme::mono (11.0f));
            nameLabel.setColour (juce::Label::textColourId, ancient::theme::text);

            combo.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
            combo.setColour (juce::ComboBox::textColourId, ancient::theme::text);
            combo.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
            combo.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramId)))
                combo.addItemList (param->choices, 1);
            attachment = std::make_unique<ComboAttachment> (state, paramId, combo);

            addAndMakeVisible (nameLabel);
            addAndMakeVisible (combo);
        }

        void resized() override
        {
            auto b = getLocalBounds();
            nameLabel.setBounds (b.removeFromLeft (56));
            combo.setBounds (b.removeFromLeft (110));
        }

    private:
        juce::Label nameLabel;
        juce::ComboBox combo;
        std::unique_ptr<ComboAttachment> attachment;
    };

    // A Random or ADSR source's panel, laid out like the LFO panel: its title, the draggable
    // preview with its controls beside it, and the list of knobs it is assigned to.
    struct SourcePanel : juce::Component,
                         private juce::Timer
    {
        SourcePanel (AncientSynthProcessor& processor, int sourceIndex, const juce::String& caption,
                     std::unique_ptr<SourceTile> preview,
                     std::vector<std::unique_ptr<juce::Component>> controlRows,
                     std::unique_ptr<juce::Component> footerComponent)
            : colour (sourceColour (sourceIndex)),
              titleBox (caption, sourceColour (sourceIndex), 14.0f),
              tile (std::move (preview)),
              controls (std::move (controlRows)),
              footer (std::move (footerComponent))
        {
            assignedTitle.setText ("ASSIGNED", juce::dontSendNotification);
            assignedTitle.setFont (ancient::theme::mono (12.0f));
            assignedTitle.setColour (juce::Label::textColourId, colour);

            for (const auto& target : ancient::modTargets())
            {
                rows.push_back (std::make_unique<AssignRow> (processor.apvts, sourceIndex, target.paramId, target.name));
                holder.addAndMakeVisible (*rows.back());
            }

            viewport.setViewedComponent (&holder, false);
            viewport.setScrollBarsShown (true, false);

            addAndMakeVisible (titleBox);
            addAndMakeVisible (*tile);
            for (auto& control : controls)
                addAndMakeVisible (*control);
            if (footer)
                addAndMakeVisible (*footer);
            addAndMakeVisible (assignedTitle);
            addAndMakeVisible (viewport);

            startTimerHz (10);
        }

        ~SourcePanel() override { stopTimer(); }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (colour, 0.07f));
            g.setColour (ancient::theme::boxOutline);
            ancient::theme::outlineSurface (g, b, 1.0f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (10);
            titleBox.setBounds (b.removeFromTop (30));
            b.removeFromTop (6);

            // The preview on the left, with the footer (if any) under it. The controls share
            // the space on the right, one per row.
            // At least 90 px, and 22 px for each control, so the ADSR's five sliders fit.
            auto row = b.removeFromTop (juce::jmax (90, 22 * (int) controls.size()));
            auto left = row.removeFromLeft (200);
            if (footer)
                footer->setBounds (left.removeFromBottom (26).reduced (0, 3));
            tile->setBounds (left.reduced (0, 2));
            row.removeFromLeft (8);

            const int controlHeight = controls.empty() ? 0 : row.getHeight() / (int) controls.size();
            for (auto& control : controls)
                control->setBounds (row.removeFromTop (controlHeight).reduced (0, 2));

            b.removeFromTop (8);
            assignedTitle.setBounds (b.removeFromTop (20));
            viewport.setBounds (b);

            layoutRows();
        }

    private:
        static constexpr int rowHeight = 26;

        // Only assigned targets are shown, so the list stays short.
        void layoutRows()
        {
            const int width = viewport.getMaximumVisibleWidth();
            int y = 0;

            for (auto& row : rows)
            {
                const bool on = row->isAssigned();
                row->setVisible (on);
                if (on)
                {
                    row->setBounds (0, y, width, rowHeight);
                    y += rowHeight;
                }
            }

            holder.setSize (width, juce::jmax (y, viewport.getHeight()));
        }

    public:
        // Highlights the list row for one knob, and scrolls it into view.
        void highlightTarget (const juce::String& paramId)
        {
            for (auto& row : rows)
            {
                const bool on = row->isFor (paramId);
                row->setHighlighted (on);
                if (on && row->isVisible())
                    viewport.setViewPosition (0, juce::jmax (0, row->getY()));
            }
        }

    private:
        void timerCallback() override
        {
            std::vector<bool> state;
            state.reserve (rows.size());
            for (auto& row : rows)
                state.push_back (row->isAssigned());

            if (state != shownState)
            {
                shownState = state;
                layoutRows();
            }
        }

        juce::Colour colour;

        ancient::theme::Box titleBox;
        std::unique_ptr<SourceTile> tile;
        std::vector<std::unique_ptr<juce::Component>> controls;
        std::unique_ptr<juce::Component> footer;
        juce::Label assignedTitle;

        std::vector<std::unique_ptr<AssignRow>> rows;
        juce::Component holder;
        juce::Viewport viewport;

        std::vector<bool> shownState;
    };

    // One effect on the effects tab: its title, a preset dropdown, and its knobs in a row.
    struct EffectChoice { juce::String id, label; juce::StringArray items; };

    struct EffectPanel : juce::Component
    {
        EffectPanel (AncientSynthProcessor& processor, const juce::String& title, juce::Colour colour,
                     const juce::StringArray& presetNames, std::function<void (int)> applyPreset,
                     const std::vector<std::pair<juce::String, juce::String>>& knobSpecs,
                     const std::vector<EffectChoice>& choiceSpecs = {})
            : accent (colour), titleBox (title, colour, 14.0f), apply (std::move (applyPreset))
        {
            presetLabel.setText ("PRESET", juce::dontSendNotification);
            presetLabel.setFont (ancient::theme::mono (11.0f));
            presetLabel.setColour (juce::Label::textColourId, ancient::theme::text);

            presetBox.addItemList (presetNames, 1);
            presetBox.setSelectedId (1, juce::dontSendNotification);
            presetBox.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
            presetBox.setColour (juce::ComboBox::textColourId, ancient::theme::text);
            presetBox.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
            presetBox.setColour (juce::ComboBox::arrowColourId, colour);
            presetBox.onChange = [this] { apply (presetBox.getSelectedItemIndex()); };

            addAndMakeVisible (titleBox);
            addAndMakeVisible (presetLabel);
            addAndMakeVisible (presetBox);

            for (const auto& spec : knobSpecs)
            {
                knobs.push_back (std::make_unique<Knob> (processor, spec.first, spec.second, colour, false));
                addAndMakeVisible (*knobs.back());
            }

            // Optional dropdowns for settings that aren't knobs, such as the delay's tempo sync.
            for (const auto& spec : choiceSpecs)
            {
                auto row = std::make_unique<ChoiceRow>();
                row->label.setText (spec.label, juce::dontSendNotification);
                row->label.setFont (ancient::theme::mono (11.0f));
                row->label.setColour (juce::Label::textColourId, ancient::theme::text);
                row->box.addItemList (spec.items, 1);
                row->box.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
                row->box.setColour (juce::ComboBox::textColourId, ancient::theme::text);
                row->box.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
                row->box.setColour (juce::ComboBox::arrowColourId, colour);
                row->attachment = std::make_unique<ComboAttachment> (processor.apvts, spec.id, row->box);
                addAndMakeVisible (row->label);
                addAndMakeVisible (row->box);
                choices.push_back (std::move (row));
            }
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (accent, 0.07f));
            g.setColour (ancient::theme::boxOutline);
            ancient::theme::outlineSurface (g, b, 1.0f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (12);
            titleBox.setBounds (b.removeFromTop (30));
            b.removeFromTop (8);

            auto presetRow = b.removeFromTop (26);
            presetLabel.setBounds (presetRow.removeFromLeft (70));
            presetBox.setBounds (presetRow.reduced (4, 0));
            b.removeFromTop (12);

            for (auto& row : choices)
            {
                auto choiceRow = b.removeFromTop (26);
                row->label.setBounds (choiceRow.removeFromLeft (70));
                row->box.setBounds (choiceRow.reduced (4, 0));
                b.removeFromTop (8);
            }

            const int width = knobs.empty() ? 0 : b.getWidth() / (int) knobs.size();
            for (auto& knob : knobs)
                knob->setBounds (b.removeFromLeft (width));
        }

    void selectPreset (int index)
    {
        presetBox.setSelectedId (index >= 0 ? index + 1 : 0, juce::dontSendNotification);   // -1 shows none
    }

    private:
        juce::Colour accent;
        ancient::theme::Box titleBox;
        std::function<void (int)> apply;
        juce::Label presetLabel;
        juce::ComboBox presetBox;
        struct ChoiceRow
        {
            juce::Label label;
            juce::ComboBox box;
            std::unique_ptr<ComboAttachment> attachment;
        };
        std::vector<std::unique_ptr<ChoiceRow>> choices;
        std::vector<std::unique_ptr<Knob>> knobs;
    };

    // The effects tab: the reverb and the delay, side by side. Each has its own presets.
    struct EffectsPage : juce::Component
    {
        explicit EffectsPage (AncientSynthProcessor& processor)
        {
            AncientSynthProcessor* proc = &processor;

            juce::StringArray reverbNames, delayNames;
            for (const auto& preset : ancient::reverbPresets)
                reverbNames.add (preset.name);
            for (const auto& preset : ancient::delayPresets)
                delayNames.add (preset.name);

            const std::vector<std::pair<juce::String, juce::String>> reverbKnobs {
                { "reverb_mix", "MIX" }, { "reverb_size", "SIZE" }, { "reverb_damping", "DAMPING" } };
            reverbPanel = std::make_unique<EffectPanel> (processor, "REVERB", ancient::theme::blue, reverbNames,
                [proc] (int index)
                {
                    const auto& preset = ancient::reverbPresets[index];
                    setValue (*proc, "reverb_mix", preset.mix);
                    setValue (*proc, "reverb_size", preset.size);
                    setValue (*proc, "reverb_damping", preset.damping);
                },
                reverbKnobs);

            const std::vector<std::pair<juce::String, juce::String>> delayKnobs {
                { "delay_mix", "MIX" }, { "delay_time", "TIME" }, { "delay_feedback", "FEEDBACK" }, { "delay_tone", "TONE" } };
            delayPanel = std::make_unique<EffectPanel> (processor, "DELAY", ancient::theme::amber, delayNames,
                [proc] (int index)
                {
                    const auto& preset = ancient::delayPresets[index];
                    setValue (*proc, "delay_mix", preset.mix);
                    setValue (*proc, "delay_time", preset.timeMs);
                    setValue (*proc, "delay_sync", (float) preset.sync);
                    setValue (*proc, "delay_feedback", preset.feedback);
                    setValue (*proc, "delay_tone", preset.tone);
                    setValue (*proc, "delay_mode", (float) preset.mode);
                },
                delayKnobs,
                std::vector<EffectChoice> { { "delay_sync", "SYNC", juce::StringArray (ancient::delaySyncNames, ancient::numDelaySyncs) },
                                            { "delay_mode", "MODE", { "Stereo", "Ping-Pong" } } });

            juce::StringArray chorusNames;
            for (const auto& preset : ancient::chorusPresets)
                chorusNames.add (preset.name);

            const std::vector<std::pair<juce::String, juce::String>> chorusKnobs {
                { "chorus_mix", "MIX" }, { "chorus_rate", "RATE" }, { "chorus_depth", "DEPTH" }, { "chorus_feedback", "FEEDBACK" } };
            chorusPanel = std::make_unique<EffectPanel> (processor, "CHORUS", ancient::theme::purple, chorusNames,
                [proc] (int index)
                {
                    const auto& preset = ancient::chorusPresets[index];
                    setValue (*proc, "chorus_mix", preset.mix);
                    setValue (*proc, "chorus_rate", preset.rate);
                    setValue (*proc, "chorus_depth", preset.depth);
                    setValue (*proc, "chorus_type", (float) preset.type);
                    setValue (*proc, "chorus_feedback", preset.feedback);
                },
                chorusKnobs, std::vector<EffectChoice> { { "chorus_type", "TYPE", { "Chorus", "Flanger", "Phaser" } } });

            juce::StringArray driveNames;
            for (const auto& preset : ancient::drivePresets)
                driveNames.add (preset.name);

            const std::vector<std::pair<juce::String, juce::String>> driveKnobs {
                { "drive_mix", "MIX" }, { "drive_amount", "AMOUNT" } };
            drivePanel = std::make_unique<EffectPanel> (processor, "DRIVE", ancient::theme::glitch, driveNames,
                [proc] (int index)
                {
                    const auto& preset = ancient::drivePresets[index];
                    setValue (*proc, "drive_mix", preset.mix);
                    setValue (*proc, "drive_amount", preset.amount);
                },
                driveKnobs);

            addAndMakeVisible (*reverbPanel);
            addAndMakeVisible (*delayPanel);
            addAndMakeVisible (*chorusPanel);
            addAndMakeVisible (*drivePanel);
        }

        void resized() override
        {
            // Four columns in signal order: drive, chorus, delay, reverb.
            // The panels sit at the top at a fixed height, rather than stretching down the whole tab.
            auto b = getLocalBounds().reduced (6);
            b = b.removeFromTop (juce::jmin (b.getHeight(), 340));
            const int quarter = b.getWidth() / 4;
            drivePanel->setBounds (b.removeFromLeft (quarter).reduced (6, 0));
            chorusPanel->setBounds (b.removeFromLeft (quarter).reduced (6, 0));
            delayPanel->setBounds (b.removeFromLeft (quarter).reduced (6, 0));
            reverbPanel->setBounds (b.reduced (6, 0));
        }

    void selectPresets (int reverbIndex, int delayIndex, int chorusIndex, int driveIndex)
    {
        reverbPanel->selectPreset (reverbIndex);
        delayPanel->selectPreset (delayIndex);
        chorusPanel->selectPreset (chorusIndex);
        drivePanel->selectPreset (driveIndex);
    }

    private:
        static void setValue (AncientSynthProcessor& processor, const char* id, float value)
        {
            if (auto* param = processor.apvts.getParameter (id))
                param->setValueNotifyingHost (param->convertTo0to1 (value));
        }

        std::unique_ptr<EffectPanel> reverbPanel, delayPanel, chorusPanel, drivePanel;
    };

    ancient::theme::LookAndFeel laf;
    juce::TooltipWindow tooltipWindow { this, 400 };  // shows a knob's automator amounts on hover

    // How notes are played: Poly, Mono or Legato, how long a note glides from the last, and how far velocity
    // sets the volume and the filter cutoffs. It sits at the right end of the bottom row.
    struct VoicePanel : juce::Component
    {
        explicit VoicePanel (AncientSynthProcessor& processor)
            : titleBox ("VOICE", ancient::theme::amber, 14.0f),
              mode (processor.apvts, "voice_mode", "Mode"),
              glide (processor, "glide", "Glide", ancient::theme::amber, false),
              velAmp (processor, "vel_amp", "V>Vol", ancient::theme::amber, false),
              velCutoff (processor, "vel_cutoff", "V>Cut", ancient::theme::amber, false)
        {
            addAndMakeVisible (titleBox);
            addAndMakeVisible (mode);
            addAndMakeVisible (glide);
            addAndMakeVisible (velAmp);
            addAndMakeVisible (velCutoff);
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (ancient::theme::amber, 0.07f));
            g.setColour (ancient::theme::boxOutline);
            ancient::theme::outlineSurface (g, b, 1.0f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (8);
            titleBox.setBounds (b.removeFromTop (26));
            b.removeFromTop (4);
            mode.setBounds (b.removeFromTop (42).reduced (2, 0));
            b.removeFromTop (2);

            const int width = b.getWidth() / 3;
            glide.setBounds (b.removeFromLeft (width));
            velAmp.setBounds (b.removeFromLeft (width));
            velCutoff.setBounds (b);
        }

        ancient::theme::Box titleBox;
        Choice mode;
        Knob glide, velAmp, velCutoff;
    };

    // The MPE zone, at the foot of the modulation column. Its knobs can be modulated.
    struct MpeZone : juce::Component
    {
        MpeZone (AncientSynthProcessor& processor)
            : titleBox ("MPE", ancient::theme::cyan, 14.0f)
        {
            addAndMakeVisible (titleBox);

            const std::pair<const char*, const char*> depths[] {
                { "mpe_bend",     "Bend" },
                { "pitch_lock",   "Pitch Lock" },
                { "mpe_pressure", "Press" },
                { "mpe_slide",    "Slide" },
                { "mpe_morph",    "Morph" },
            };

            for (const auto& [id, caption] : depths)
            {
                knobs.push_back (std::make_unique<Knob> (processor, id, caption, ancient::theme::cyan));
                addAndMakeVisible (*knobs.back());
            }
        }

        // The MPE knobs can take a source dropped on them, like the wave knobs.
        void gatherKnobs (std::vector<Knob*>& out)
        {
            for (auto& knob : knobs)
                out.push_back (knob.get());
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            ancient::theme::fillSurface (g, b, ancient::theme::box.interpolatedWith (ancient::theme::cyan, 0.10f));
            g.setColour (ancient::theme::cyan.withAlpha (0.75f));
            ancient::theme::outlineSurface (g, b, 1.5f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (10);
            titleBox.setBounds (b.removeFromTop (30));
            b.removeFromTop (4);

            // The knobs share the width equally.
            const int cellWidth = b.getWidth() / (int) knobs.size();
            for (auto& knob : knobs)
                knob->setBounds (b.removeFromLeft (cellWidth));
        }

        ancient::theme::Box titleBox;
        std::vector<std::unique_ptr<Knob>> knobs;
    };
    // The MPE display along the bottom. The horizontal axis is pitch: one column per
    // semitone, C1 to C7, with each finger's bend moving it between columns. The
    // vertical axis is slide, with the centre line at zero. Marker size is pressure.
    struct MpeKeyboard : juce::Component,
                         private juce::Timer
    {
        explicit MpeKeyboard (AncientSynthProcessor& processor) : proc (processor)
        {
            modeBox.addItemList ({ "MPE Auto", "MPE On" }, 1);
            modeBox.setColour (juce::ComboBox::backgroundColourId, ancient::theme::box.brighter (0.05f));
            modeBox.setColour (juce::ComboBox::textColourId, ancient::theme::text);
            modeBox.setColour (juce::ComboBox::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
            modeBox.setColour (juce::ComboBox::arrowColourId, ancient::theme::phosphor);
            modeAttachment = std::make_unique<ComboAttachment> (proc.apvts, "mpe_mode", modeBox);
            addAndMakeVisible (modeBox);

            startTimerHz (30);
        }

        void resized() override
        {
            modeBox.setBounds (getLocalBounds().reduced (1).removeFromTop (22).removeFromRight (120).reduced (0, 2));
        }

        ~MpeKeyboard() override { stopTimer(); }

        static constexpr int lowNote = 24;  // C1
        static constexpr int highNote = 96; // C7
        static constexpr int numKeys = highNote - lowNote + 1;
        static constexpr float keyHeight = 30.0f;

        static bool isBlackKey (int note) noexcept
        {
            const int pc = note % 12;
            return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        }

        void paint (juce::Graphics& g) override
        {
            auto full = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (ancient::theme::box);
            g.fillRect (full);
            g.setColour (ancient::theme::boxOutline);
            g.drawRect (full, 1.0f);

            // Status line: whether MPE is in effect, and which channels are members.
            const auto strip = full.removeFromTop (22.0f);
            const int lower = proc.zoneLower.load();
            const int upper = proc.zoneUpper.load();
            juce::String status;
            if (lower > 0)
                status = "MPE ON: lower zone, " + juce::String (lower) + " channels";
            if (upper > 0)
                status += (status.isEmpty() ? "" : "  |  ") + juce::String ("upper zone, ") + juce::String (upper) + " channels";
            if (status.isEmpty())
                status = "MPE OFF: no MPE config message yet. Set MPE to On to force it.";

            // The controls of an ordinary keyboard sit in the strip's right-hand side, left of the mode box.
            auto controls = strip.withTrimmedRight (130.0f);
            const auto controlsArea = controls.removeFromRight (440.0f);
            paintControls (g, controlsArea);

            g.setColour (lower > 0 || upper > 0 ? ancient::theme::phosphor : ancient::theme::glitch);
            g.setFont (ancient::theme::mono (11.0f));
            g.drawText (status, controls, juce::Justification::centredLeft, false);

            const auto keys = full.removeFromBottom (keyHeight);
            const auto plane = full.reduced (0.0f, 4.0f);
            const float colW = keys.getWidth() / (float) numKeys;

            // Keys: a column per semitone. A key is lit while a finger is on it.
            bool pressed[numKeys] {};
            for (auto& f : proc.fingers)
                if (f.active.load())
                {
                    const int i = f.note.load() - lowNote;
                    if (i >= 0 && i < numKeys)
                        pressed[i] = true;
                }

            for (int i = 0; i < numKeys; ++i)
            {
                const int note = lowNote + i;
                const auto col = juce::Rectangle<float> (keys.getX() + i * colW, keys.getY(), colW - 1.0f, keys.getHeight());

                juce::Colour fill = isBlackKey (note) ? ancient::theme::keyBlack : ancient::theme::keyWhite;
                if (pressed[i])
                    fill = ancient::theme::phosphor.darker (0.45f);

                g.setColour (fill);
                g.fillRect (col);

                if (note % 12 == 0)
                {
                    g.setColour (ancient::theme::text);
                    g.setFont (ancient::theme::mono (10.0f));
                    g.drawText ("C" + juce::String (note / 12 - 1), col.toNearestInt().translated (3, 0),
                                juce::Justification::centredLeft, false);
                }
            }

            // Centre line for zero slide, and axis labels.
            const float midY = plane.getCentreY();
            g.setColour (ancient::theme::boxOutline);
            g.drawHorizontalLine ((int) midY, plane.getX(), plane.getRight());

            g.setColour (ancient::theme::text.withAlpha (0.6f));
            g.setFont (ancient::theme::mono (10.0f));
            g.drawText ("SLIDE +", plane.toNearestInt().removeFromTop (14).removeFromLeft (80), juce::Justification::centredLeft, false);
            g.drawText ("SLIDE -", plane.toNearestInt().removeFromBottom (14).removeFromLeft (80), juce::Justification::centredLeft, false);
            g.drawText ("PITCH >", plane.toNearestInt().removeFromBottom (14).removeFromRight (80), juce::Justification::centredRight, false);

            // One marker per held finger. Each voice has its own colour.
            const juce::Colour palette[] { ancient::theme::amber, ancient::theme::cyan, ancient::theme::glitch,
                                           ancient::theme::phosphor, ancient::theme::purple };

            for (size_t i = 0; i < proc.fingers.size(); ++i)
            {
                const auto& f = proc.fingers[i];
                if (! f.active.load())
                    continue;

                const float position = (float) f.note.load() + f.bend.load() - (float) lowNote;  // in columns
                const float x = plane.getX() + (position + 0.5f) * colW;
                const float y = midY - juce::jlimit (-1.0f, 1.0f, f.slide.load()) * plane.getHeight() * 0.45f;
                const float radius = 4.0f + juce::jlimit (0.0f, 1.0f, f.pressure.load()) * 7.0f;

                const auto colour = palette[i % 5];
                g.setColour (colour.withAlpha (0.25f));
                g.fillEllipse (x - radius * 2.0f, y - radius * 2.0f, radius * 4.0f, radius * 4.0f);
                g.setColour (colour);
                g.fillEllipse (x - radius, y - radius, radius * 2.0f, radius * 2.0f);
            }
        }

    private:
        // Pitch wheel (centred), mod wheel, aftertouch and the sustain pedal of a keyboard that isn't MPE.
        void paintControls (juce::Graphics& g, juce::Rectangle<float> area) const
        {
            g.setFont (ancient::theme::mono (10.0f));
            const float cellWidth = area.getWidth() / 4.0f;

            auto bar = [&] (juce::Rectangle<float> cell, const char* label, float value, bool centred)
            {
                g.setColour (ancient::theme::text.withAlpha (0.6f));
                g.drawText (label, cell.removeFromLeft (34.0f), juce::Justification::centredLeft, false);

                const auto track = cell.reduced (2.0f, 7.0f).withTrimmedRight (6.0f);
                g.setColour (ancient::theme::boxOutline);
                g.drawRect (track, 1.0f);

                g.setColour (ancient::theme::phosphor);
                if (centred)
                {
                    const float mid = track.getCentreX();
                    const float x = mid + juce::jlimit (-1.0f, 1.0f, value) * track.getWidth() * 0.5f;
                    g.fillRect (juce::Rectangle<float> (std::min (mid, x), track.getY() + 1.0f,
                                                        std::max (1.5f, std::abs (x - mid)), track.getHeight() - 2.0f));
                    g.setColour (ancient::theme::text.withAlpha (0.5f));
                    g.drawVerticalLine ((int) mid, track.getY(), track.getBottom());
                }
                else
                {
                    g.fillRect (track.reduced (1.0f).withWidth (juce::jlimit (0.0f, 1.0f, value) * (track.getWidth() - 2.0f)));
                }
            };

            auto cell = area;
            bar (cell.removeFromLeft (cellWidth), "PITCH", proc.wheelPitch.load(), true);
            bar (cell.removeFromLeft (cellWidth), "MOD", proc.wheelMod.load(), false);
            bar (cell.removeFromLeft (cellWidth), "AFTER", proc.wheelPressure.load(), false);

            const bool down = proc.pedalDown.load();
            auto pedal = cell.removeFromLeft (cellWidth);
            g.setColour (ancient::theme::text.withAlpha (0.6f));
            g.drawText ("SUS", pedal.removeFromLeft (34.0f), juce::Justification::centredLeft, false);
            const auto dot = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ pedal.getX() + 8.0f, pedal.getCentreY() });
            g.setColour (down ? ancient::theme::amber : ancient::theme::boxOutline);
            if (down)
                g.fillEllipse (dot);
            else
                g.drawEllipse (dot, 1.0f);
        }

        void timerCallback() override { repaint(); }

        AncientSynthProcessor& proc;
        juce::ComboBox modeBox;
        std::unique_ptr<ComboAttachment> modeAttachment;
    };

    ancient::theme::GlitchTitle title { "ANCIENT SYNTH", 26.0f };

    std::vector<std::unique_ptr<OscPanel>> oscPanels;
    std::vector<std::unique_ptr<FilterPanel>> filterPanels;
    ancient::ui::EnvGraph envGraph;
    // The modulation column: one tab per source (LFO 1-3, Random 1-3, ADSR 1-3). Each tab shows its panel.
    std::vector<std::unique_ptr<LfoPanel>> lfoPanels;
    std::vector<std::unique_ptr<SourcePanel>> randomPanels;
    std::vector<std::unique_ptr<SourcePanel>> adsrPanels;
    std::vector<std::unique_ptr<SourcePanel>> macroPanels;
    std::vector<juce::Component*> sourcePanels;  // every source's panel, by source index
    ancient::theme::TabButton sourceTabs[ancient::numSources];
    ancient::theme::TabButton synthTab, effectsTab;  // the top-right tabs: the synth, or the effects
    std::unique_ptr<EffectsPage> effectsPage;
    int page = 0;  // 0 synth, 1 effects
    void showPage (int pageIndex);
    std::function<void (const juce::String& paramId)> highlightPanel[ancient::numSources];  // highlights a knob's row
    int typeSelection[numTypes] {};  // which source of each type is shown, counted within the type
    MpeKeyboard mpeKeyboard;
    MpeZone mpeZone;
    std::unique_ptr<VoicePanel> voicePanel;
    std::vector<std::unique_ptr<Knob>> bottomKnobs; // amp envelope + master

    // The preset browser down the left, and the name of the loaded preset at the top.
    std::unique_ptr<PresetBrowser> browser;
    juce::Label presetName;
    void programChanged();  // a preset was loaded: show its name and its effects

    ancient::theme::ScanlineOverlay overlay; // drawn over everything, ignores the mouse

    std::vector<Knob*> modKnobs; // every knob an LFO can be dropped on

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AncientSynthPanel)
};

// What the host opens: a resizable window around one panel. Choosing a skin rebuilds the panel.
class AncientSynthEditor : public juce::AudioProcessorEditor
{
public:
    explicit AncientSynthEditor (AncientSynthProcessor& p);
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void buildPanel();

    static constexpr float minScale = 0.4f, maxScale = 2.0f;
    AncientSynthProcessor& synth;
    std::unique_ptr<AncientSynthPanel> panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AncientSynthEditor)
};
