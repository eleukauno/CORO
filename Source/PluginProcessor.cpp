#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const juce::StringArray kKeys { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    const juce::StringArray kScales { "Mayor", "Menor", "Menor armonica", "Dorica", "Frigia", "Mixolidia", "Locria" };

    struct PresetVoice { bool on; int semis; float db; float pan; float cents; bool dbl; };
    struct Preset
    {
        const char* name;
        PresetVoice v[coro::kNumVoices];
        float width, humanize, rvSize, rvMix, choir;
    };

    // Valores por defecto de cada capa (semitonos): 3ra arriba, 5ta arriba, 4ta abajo, 8va arriba...
    const Preset kPresets[] =
    {
        { "Coro clasico",
          { { true, 4, -3, -0.5f, 0, false }, { true, 7, -4, 0.5f, 0, false }, { true, -5, -5, 0.0f, 0, false }, { false, 12, -8, -0.3f, 0, false },
            { false, -12, -6, 0.3f, 0, false }, { false, 9, -6, -0.7f, 0, false }, { false, -8, -6, 0.7f, 0, false }, { false, 0, -6, 0.0f, 8, false } },
          1.0f, 0.4f, 0.55f, 0.30f, -2.0f },
        { "Gospel",
          { { true, 4, -3, -0.6f, 0, true }, { true, 7, -4, 0.6f, 0, true }, { true, 12, -7, -0.3f, 0, false }, { true, -5, -5, 0.3f, 0, true },
            { true, -8, -7, -0.8f, 0, false }, { false, 9, -6, 0.8f, 0, false }, { false, -12, -6, 0.0f, 0, false }, { false, 0, -6, 0.0f, 8, false } },
          1.2f, 0.6f, 0.70f, 0.35f, -3.0f },
        { "Terceras",
          { { true, 4, -3, -0.5f, 0, true }, { true, -3, -4, 0.5f, 0, true }, { false, 7, -6, 0.0f, 0, false }, { false, 12, -8, -0.3f, 0, false },
            { false, -12, -6, 0.3f, 0, false }, { false, 9, -6, -0.7f, 0, false }, { false, -8, -6, 0.7f, 0, false }, { false, 0, -6, 0.0f, 8, false } },
          1.0f, 0.35f, 0.45f, 0.25f, -1.0f },
        { "Octavas",
          { { true, 12, -6, -0.4f, 0, false }, { true, -12, -4, 0.4f, 0, false }, { false, 7, -6, 0.0f, 0, false }, { false, 4, -6, 0.0f, 0, false },
            { false, -5, -6, 0.0f, 0, false }, { false, 9, -6, 0.0f, 0, false }, { false, -8, -6, 0.0f, 0, false }, { true, 0, -6, 0.0f, 9, true } },
          1.0f, 0.3f, 0.50f, 0.25f, -1.0f },
        { "Dobles anchos",
          { { true, 0, -4, -1.0f, 9, false }, { true, 0, -4, 1.0f, -9, false }, { false, 12, -10, 0.0f, 0, false }, { false, 7, -6, 0.0f, 0, false },
            { false, -5, -6, 0.0f, 0, false }, { false, 4, -6, 0.0f, 0, false }, { false, -12, -6, 0.0f, 0, false }, { false, 0, -6, 0.0f, 0, false } },
          1.0f, 0.7f, 0.35f, 0.15f, 0.0f },
        { "Fantasma",
          { { true, -12, -3, 0.0f, 0, true }, { true, -5, -5, -0.6f, 0, false }, { true, 7, -7, 0.6f, 0, false }, { true, 12, -10, 0.0f, 0, true },
            { false, 4, -6, -0.8f, 0, false }, { false, -8, -6, 0.8f, 0, false }, { false, 9, -6, 0.0f, 0, false }, { false, 0, -6, 0.0f, 8, false } },
          1.4f, 0.8f, 0.90f, 0.50f, -2.0f },
    };
}

