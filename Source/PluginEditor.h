#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "Graphs.h"
#include "PluginProcessor.h"
#include "Theme.h"

class AncientSynthEditor : public juce::AudioProcessorEditor
{
public:
    explicit AncientSynthEditor (AncientSynthProcessor&);
    ~AncientSynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    // Called by the LFO tile while it is dragged (dropped == false) and when released (dropped == true).
    using DragCallback = std::function<void (juce::Point<int> screenPos, bool dropped)>;

    void lfoDragged (juce::Point<int> screenPos, bool dropped);

    // A rotary knob in a boxed cell with corner brackets and a value bar. Knobs
    // that can be modulated accept an LFO dropped onto them, and light up when assigned.
    struct Knob : juce::Component,
                  private juce::Timer
    {
        Knob (juce::AudioProcessorValueTreeState& state, const juce::String& id,
              const juce::String& caption, juce::Colour colour, bool modulatable = true)
            : apvts (state), paramId (id), accent (colour), canModulate (modulatable)
        {
            slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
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

            startTimerHz (15);
        }

        ~Knob() override { stopTimer(); }

        void resized() override
        {
            auto area = getLocalBounds().reduced (10, 8);
            auto labelArea = area.removeFromTop (22);

            // Leave room for the LFO badge when the knob is assigned.
            if (assignedShown)
                labelArea.removeFromRight (badgeWidth + 4);

            label.setBounds (labelArea);
            area.removeFromTop (2);
            slider.setBounds (area);
        }

        void paint (juce::Graphics& g) override
        {
            const float v = (float) slider.valueToProportionOfLength (slider.getValue());
            auto b = getLocalBounds().toFloat().reduced (1.0f);

            // Background glows in the section colour as the value rises.
            g.setColour (ancient::theme::box.interpolatedWith (accent, 0.04f + 0.30f * v));
            g.fillRect (b);
            g.setColour (ancient::theme::boxOutline.interpolatedWith (accent, 0.15f + 0.6f * v));
            g.drawRect (b, 1.0f);

            // Corner brackets in the section colour, brighter at high values.
            g.setColour (accent.withAlpha (0.45f + 0.55f * v));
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

            // Value bar along the bottom edge.
            auto bar = b.reduced (6.0f, 0.0f).withY (b.getBottom() - 6.0f).withHeight (3.0f);
            g.setColour (ancient::theme::boxOutline);
            g.fillRect (bar);
            g.setColour (accent);
            g.fillRect (bar.withWidth (bar.getWidth() * v));

            // Assigned to the LFO: purple border and a badge in the top-right corner.
            if (assignedShown)
            {
                g.setColour (ancient::theme::purple);
                g.drawRect (b, 2.0f);

                const auto badge = getLocalBounds().reduced (10, 8).removeFromTop (22)
                                       .removeFromRight (badgeWidth).withSizeKeepingCentre (badgeWidth, 14).toFloat();
                g.fillRoundedRectangle (badge, 3.0f);
                g.setColour (ancient::theme::background);
                g.setFont (ancient::theme::mono (9.0f));
                g.drawText ("LFO", badge, juce::Justification::centred, false);
            }

            // Highlight while an LFO is hovering over this knob.
            if (hover)
            {
                g.setColour (accent);
                g.drawRect (b.reduced (2.0f), 2.0f);
            }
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

        // Assigns the LFO at 50% when the knob has none; the amount is then
        // adjusted in the assignment list.
        void assignLfo()
        {
            hover = false;
            if (auto* amount = apvts.getParameter (ancient::modId (paramId)))
                if (amountValue() == 0.0f)
                    amount->setValueNotifyingHost (amount->convertTo0to1 (0.5f));
            repaint();
        }

        float amountValue() const
        {
            return apvts.getRawParameterValue (ancient::modId (paramId))->load();
        }

    private:
        void timerCallback() override
        {
            // Repaint while the value moves, so the bar follows the knob including automation.
            const float v = (float) slider.valueToProportionOfLength (slider.getValue());
            if (std::abs (v - lastValue) > 0.0005f)
            {
                lastValue = v;
                repaint();
            }

            if (canModulate)
            {
                const bool assigned = amountValue() != 0.0f;
                if (assigned != assignedShown)
                {
                    assignedShown = assigned;
                    label.setColour (juce::Label::textColourId,
                                     assigned ? ancient::theme::purple : ancient::theme::text);
                    resized();
                    repaint();
                }
            }
        }

        static constexpr int badgeWidth = 30;

        juce::AudioProcessorValueTreeState& apvts;
        juce::String paramId;
        juce::Colour accent;
        bool canModulate = true;
        bool hover = false;
        bool assignedShown = false;
        float lastValue = -1.0f;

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

    // One wave column: a titled box, wave graph on top, filter graph below, then the controls.
    struct OscPanel : juce::Component
    {
        OscPanel (juce::AudioProcessorValueTreeState& apvts, int index, juce::Colour accent)
            : titleBox ("WAVE " + juce::String (index + 1), accent, 14.0f),
              sectionColour (accent),
              waveGraph (apvts, index, accent),
              filterGraph (apvts, index, accent),
              wave      (apvts, ancient::oscId (index, "wave"), "Wave"),
              filter    (apvts, ancient::oscId (index, "filter_type"), "Filter"),
              voices    (apvts, ancient::oscId (index, "voices"), "Voices", accent),
              detune    (apvts, ancient::oscId (index, "detune"), "Detune", accent),
              pitch     (apvts, ancient::oscId (index, "pitch"), "Pitch", accent),
              level     (apvts, ancient::oscId (index, "level"), "Level", accent),
              cutoff    (apvts, ancient::oscId (index, "cutoff"), "Cutoff", accent),
              resonance (apvts, ancient::oscId (index, "resonance"), "Resonance", accent)
        {
            addAndMakeVisible (titleBox);
            addAndMakeVisible (waveGraph);
            addAndMakeVisible (filterGraph);
            addAndMakeVisible (wave);
            addAndMakeVisible (filter);
            addAndMakeVisible (voices);
            addAndMakeVisible (detune);
            addAndMakeVisible (pitch);
            addAndMakeVisible (level);
            addAndMakeVisible (cutoff);
            addAndMakeVisible (resonance);
        }

        void paint (juce::Graphics& g) override
        {
            // Dim background tinted with the section colour.
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (ancient::theme::box.interpolatedWith (sectionColour, 0.07f));
            g.fillRect (b);
            g.setColour (ancient::theme::boxOutline);
            g.drawRect (b, 1.0f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (10);
            titleBox.setBounds (b.removeFromTop (30));
            b.removeFromTop (6);

            waveGraph.setBounds (b.removeFromTop (140).reduced (0, 3));
            filterGraph.setBounds (b.removeFromTop (140).reduced (0, 3));

            auto comboRow = b.removeFromTop (50);
            const int half = comboRow.getWidth() / 2;
            wave.setBounds (comboRow.removeFromLeft (half).reduced (4, 0));
            filter.setBounds (comboRow.reduced (4, 0));

            auto rowA = b.removeFromTop (b.getHeight() / 2);
            const int third = rowA.getWidth() / 3;
            voices.setBounds (rowA.removeFromLeft (third));
            detune.setBounds (rowA.removeFromLeft (third));
            pitch.setBounds (rowA);

            const int thirdB = b.getWidth() / 3;
            level.setBounds (b.removeFromLeft (thirdB));
            cutoff.setBounds (b.removeFromLeft (thirdB));
            resonance.setBounds (b);
        }

        // Adds this panel's modulatable knobs to the list the editor uses for LFO drops.
        void gatherKnobs (std::vector<Knob*>& out)
        {
            out.insert (out.end(), { &voices, &detune, &pitch, &level, &cutoff, &resonance });
        }

        ancient::theme::Box titleBox;
        juce::Colour sectionColour;
        ancient::ui::WaveGraph waveGraph;
        ancient::ui::FilterGraph filterGraph;
        Choice wave;
        Choice filter;
        Knob voices;
        Knob detune;
        Knob pitch;
        Knob level;
        Knob cutoff;
        Knob resonance;
    };

    // The draggable LFO: a preview of its shape. Drag it onto any knob.
    struct LfoTile : juce::Component,
                     private juce::Timer
    {
        LfoTile (juce::AudioProcessorValueTreeState& state, DragCallback callback)
            : apvts (state), onDrag (std::move (callback))
        {
            startTimerHz (15);
        }

        ~LfoTile() override { stopTimer(); }

        void paint (juce::Graphics& g) override
        {
            static const ancient::Wave shapes[] { ancient::Wave::Sine, ancient::Wave::Triangle,
                                                  ancient::Wave::Saw, ancient::Wave::Square };
            const int shapeIndex = juce::jlimit (0, 3, juce::roundToInt (apvts.getRawParameterValue ("lfo_shape")->load()));

            auto full = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (ancient::theme::box);
            g.fillRect (full);
            g.setColour (ancient::theme::purple.withAlpha (0.8f));
            g.drawRect (full, 1.0f);
            g.setColour (ancient::theme::purple.withAlpha (0.4f));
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
            g.setColour (ancient::theme::purple);
            g.strokePath (path, juce::PathStrokeType (1.6f));

            g.setColour (ancient::theme::text.withAlpha (0.6f));
            g.setFont (ancient::theme::mono (10.0f, false));
            g.drawText ("DRAG ONTO A KNOB", full.removeFromBottom (16.0f), juce::Justification::centred, false);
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
        DragCallback onDrag;
    };

    // One row in the assignment list: a knob name and its amount, from -100% to +100%.
    struct AssignRow : juce::Component
    {
        AssignRow (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& name)
            : apvts (state), paramId (id)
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
            slider.setColour (juce::Slider::trackColourId, ancient::theme::purple);

            clearButton.setButtonText ("x");
            clearButton.onClick = [this] { slider.setValue (0.0, juce::sendNotificationSync); };

            addAndMakeVisible (nameLabel);
            addAndMakeVisible (slider);
            addAndMakeVisible (clearButton);

            attachment = std::make_unique<SliderAttachment> (apvts, ancient::modId (paramId), slider);
        }

        bool isAssigned() const
        {
            return apvts.getRawParameterValue (ancient::modId (paramId))->load() != 0.0f;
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
        juce::String paramId;

        juce::Label nameLabel;
        juce::Slider slider;
        juce::TextButton clearButton;
        std::unique_ptr<SliderAttachment> attachment;
    };

    // The right-hand column: LFO tile, rate and shape, and the assignment list.
    struct LfoPanel : juce::Component,
                      private juce::Timer
    {
        LfoPanel (juce::AudioProcessorValueTreeState& state, DragCallback onDrag)
            : titleBox ("LFO", ancient::theme::purple, 14.0f),
              tile (state, std::move (onDrag)),
              rate (state, "lfo_rate", "Rate", ancient::theme::purple, false),
              shape (state, "lfo_shape", "Shape")
        {
            assignedTitle.setText ("ASSIGNED", juce::dontSendNotification);
            assignedTitle.setFont (ancient::theme::mono (12.0f));
            assignedTitle.setColour (juce::Label::textColourId, ancient::theme::purple);

            for (const auto& target : ancient::modTargets())
            {
                rows.push_back (std::make_unique<AssignRow> (state, target.paramId, target.name));
                holder.addAndMakeVisible (*rows.back());
            }

            viewport.setViewedComponent (&holder, false);
            viewport.setScrollBarsShown (true, false);

            addAndMakeVisible (titleBox);
            addAndMakeVisible (tile);
            addAndMakeVisible (rate);
            addAndMakeVisible (shape);
            addAndMakeVisible (assignedTitle);
            addAndMakeVisible (viewport);

            startTimerHz (10);
        }

        ~LfoPanel() override { stopTimer(); }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (ancient::theme::box.interpolatedWith (ancient::theme::purple, 0.07f));
            g.fillRect (b);
            g.setColour (ancient::theme::boxOutline);
            g.drawRect (b, 1.0f);
        }

        void resized() override
        {
            auto b = getLocalBounds().reduced (10);
            titleBox.setBounds (b.removeFromTop (30));
            b.removeFromTop (6);
            tile.setBounds (b.removeFromTop (90).reduced (0, 4));

            auto knobRow = b.removeFromTop (110);
            rate.setBounds (knobRow.removeFromLeft (knobRow.getWidth() / 2));
            shape.setBounds (knobRow.reduced (6, 28));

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

        ancient::theme::Box titleBox;
        LfoTile tile;
        Knob rate;
        Choice shape;
        juce::Label assignedTitle;

        std::vector<std::unique_ptr<AssignRow>> rows;
        juce::Component holder;
        juce::Viewport viewport;

        std::vector<bool> shownState;
    };

    ancient::theme::LookAndFeel laf;
    ancient::theme::GlitchTitle title { "ANCIENT SYNTH", 26.0f };

    std::vector<std::unique_ptr<OscPanel>> oscPanels;
    ancient::ui::EnvGraph envGraph;
    LfoPanel lfoPanel;
    std::vector<std::unique_ptr<Knob>> bottomKnobs; // amp envelope + master

    juce::Label presetLabel;
    juce::ComboBox presetBox;

    ancient::theme::ScanlineOverlay overlay; // drawn over everything, ignores the mouse

    std::vector<Knob*> modKnobs; // every knob an LFO can be dropped on

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AncientSynthEditor)
};
