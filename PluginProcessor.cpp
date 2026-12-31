#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::StringArray categories { "Pads", "Synths", "Leads", "Arps", "Bass", "Plucks", "Keys", "Bells", "Textures", "808s" };
float randomBetween (juce::Random& r, float low, float high) { return low + r.nextFloat() * (high - low); }
float oscillator (int shape, double phase)
{
    const auto p = phase - std::floor (phase);
    switch (shape)
    {
        case 1: return 2.0f * static_cast<float> (p) - 1.0f;
        case 2: return p < 0.5 ? 1.0f : -1.0f;
        case 3: return static_cast<float> (1.0 - 4.0 * std::abs (p - 0.5));
        case 4: return static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * p) + 0.22 * std::sin (juce::MathConstants<double>::twoPi * 2.7 * p));
        default: return static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * p));
    }
}
}

CucumberAudioProcessor::CucumberAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PICKLE", createParameterLayout())
{
    for (int i = 0; i < 10; ++i) synth.addVoice (new CucumberVoice (*this));
    synth.addSound (new CucumberSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout CucumberAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("category", "Category", categories, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("wave", "Oscillator", juce::StringArray { "Sine", "Saw", "Square", "Triangle", "Digital" }, 0));
    p.push_back (std::make_unique<APF> ("cutoff", "Cutoff", juce::NormalisableRange<float> (80.0f, 18000.0f, 1.0f, 0.35f), 8000.0f));
    p.push_back (std::make_unique<APF> ("resonance", "Resonance", 0.1f, 12.0f, 0.7f));
    p.push_back (std::make_unique<APF> ("attack", "Attack", 0.002f, 3.0f, 0.02f));
    p.push_back (std::make_unique<APF> ("decay", "Decay", 0.02f, 4.0f, 0.5f));
    p.push_back (std::make_unique<APF> ("sustain", "Sustain", 0.0f, 1.0f, 0.65f));
    p.push_back (std::make_unique<APF> ("release", "Release", 0.02f, 5.0f, 0.45f));
    p.push_back (std::make_unique<APF> ("detune", "Detune", -40.0f, 40.0f, 6.0f));
    p.push_back (std::make_unique<APF> ("reverb", "Reverb", 0.0f, 0.8f, 0.18f));
    p.push_back (std::make_unique<APF> ("delay", "Delay", 0.0f, 0.7f, 0.1f));
    p.push_back (std::make_unique<APF> ("distortion", "Distortion", 0.0f, 1.0f, 0.08f));
    p.push_back (std::make_unique<APF> ("chorus", "Chorus", 0.0f, 1.0f, 0.15f));
    p.push_back (std::make_unique<APF> ("width", "Stereo Width", 0.0f, 100.0f, 65.0f));
    return { p.begin(), p.end() };
}

float CucumberAudioProcessor::value (const char* id) const { if (auto* v = state.getRawParameterValue (id)) return v->load(); return 0.0f; }
void CucumberAudioProcessor::setFloat (const char* id, float v)
{
    if (auto* p = state.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
}
juce::StringArray CucumberAudioProcessor::getCategories() const { return categories; }
juce::String CucumberAudioProcessor::getCategory() const { return categories [juce::jlimit (0, categories.size() - 1, juce::roundToInt (value ("category")))]; }

void CucumberAudioProcessor::prepareToPlay (double rate, int block)
{
    synth.setCurrentPlaybackSampleRate (rate);
    auditionMidi.reset (rate);
    delayBuffer.setSize (2, juce::jmax (1, static_cast<int> (rate * 0.37))); delayBuffer.clear(); delayIndex = 0; reverb.reset();
    chorus.prepare ({ rate, static_cast<juce::uint32> (juce::jmax (1, block)), static_cast<juce::uint32> (getTotalNumOutputChannels()) });
    for (int i = 0; i < synth.getNumVoices(); ++i) if (auto* voice = dynamic_cast<CucumberVoice*> (synth.getVoice (i))) voice->prepare (rate);
    juce::ignoreUnused (block);
}
void CucumberAudioProcessor::releaseResources() { synth.allNotesOff (0, false); }
void CucumberAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch) buffer.clear (ch, 0, buffer.getNumSamples());
    auditionMidi.removeNextBlockOfMessages (midi, buffer.getNumSamples());
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());
    auto sfx=sfxRemaining.load(); auto total=sfxTotal.load();
    if(sfx>0){for(int i=0;i<buffer.getNumSamples()&&sfx>0;++i,--sfx){auto env=juce::jlimit(0.0f,1.0f,static_cast<float>(sfx)/static_cast<float>(total));auto hz=95.0+28.0*env;auto sample=(static_cast<float>(std::sin(sfxPhase))*0.045f + static_cast<float>(std::sin(sfxPhase*1.47))*0.02f)*env;sfxPhase+=juce::MathConstants<double>::twoPi*hz/getSampleRate();buffer.addSample(0,i,sample);if(buffer.getNumChannels()>1)buffer.addSample(1,i,sample*.93f);}sfxRemaining.store(sfx);}
    auto wet = value ("reverb");
    if (wet > 0.001f)
    {
        juce::Reverb::Parameters rp; rp.roomSize = 0.35f + wet * 0.55f; rp.damping = 0.45f; rp.wetLevel = wet * 0.34f; rp.dryLevel = 1.0f; rp.width = value ("width") / 100.0f;
        reverb.setParameters (rp); reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples());
    }
    auto delay = value ("delay");
    if (delay > 0.001f)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i) { for (int ch = 0; ch < juce::jmin (2, buffer.getNumChannels()); ++ch) { auto in = buffer.getSample (ch, i); auto old = delayBuffer.getSample (ch, delayIndex); buffer.setSample (ch, i, in + old * delay * 0.55f); delayBuffer.setSample (ch, delayIndex, in + old * delay * 0.33f); } delayIndex = (delayIndex + 1) % delayBuffer.getNumSamples(); }
    }
    auto chorusAmount=value("chorus");
    if(chorusAmount>0.001f){chorus.setRate(0.08f+chorusAmount*0.7f);chorus.setDepth(chorusAmount*0.5f);chorus.setCentreDelay(9.0f+chorusAmount*14.0f);chorus.setFeedback(chorusAmount*0.12f);chorus.setMix(chorusAmount*0.24f);juce::dsp::AudioBlock<float> block(buffer);chorus.process(juce::dsp::ProcessContextReplacing<float>(block));}
}