//==============================================================================
CoroAudioProcessor::CoroAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CORO", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout CoroAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto dbAttr = AudioParameterFloatAttributes().withLabel ("dB");
    auto pctAttr = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; });

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Modo", StringArray { "Cromatico", "Escala" }, 1));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Tonalidad", kKeys, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Escala", kScales, 0));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "lead", 1 }, "Voz principal", NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), 0.0f, dbAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "choir", 1 }, "Coro", NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), -2.0f, dbAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Ancho", NormalisableRange<float> (0.0f, 1.5f, 0.01f), 1.0f, pctAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "human", 1 }, "Humanizar", NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.4f, pctAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "glide", 1 }, "Glide", NormalisableRange<float> (5.0f, 300.0f, 1.0f, 0.5f), 40.0f, AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "lowcut", 1 }, "Low cut", NormalisableRange<float> (20.0f, 800.0f, 1.0f, 0.4f), 120.0f, AudioParameterFloatAttributes().withLabel ("Hz")));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "rv_on", 1 }, "Reverb on", true));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "rv_size", 1 }, "Tamano", NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.55f, pctAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "rv_damp", 1 }, "Brillo", NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f, pctAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "rv_width", 1 }, "Ancho rev", NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f, pctAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "rv_mix", 1 }, "Reverb coro", NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.3f, pctAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "rv_lead", 1 }, "Reverb voz", NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.1f, pctAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Salida", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, dbAttr));

    const auto& def = kPresets[0];
    for (int v = 0; v < coro::kNumVoices; ++v)
    {
        const auto& p = def.v[v];
        const String n = "Capa " + String (v + 1) + " ";
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { vid (v, "on"), 1 }, n + "on", p.on));
        layout.add (std::make_unique<AudioParameterInt>  (ParameterID { vid (v, "int"), 1 }, n + "intervalo", -24, 24, p.semis,
                                                          AudioParameterIntAttributes().withStringFromValueFunction ([] (int x, int) { return (x > 0 ? "+" : "") + String (x) + " st"; })));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { vid (v, "lvl"), 1 }, n + "nivel", NormalisableRange<float> (-48.0f, 6.0f, 0.1f, 2.0f), p.db, dbAttr));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { vid (v, "pan"), 1 }, n + "pan", NormalisableRange<float> (-1.0f, 1.0f, 0.01f), p.pan));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { vid (v, "det"), 1 }, n + "afinacion", NormalisableRange<float> (-50.0f, 50.0f, 0.1f), p.cents, AudioParameterFloatAttributes().withLabel ("ct")));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { vid (v, "dbl"), 1 }, n + "doble", p.dbl));
    }
    return layout;
}

bool CoroAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void CoroAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    reverb.prepare (spec);
    reverb.reset();
    choirBuffer.setSize (2, samplesPerBlock);
    reverbBuffer.setSize (2, samplesPerBlock);
    monoIn.assign ((size_t) samplesPerBlock, 0.0f);
    for (auto* s : { &leadGain, &choirGain, &revMix, &revLeadSend, &outGain })
        s->reset (sampleRate, 0.03);
    pullParams();
    for (auto* s : { &leadGain, &choirGain, &revMix, &revLeadSend, &outGain })
        s->setCurrentAndTargetValue (s->getTargetValue());
}

void CoroAudioProcessor::pullParams()
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };

    coro::GlobalParams g;
    g.scaleMode = get ("mode") > 0.5f;
    g.key = (int) get ("key");
    g.scale = (int) get ("scale");
    g.width = get ("width");
    g.humanize = get ("human");
    g.glideMs = get ("glide");
    g.lowCutHz = get ("lowcut");

    std::array<coro::VoiceParams, coro::kNumVoices> vp {};
    for (int v = 0; v < coro::kNumVoices; ++v)
    {
        auto& p = vp[(size_t) v];
        p.on = get (vid (v, "on")) > 0.5f;
        p.semis = (int) std::lround (get (vid (v, "int")));
        p.gain = juce::Decibels::decibelsToGain (get (vid (v, "lvl")), -47.9f);
        p.pan = get (vid (v, "pan"));
        p.detuneCents = get (vid (v, "det"));
        p.doubled = get (vid (v, "dbl")) > 0.5f;
    }
    engine.setParams (g, vp);

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.69f * get ("rv_size");
    rp.damping = 1.0f - get ("rv_damp");
    rp.width = get ("rv_width");
    rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const bool rvOn = get ("rv_on") > 0.5f;
    leadGain.setTargetValue (juce::Decibels::decibelsToGain (get ("lead"), -59.9f));
    choirGain.setTargetValue (juce::Decibels::decibelsToGain (get ("choir"), -59.9f));
    revMix.setTargetValue (rvOn ? get ("rv_mix") : 0.0f);
    revLeadSend.setTargetValue (rvOn ? get ("rv_lead") : 0.0f);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (get ("out")));
}

void CoroAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels();
    if (n == 0) return;

    if ((int) monoIn.size() < n) { monoIn.resize ((size_t) n); }
    if (choirBuffer.getNumSamples() < n) { choirBuffer.setSize (2, n, false, false, true); reverbBuffer.setSize (2, n, false, false, true); }

    pullParams();

    // Si la entrada es mono, se duplica a la salida estereo
    if (inCh == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = buffer.getReadPointer (1);
    for (int i = 0; i < n; ++i) monoIn[(size_t) i] = 0.5f * (inL[i] + inR[i]);

    choirBuffer.clear (0, n);
    engine.process (monoIn.data(), choirBuffer.getWritePointer (0), choirBuffer.getWritePointer (1), n);

    float* cL = choirBuffer.getWritePointer (0);
    float* cR = choirBuffer.getWritePointer (1);
    float* rL = reverbBuffer.getWritePointer (0);
    float* rR = reverbBuffer.getWritePointer (1);
    float* oL = buffer.getWritePointer (0);
    float* oR = buffer.getWritePointer (1);

    // Envio a reverb: coro + parte de la voz principal
    for (int i = 0; i < n; ++i)
    {
        const float cg = choirGain.getNextValue();
        const float ls = revLeadSend.getNextValue();
        cL[i] *= cg; cR[i] *= cg;
        rL[i] = cL[i] + oL[i] * ls;
        rR[i] = cR[i] + oR[i] * ls;
    }
    {
        juce::dsp::AudioBlock<float> block (reverbBuffer);
        auto sub = block.getSubBlock (0, (size_t) n);
        reverb.process (juce::dsp::ProcessContextReplacing<float> (sub));
    }

    for (int i = 0; i < n; ++i)
    {
        const float lg = leadGain.getNextValue();
        const float rm = revMix.getNextValue();
        const float og = outGain.getNextValue();
        // el coro seco baja un poco cuando sube la reverb, para que no se infle el volumen
        const float dryChoir = 1.0f - 0.4f * rm;
        oL[i] = (oL[i] * lg + cL[i] * dryChoir + rL[i] * rm * 0.6f) * og;
        oR[i] = (oR[i] * lg + cR[i] * dryChoir + rR[i] * rm * 0.6f) * og;
    }
}

//==============================================================================
juce::StringArray CoroAudioProcessor::getPresetNames()
{
    juce::StringArray names;
    for (const auto& p : kPresets) names.add (p.name);
    return names;
}

void CoroAudioProcessor::setParam (const juce::String& id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
        p->endChangeGesture();
    }
}

void CoroAudioProcessor::applyPreset (int index)
{
    if (index < 0 || index >= (int) std::size (kPresets)) return;
    const auto& pr = kPresets[index];
    for (int v = 0; v < coro::kNumVoices; ++v)
    {
        const auto& p = pr.v[v];
        setParam (vid (v, "on"), p.on ? 1.0f : 0.0f);
        setParam (vid (v, "int"), (float) p.semis);
        setParam (vid (v, "lvl"), p.db);
        setParam (vid (v, "pan"), p.pan);
        setParam (vid (v, "det"), p.cents);
        setParam (vid (v, "dbl"), p.dbl ? 1.0f : 0.0f);
    }
    setParam ("width", pr.width);
    setParam ("human", pr.humanize);
    setParam ("rv_size", pr.rvSize);
    setParam ("rv_mix", pr.rvMix);
    setParam ("choir", pr.choir);
}

void CoroAudioProcessor::setAllVoices (bool on)
{
    for (int v = 0; v < coro::kNumVoices; ++v) setParam (vid (v, "on"), on ? 1.0f : 0.0f);
}

void CoroAudioProcessor::addLayer()
{
    for (int v = 0; v < coro::kNumVoices; ++v)
        if (apvts.getRawParameterValue (vid (v, "on"))->load() < 0.5f) { setParam (vid (v, "on"), 1.0f); return; }
}

void CoroAudioProcessor::removeLayer()
{
    for (int v = coro::kNumVoices - 1; v >= 0; --v)
        if (apvts.getRawParameterValue (vid (v, "on"))->load() > 0.5f) { setParam (vid (v, "on"), 0.0f); return; }
}

//==============================================================================
void CoroAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void CoroAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* CoroAudioProcessor::createEditor() { return new CoroAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CoroAudioProcessor(); }
