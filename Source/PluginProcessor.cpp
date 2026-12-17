#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const juce::StringArray kKeys { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    const juce::StringArray kScales { "Mayor", "Menor", "Menor armonica", "Dorica", "Frigia", "Mixolidia", "Locria" };

    struct PresetVoice { bool on; int semis; float db; float pan; float cents; bool dbl; };
    constexpr PresetVoice OFF { false, 0, -6, 0.0f, 0, false };

    // Reverbs: tamano, brillo, ancho, pre-delay (ms), reverb coro, reverb voz
    struct ReverbPreset { const char* name; float size, bright, width, pre, mix, lead; };
    const ReverbPreset kReverbs[] =
    {
        { "Seco (sin reverb)", 0.30f, 0.50f, 1.0f,  0.0f, 0.00f, 0.00f },
        { "Estudio",           0.25f, 0.60f, 0.6f,  5.0f, 0.18f, 0.05f },
        { "Cuarto",            0.40f, 0.50f, 0.8f, 10.0f, 0.25f, 0.08f },
        { "Sala",              0.60f, 0.50f, 1.0f, 20.0f, 0.30f, 0.12f },
        { "Plate brillante",   0.55f, 0.85f, 1.0f, 15.0f, 0.30f, 0.15f },
        { "Iglesia",           0.85f, 0.45f, 1.0f, 35.0f, 0.45f, 0.22f },
        { "Catedral",          0.97f, 0.40f, 1.0f, 60.0f, 0.55f, 0.30f },
        { "Espacio infinito",  1.00f, 0.65f, 1.0f, 90.0f, 0.65f, 0.35f },
    };
    enum { RV_SECO, RV_ESTUDIO, RV_CUARTO, RV_SALA, RV_PLATE, RV_IGLESIA, RV_CATEDRAL, RV_INFINITO };

    struct Preset
    {
        const char* name;
        const char* category;
        PresetVoice v[coro::kNumVoices];
        float width, humanize, choir, lowcut;
        bool ens; int ensN; float offTime, spread;
        int reverb;
    };

    const Preset kPresets[] =
    {
        // ---------------- CORO
        { "Coro clasico", "CORO",
          { { true, 4, -3, -0.5f, 0, false }, { true, 7, -4, 0.5f, 0, false }, { true, -5, -5, 0.0f, 0, false }, { false, 12, -8, -0.3f, 0, false },
            { false, -12, -6, 0.3f, 0, false }, { false, 9, -6, -0.7f, 0, false }, { false, -8, -6, 0.7f, 0, false }, { false, 0, -6, 0.0f, 8, false } },
          1.0f, 0.4f, -2.0f, 120.0f, false, 3, 0.3f, 0.6f, RV_SALA },
        { "Coro de iglesia", "CORO",
          { { true, 4, -3, -0.5f, 0, false }, { true, 7, -4, 0.5f, 0, false }, { true, -5, -4, -0.2f, 0, false }, { true, -12, -6, 0.3f, 0, false },
            { true, 12, -9, 0.0f, 0, false }, { false, 9, -6, -0.7f, 0, false }, { false, -8, -6, 0.7f, 0, false }, OFF },
          1.1f, 0.5f, -2.0f, 110.0f, true, 3, 0.25f, 0.5f, RV_IGLESIA },
        { "Catedral (gregoriano)", "CORO",
          { { true, 0, -3, -0.3f, 0, false }, { true, -12, -4, 0.3f, 0, false }, { true, 7, -6, -0.6f, 0, false }, { true, -5, -6, 0.6f, 0, false },
            { false, 12, -9, 0.0f, 0, false }, OFF, OFF, OFF },
          1.0f, 0.5f, -1.0f, 80.0f, true, 4, 0.35f, 0.4f, RV_CATEDRAL },
        { "Coro angelical", "CORO",
          { { true, 12, -5, -0.5f, 0, false }, { true, 16, -8, 0.5f, 0, false }, { true, 7, -7, 0.0f, 0, false }, { true, 19, -11, 0.0f, 0, false },
            OFF, OFF, OFF, OFF },
          1.3f, 0.5f, -3.0f, 300.0f, true, 3, 0.2f, 0.6f, RV_CATEDRAL },
        { "Gospel", "CORO",
          { { true, 4, -3, -0.6f, 0, true }, { true, 7, -4, 0.6f, 0, true }, { true, 12, -7, -0.3f, 0, false }, { true, -5, -5, 0.3f, 0, true },
            { true, -8, -7, -0.8f, 0, false }, { false, 9, -6, 0.8f, 0, false }, { false, -12, -6, 0.0f, 0, false }, OFF },
          1.2f, 0.6f, -3.0f, 120.0f, true, 2, 0.15f, 0.5f, RV_IGLESIA },
        { "Terceras", "CORO",
          { { true, 4, -3, -0.5f, 0, true }, { true, -3, -4, 0.5f, 0, true }, OFF, OFF, OFF, OFF, OFF, OFF },
          1.0f, 0.35f, -1.0f, 120.0f, false, 3, 0.3f, 0.6f, RV_SALA },
        { "Octavas", "CORO",
          { { true, 12, -6, -0.4f, 0, false }, { true, -12, -4, 0.4f, 0, false }, OFF, OFF, OFF, OFF, OFF, { true, 0, -6, 0.0f, 9, true } },
          1.0f, 0.3f, -1.0f, 100.0f, false, 3, 0.3f, 0.6f, RV_PLATE },

        // ---------------- URBANO
        { "Dobles anchos", "URBANO",
          { { true, 0, -4, -1.0f, 9, false }, { true, 0, -4, 1.0f, -9, false }, OFF, OFF, OFF, OFF, OFF, OFF },
          1.0f, 0.7f, 0.0f, 120.0f, false, 3, 0.3f, 0.6f, RV_ESTUDIO },
        { "Stack R&B", "URBANO",
          { { true, 4, -3, -0.5f, 0, true }, { true, 7, -4, 0.5f, 0, true }, { true, 11, -9, -0.2f, 0, false }, { true, 12, -8, 0.2f, 0, false },
            OFF, OFF, OFF, OFF },
          1.1f, 0.5f, -2.0f, 150.0f, false, 3, 0.3f, 0.6f, RV_PLATE },
        { "Ad-libs trap", "URBANO",
          { { true, 12, -6, -0.8f, 0, false }, { true, -12, -5, 0.8f, 0, false }, { true, 0, -8, 0.0f, 9, false }, OFF, OFF, OFF, OFF, OFF },
          1.2f, 0.5f, -2.0f, 200.0f, true, 2, 0.6f, 0.6f, RV_PLATE },
        { "Fantasma", "URBANO",
          { { true, -12, -3, 0.0f, 0, true }, { true, -5, -5, -0.6f, 0, false }, { true, 7, -7, 0.6f, 0, false }, { true, 12, -10, 0.0f, 0, true },
            OFF, OFF, OFF, OFF },
          1.4f, 0.8f, -2.0f, 120.0f, false, 3, 0.3f, 0.6f, RV_INFINITO },
        { "Drill oscuro", "URBANO",
          { { true, -12, -3, 0.0f, 0, true }, { true, -24, -9, 0.0f, 0, false }, { true, -5, -7, -0.5f, 0, false }, OFF, OFF, OFF, OFF, OFF },
          1.0f, 0.4f, -1.0f, 60.0f, true, 2, 0.1f, 0.5f, RV_CUARTO },

        // ---------------- MULTIVOZ
        { "Tomas distintas (unisono)", "MULTIVOZ",
          { { true, 0, -3, -0.6f, 6, false }, { true, 0, -3, 0.6f, -6, false }, OFF, OFF, OFF, OFF, OFF, OFF },
          1.0f, 0.6f, -1.0f, 120.0f, true, 3, 0.7f, 0.7f, RV_ESTUDIO },
        { "Multitud", "MULTIVOZ",
          { { true, 4, -4, -0.6f, 0, false }, { true, 7, -5, 0.6f, 0, false }, { true, 0, -4, 0.0f, 0, false }, { true, -5, -6, -0.3f, 0, false },
            { true, -12, -7, 0.3f, 0, false }, OFF, OFF, OFF },
          1.4f, 0.9f, -3.0f, 120.0f, true, 5, 0.9f, 1.0f, RV_SALA },
        { "Ejercito grave", "MULTIVOZ",
          { { true, -12, -2, 0.0f, 0, false }, { true, -24, -8, 0.0f, 0, false }, { true, -5, -6, -0.4f, 0, false }, { true, 0, -8, 0.4f, 0, false },
            OFF, OFF, OFF, OFF },
          1.2f, 0.6f, -2.0f, 40.0f, true, 5, 0.5f, 0.8f, RV_IGLESIA },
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

    const auto& def0 = kPresets[0];
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "ens_on", 1 }, "Multivoz on", def0.ens));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "ens_n", 1 }, "Voces por capa", 2, 5, def0.ensN,
                                                     AudioParameterIntAttributes().withStringFromValueFunction ([] (int x, int) { return String (x) + " voces"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "ens_time", 1 }, "Destiempo", NormalisableRange<float> (0.0f, 1.0f, 0.01f), def0.offTime,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 120.0f)) + " ms"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "ens_spread", 1 }, "Dispersion", NormalisableRange<float> (0.0f, 1.0f, 0.01f), def0.spread, pctAttr));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "rv_on", 1 }, "Reverb on", true));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "rv_pre", 1 }, "Pre-delay", NormalisableRange<float> (0.0f, 200.0f, 1.0f, 0.6f), 20.0f, AudioParameterFloatAttributes().withLabel ("ms")));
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
    preDelayBuf.setSize (2, (int) (sampleRate * 0.25) + 4);
    preDelayBuf.clear();
    preDelayPos = 0;
    preDelaySm.reset (sampleRate, 0.1);
    for (auto* s : { &leadGain, &choirGain, &revMix, &revLeadSend, &outGain })
        s->reset (sampleRate, 0.03);
    pullParams();
    for (auto* s : { &leadGain, &choirGain, &revMix, &revLeadSend, &outGain, &preDelaySm })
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
    g.ensemble = get ("ens_on") > 0.5f;
    g.ensVoices = (int) std::lround (get ("ens_n"));
    g.offTime = get ("ens_time");
    g.ensSpread = get ("ens_spread");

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
    preDelaySm.setTargetValue (get ("rv_pre") * 0.001f * (float) getSampleRate());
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
    float* pdL = preDelayBuf.getWritePointer (0);
    float* pdR = preDelayBuf.getWritePointer (1);
    const int pdSize = preDelayBuf.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float cg = choirGain.getNextValue();
        const float ls = revLeadSend.getNextValue();
        cL[i] *= cg; cR[i] *= cg;
        pdL[preDelayPos] = cL[i] + oL[i] * ls;
        pdR[preDelayPos] = cR[i] + oR[i] * ls;
        // lectura con interpolacion lineal (pre-delay de la reverb)
        float rp = (float) preDelayPos - preDelaySm.getNextValue();
        if (rp < 0.0f) rp += (float) pdSize;
        const int i0 = (int) rp;
        const int i1 = (i0 + 1) % pdSize;
        const float fr = rp - (float) i0;
        rL[i] = pdL[i0] + (pdL[i1] - pdL[i0]) * fr;
        rR[i] = pdR[i0] + (pdR[i1] - pdR[i0]) * fr;
        preDelayPos = (preDelayPos + 1) % pdSize;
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
juce::Array<CoroAudioProcessor::PresetInfo> CoroAudioProcessor::getFactoryPresets()
{
    juce::Array<PresetInfo> list;
    for (const auto& p : kPresets) list.add ({ p.name, p.category });
    return list;
}

