// Test del plugin completo: procesa un WAV y guarda una captura de la interfaz
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File inFile (argc > 1 ? argv[1] : "/tmp/coro_in.wav");
    const juce::File outFile (argc > 2 ? argv[2] : "/tmp/coro_plugin_out.wav");
    const juce::File pngFile (argc > 3 ? argv[3] : "/tmp/coro_ui.png");

    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (inFile));
    if (reader == nullptr) { std::printf ("no pude leer %s\n", inFile.getFullPathName().toRawUTF8()); return 1; }
    const int n = (int) reader->lengthInSamples;
    juce::AudioBuffer<float> audio (2, n);
    reader->read (&audio, 0, n, 0, true, true);

    CoroAudioProcessor proc;
    proc.setPlayConfigDetails (2, 2, reader->sampleRate, 512);
    proc.prepareToPlay (reader->sampleRate, 512);
    proc.applyPreset (argc > 4 ? std::atoi (argv[4]) : 1);

    juce::MidiBuffer midi;
    float peak = 0.0f; bool bad = false;
    for (int i = 0; i < n; i += 512)
    {
        const int len = juce::jmin (512, n - i);
        juce::AudioBuffer<float> blk (audio.getArrayOfWritePointers(), 2, i, len);
        proc.processBlock (blk, midi);
    }
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < n; ++i) { const float s = audio.getSample (c, i); if (! std::isfinite (s)) bad = true; peak = juce::jmax (peak, std::abs (s)); }
    std::printf ("pico de salida: %.3f (%.1f dBFS)  nan/inf: %s\n", peak, juce::Decibels::gainToDecibels (peak), bad ? "SI" : "no");

    outFile.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (new juce::FileOutputStream (outFile), reader->sampleRate, 2, 24, {}, 0));
    writer->writeFromAudioSampleBuffer (audio, 0, n);
    writer.reset();

    // Estado guardado / restaurado
    juce::MemoryBlock state; proc.getStateInformation (state);
    CoroAudioProcessor proc2; proc2.setStateInformation (state.getData(), (int) state.getSize());
    std::printf ("estado restaurado: capa5 on=%.0f (esperado 1)\n", proc2.apvts.getRawParameterValue ("v5_on")->load());

    // Preset propio: guardar, cambiar algo y volver a cargarlo
    auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("test.coropreset");
    proc2.saveUserPreset (tmp);
    proc2.applyPreset (0);
    proc2.loadUserPreset (tmp);
    std::printf ("preset propio: capa5 on=%.0f ens_on=%.0f (esperado 1 1)\n",
                 proc2.apvts.getRawParameterValue ("v5_on")->load(), proc2.apvts.getRawParameterValue ("ens_on")->load());

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    pngFile.deleteFile();
    juce::FileOutputStream os (pngFile);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("captura: %dx%d\n", img.getWidth(), img.getHeight());
    ed.reset();
    return bad ? 2 : 0;
}
