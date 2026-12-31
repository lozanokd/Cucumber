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
    const juce::String getName() const override { return "Cucumber"; }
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
    bool loadSavedPreset (const juce::String& name);
    void deleteSavedPreset (const juce::String& name);
    void renameSavedPreset (const juce::String& oldName, const juce::String& newName);
    void exportMidi (const juce::File& file) const;
    void exportPreset (const juce::File& file) const;
    juce::ValueTree makePresetTree (const juce::String& name) const;
    void loadPresetTree (const juce::ValueTree& tree);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    class CucumberSound final : public juce::SynthesiserSound
    {
    public:
        bool appliesToNote (int) override { return true; }
        bool appliesToChannel (int) override { return true; }
    };
    class CucumberVoice final : public juce::SynthesiserVoice
    {
    public:
        explicit CucumberVoice (CucumberAudioProcessor& p) : owner (p) {}
        bool canPlaySound (juce::SynthesiserSound* sound) override { return dynamic_cast<CucumberSound*> (sound) != nullptr; }
        void startNote (int note, float velocity, juce::SynthesiserSound*, int pitchWheel) override;
        void stopNote (float velocity, bool allowTailOff) override;
        void pitchWheelMoved (int) override {}
        void controllerMoved (int, int) override {}
        void renderNextBlock (juce::AudioBuffer<float>&, int startSample, int numSamples) override;
        void prepare (double rate);
    private:
        CucumberAudioProcessor& owner;
        juce::ADSR envelope;
        juce::IIRFilter filter;
        double sampleRate = 44100.0;
        double phase = 0.0, phase2 = 0.0, noteHz = 440.0;
        float velocity = 0.0f, pan = 0.0f, detune = 0.0f, width = 75.0f;
        int wave = 0, category = 0;
        float cutoff = 8000.0f, resonance = 0.7f, distortion = 0.0f;
        bool tail = false;
    };
    juce::Synthesiser synth;
    juce::MidiMessageCollector auditionMidi;
    juce::Reverb reverb;
    juce::dsp::Chorus<float> chorus;
    juce::AudioBuffer<float> delayBuffer;
    int delayIndex = 0;
    std::atomic<int> sfxRemaining { 0 }, sfxTotal { 1 };
    double sfxPhase = 0.0;
    juce::String presetName { "Untitled Cucumber" };
    juce::Random random;
    juce::File presetFolder() const;
    void setFloat (const char* id, float value);
    float value (const char* id) const;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CucumberAudioProcessor)
};
