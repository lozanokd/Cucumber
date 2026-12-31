#pragma once
#include <JuceHeader.h>


class CucumberAudioProcessor final : public juce::AudioProcessor
{
public:
    CucumberAudioProcessor();
    ~CucumberAudioProcessor() override = default;


    void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Pickle"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;


    juce::AudioProcessorValueTreeState state;
    juce::String getPresetName() const { return presetName; }
    juce::String getCategory() const;
    juce::StringArray getCategories() const;
    juce::StringArray generatePreset (int categoryIndex);
    void auditionNote (int midiNote, float velocity, int milliseconds = 700);
    void blendSound (int milliseconds);
    void savePreset (const juce::String& name);
    juce::StringArray savedPresetNames() const;