void CucumberAudioProcessor::CucumberVoice::prepare (double rate) { sampleRate = rate; envelope.setSampleRate (rate); }
void CucumberAudioProcessor::CucumberVoice::startNote (int note, float vel, juce::SynthesiserSound*, int)
{
    velocity = vel; phase = phase2 = 0.0; tail = false;
    category = juce::roundToInt (owner.value ("category")); wave = juce::roundToInt (owner.value ("wave"));
    cutoff = owner.value ("cutoff"); resonance = owner.value ("resonance"); detune = owner.value ("detune"); width = owner.value ("width"); distortion = owner.value ("distortion");
    noteHz = juce::MidiMessage::getMidiNoteInHertz (note);
    pan = width < 1.0f ? 0.0f : std::sin (note * 0.37f) * (width / 100.0f) * 0.45f;
    juce::ADSR::Parameters adsr { owner.value ("attack"), owner.value ("decay"), owner.value ("sustain"), owner.value ("release") };
    envelope.setParameters (adsr); envelope.noteOn();
    filter.setCoefficients (juce::IIRCoefficients::makeLowPass (sampleRate, juce::jlimit (60.0f, static_cast<float> (sampleRate * 0.45), cutoff), juce::jlimit (0.1f, 12.0f, resonance)));
}
void CucumberAudioProcessor::CucumberVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff) { envelope.noteOff(); tail = true; } else { envelope.reset(); clearCurrentNote(); }
}
void CucumberAudioProcessor::CucumberVoice::renderNextBlock (juce::AudioBuffer<float>& out, int start, int count)
{
    if (! isVoiceActive()) return;
    auto inc = noteHz / sampleRate, inc2 = inc * std::pow (2.0, detune / 1200.0);
    for (int s = 0; s < count; ++s)
    {
        float x = (oscillator (wave, phase) * 0.7f + oscillator (wave == 0 ? 4 : wave, phase2) * 0.3f) * velocity;
        phase += inc; phase2 += inc2;
        if (distortion > 0.001f) x = std::tanh (x * (1.0f + distortion * 11.0f));
        x = filter.processSingleSampleRaw (x) * envelope.getNextSample() * 0.2f;
        if (out.getNumChannels() > 0) out.addSample (0, start + s, x * (1.0f - pan));
        if (out.getNumChannels() > 1) out.addSample (1, start + s, x * (1.0f + pan));
    }
    if (! envelope.isActive()) clearCurrentNote();
}

juce::StringArray CucumberAudioProcessor::generatePreset (int cat)
{
    static const juce::StringArray first { "Moss", "Glass", "Afterhours", "Soft", "Concrete", "Blue", "Static", "Velvet", "Dust", "Low" };
    static const juce::StringArray second { "Memory", "Signal", "Garden", "Machine", "Pressure", "Halo", "Rain", "Room", "Circuit", "Bloom" };
    setFloat ("category", static_cast<float> (juce::jlimit (0, 9, cat)));
    setFloat ("wave", static_cast<float> (random.nextInt (5)));
    setFloat ("cutoff", randomBetween (random, cat == 4 || cat == 9 ? 180.0f : 320.0f, cat == 7 ? 15000.0f : 10500.0f));
    setFloat ("resonance", randomBetween (random, 0.2f, 7.5f));
    setFloat ("attack", randomBetween (random, cat == 0 || cat == 8 ? 0.18f : 0.004f, cat == 0 || cat == 8 ? 1.4f : 0.22f));
    setFloat ("decay", randomBetween (random, 0.08f, 2.0f));
    setFloat ("sustain", randomBetween (random, 0.12f, 0.92f));
    setFloat ("release", randomBetween (random, 0.12f, 2.8f));
    setFloat ("detune", randomBetween (random, -18.0f, 18.0f));
    setFloat ("reverb", randomBetween (random, 0.03f, 0.56f));
    setFloat ("delay", randomBetween (random, 0.0f, 0.38f));
    setFloat ("distortion", randomBetween (random, cat == 4 || cat == 9 ? 0.15f : 0.0f, cat == 4 || cat == 9 ? 0.82f : 0.48f));
    setFloat ("chorus", randomBetween (random, 0.0f, 0.65f));
    setFloat ("width", randomBetween (random, 35.0f, 100.0f));
    presetName = first [random.nextInt (first.size())] + " " + second [random.nextInt (second.size())];
    return { presetName, getCategory() };
}