juce::StringArray CoroAudioProcessor::getReverbPresetNames()
{
    juce::StringArray names;
    for (const auto& r : kReverbs) names.add (r.name);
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

void CoroAudioProcessor::applyReverbPreset (int index)
{
    if (index < 0 || index >= (int) std::size (kReverbs)) return;
    const auto& r = kReverbs[index];
    setParam ("rv_on", r.mix > 0.0f || r.lead > 0.0f ? 1.0f : 0.0f);
    setParam ("rv_size", r.size);
    setParam ("rv_damp", r.bright);
    setParam ("rv_width", r.width);
    setParam ("rv_pre", r.pre);
    setParam ("rv_mix", r.mix);
    setParam ("rv_lead", r.lead);
    apvts.state.setProperty ("reverbName", juce::String (r.name), nullptr);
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
    setParam ("choir", pr.choir);
    setParam ("lowcut", pr.lowcut);
    setParam ("ens_on", pr.ens ? 1.0f : 0.0f);
    setParam ("ens_n", (float) pr.ensN);
    setParam ("ens_time", pr.offTime);
    setParam ("ens_spread", pr.spread);
    applyReverbPreset (pr.reverb);
    apvts.state.setProperty ("presetName", juce::String (pr.name), nullptr);
}

//==============================================================================
juce::File CoroAudioProcessor::getUserPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("CORO Presets");
}

