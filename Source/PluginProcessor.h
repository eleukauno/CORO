#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "dsp/HarmonyEngine.h"

class CoroAudioProcessor : public juce::AudioProcessor
{
public:
    float uiScale = 1.0f;   // tamano de la ventana (se guarda con el proyecto)
    CoroAudioProcessor();
    ~CoroAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "CORO"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- utilidades para la interfaz
    struct PresetInfo { juce::String name, category; };
    static juce::Array<PresetInfo> getFactoryPresets();
    static juce::StringArray getReverbPresetNames();
    void applyPreset (int index);
    void applyReverbPreset (int index);

    // presets propios (Documentos/CORO Presets)
    static juce::File getUserPresetFolder();
    juce::Array<juce::File> getUserPresets() const;
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);

    // nombre del ultimo preset elegido (se guarda con el proyecto)
    juce::String getCurrentPresetName() const   { return apvts.state.getProperty ("presetName").toString(); }
    juce::String getCurrentReverbName() const   { return apvts.state.getProperty ("reverbName").toString(); }
    void setAllVoices (bool on);
    void addLayer();
    void removeLayer();

    float getDetectedHz() const        { return engine.getDetectedHz(); }
    float getVoiceMeter (int v) const  { return engine.getMeter (v); }
    int   getVoiceShift (int v) const  { return engine.getCurrentShift (v); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::String vid (int v, const char* name) { return "v" + juce::String (v + 1) + "_" + name; }

private:
    void setParam (const juce::String& id, float plainValue);
    void pullParams();

    coro::HarmonyEngine engine;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> preDelayBuf;
    int preDelayPos = 0;
    juce::SmoothedValue<float> preDelaySm;
    juce::AudioBuffer<float> choirBuffer, reverbBuffer;
    std::vector<float> monoIn;
    juce::SmoothedValue<float> leadGain, choirGain, revMix, revLeadSend, outGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CoroAudioProcessor)
};