void CucumberAudioProcessor::auditionNote (int note, float velocity, int ms)
{
    auditionMidi.addMessageToQueue (juce::MidiMessage::noteOn (1, note, velocity));
    juce::MessageManager::callAsync ([this, note, ms] { juce::Timer::callAfterDelay (ms, [this, note] { auditionMidi.addMessageToQueue (juce::MidiMessage::noteOff (1, note)); }); });
}
void CucumberAudioProcessor::blendSound (int milliseconds) { auto samples=juce::jmax(1,static_cast<int>(getSampleRate()*milliseconds/1000.0));sfxTotal.store(samples);sfxRemaining.store(samples); }
juce::File CucumberAudioProcessor::presetFolder() const { auto f=juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("lozanokd/Pickle/Presets"); f.createDirectory(); return f; }
juce::ValueTree CucumberAudioProcessor::makePresetTree (const juce::String& name) const
{
    auto tree=const_cast<juce::AudioProcessorValueTreeState&>(state).copyState(); tree.setProperty ("presetName", name, nullptr); tree.setProperty ("plugin", "Pickle", nullptr); tree.setProperty ("vendor", "lozanokd", nullptr); return tree;
}
void CucumberAudioProcessor::savePreset (const juce::String& name)
{
    auto safe=name.trim().replaceCharacters ("\\/:*?\"<>|", "_________");
    auto xml=makePresetTree (safe).createXml(); if (xml != nullptr) xml->writeTo (presetFolder().getChildFile (safe + ".pickle.xml"));
}
juce::StringArray CucumberAudioProcessor::savedPresetNames() const
{
    juce::StringArray names; for (auto f : presetFolder().findChildFiles (juce::File::findFiles, false, "*.pickle.xml")) names.add (f.getFileNameWithoutExtension().upToLastOccurrenceOf (".cucumber", false, false)); return names;
}
bool CucumberAudioProcessor::loadSavedPreset (const juce::String& name)
{
    auto f=presetFolder().getChildFile (name + ".pickle.xml"); auto xml=juce::XmlDocument::parse (f); if (xml == nullptr) return false; loadPresetTree (juce::ValueTree::fromXml (*xml)); presetName=name; return true;
}
void CucumberAudioProcessor::deleteSavedPreset (const juce::String& name) { presetFolder().getChildFile (name + ".pickle.xml").deleteFile(); }
void CucumberAudioProcessor::renameSavedPreset (const juce::String& oldName, const juce::String& newName)
{
    auto from=presetFolder().getChildFile (oldName + ".pickle.xml"); auto to=presetFolder().getChildFile (newName.trim().replaceCharacters ("\\/:*?\"<>|", "_________") + ".pickle.xml");
    if (from.existsAsFile() && ! to.existsAsFile()) from.moveFileTo (to);
}
void CucumberAudioProcessor::loadPresetTree (const juce::ValueTree& tree) { if (tree.isValid()) state.replaceState (tree); }
void CucumberAudioProcessor::exportMidi (const juce::File& file) const
{
    juce::MidiMessageSequence seq; seq.addEvent (juce::MidiMessage::noteOn (1, 60, static_cast<juce::uint8> (96)), 0.0); seq.addEvent (juce::MidiMessage::noteOff (1, 60), 960.0); seq.updateMatchedPairs();
    juce::MidiFile midi; midi.setTicksPerQuarterNote (960); midi.addTrack (seq); auto stream=file.createOutputStream(); if (stream != nullptr) midi.writeTo (*stream);
}
void CucumberAudioProcessor::exportPreset (const juce::File& file) const { if (auto xml=makePresetTree (presetName).createXml()) xml->writeTo (file); }
void CucumberAudioProcessor::getStateInformation (juce::MemoryBlock& dest) { auto xml=makePresetTree (presetName).createXml(); if (xml != nullptr) copyXmlToBinary (*xml, dest); }
void CucumberAudioProcessor::setStateInformation (const void* data, int size) { if (auto xml=getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName ("PICKLE")) { loadPresetTree (juce::ValueTree::fromXml (*xml)); presetName=xml->getStringAttribute ("presetName", "Untitled Pickle"); } }
juce::AudioProcessorEditor* CucumberAudioProcessor::createEditor() { return new CucumberAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CucumberAudioProcessor(); }
