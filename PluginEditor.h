#pragma once
#include "PluginProcessor.h"

class CucumberAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                            private juce::DragAndDropContainer,
                                            private juce::DragAndDropTarget,
                                            private juce::Timer
{
public:
    explicit CucumberAudioProcessorEditor (CucumberAudioProcessor&);
    ~CucumberAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDropped (const SourceDetails&) override;

private:
    class Ingredient final : public juce::TextButton
    {
    public:
        Ingredient (CucumberAudioProcessorEditor& e, int i) : TextButton (e.processor.getCategories()[i]), owner (e), index (i) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        void paintButton (juce::Graphics& g, bool, bool) override
        {
            auto box=getLocalBounds(); auto cx=box.getCentreX(); auto cy=box.getY()+11;
            g.setColour (juce::Colour (0xff37652f)); g.fillRoundedRectangle (juce::Rectangle<float> (cx-27.0f, cy-7.0f, 54.0f, 16.0f), 8.0f);
            g.setColour (juce::Colour (0xff77a94d)); g.drawRoundedRectangle (juce::Rectangle<float> (cx-27.0f, cy-7.0f, 54.0f, 16.0f), 8.0f, 1.0f);
            for (int n=0;n<5;++n) { g.setColour (juce::Colour (0xffa8c977)); g.fillEllipse (cx-18+n*8.0f,cy-2.0f,2.5f,2.5f); }
            g.setColour (juce::Colour (0xffd9dfd4)); g.setFont (11.0f); g.drawFittedText (getButtonText().toUpperCase(),box.withTop(box.getY()+21),juce::Justification::centred,1);
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (e.getDistanceFromDragStart() > 5) owner.startDragging (juce::var (index), this); }
        void mouseUp (const juce::MouseEvent& e) override { if (e.mouseWasClicked()) TextButton::mouseUp (e); }
    private: CucumberAudioProcessorEditor& owner; int index;
    };
    CucumberAudioProcessor& processor;
    juce::Image reference;
    juce::Label title, status, presetName, parameterText;
    juce::TextButton blendButton { "BLEND" }, playButton { "PLAY" }, regenButton { "REGENERATE" }, saveButton { "SAVE PRESET" }, exportMidiButton { "EXPORT MIDI" }, exportPresetButton { "EXPORT PRESET" }, libraryButton { "PRESET LIBRARY" };
    std::array<std::unique_ptr<Ingredient>, 10> ingredients;
    juce::TextButton yesButton { "YES" }, noButton { "NO" };
    std::array<std::unique_ptr<juce::TextButton>, 13> keys;
    bool confirming = false, blending = false;
    int selectedCategory = 0, blendTicks = 0;
    juce::FileChooser chooser { "Export Cucumber MIDI", juce::File(), "*.mid" };
    juce::FileChooser presetChooser { "Export Cucumber preset", juce::File(), "*.cucumber.xml" };
    void askBlend (int category);
    void startBlend();
    void finishBlend();
    void updatePresetDisplay();
    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CucumberAudioProcessorEditor)
};