juce::Array<juce::File> CoroAudioProcessor::getUserPresets() const
{
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*.coropreset");
    files.sort();
    return files;
}

bool CoroAudioProcessor::saveUserPreset (const juce::File& fileIn)
{
    auto file = fileIn.withFileExtension ("coropreset");
    file.getParentDirectory().createDirectory();
    auto state = apvts.copyState();
    state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    if (auto xml = state.createXml())
        if (xml->writeTo (file))
        {
            apvts.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
            return true;
        }
    return false;
}

bool CoroAudioProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    auto tree = juce::ValueTree::fromXml (*xml);
    // se cargan los parametros uno por uno para que el DAW se entere de cada cambio
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            for (const auto& child : tree)
                if (child.hasProperty ("id") && child.getProperty ("id").toString() == rp->getParameterID())
                    setParam (rp->getParameterID(), (float) child.getProperty ("value"));
    apvts.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    apvts.state.setProperty ("reverbName", tree.getProperty ("reverbName"), nullptr);
    return true;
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
    auto st = apvts.copyState();
    st.setProperty ("uiScale", uiScale, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, destData);
}

void CoroAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            uiScale = juce::jlimit (0.6f, 2.0f, (float) vt.getProperty ("uiScale", 1.0f));
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* CoroAudioProcessor::createEditor() { return new CoroAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CoroAudioProcessor(); }
