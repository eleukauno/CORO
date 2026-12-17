#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Ventana escalable: envuelve el panel original (que se dibuja siempre a su tamano base)
// y lo escala con la ventana. Se arrastra la esquina de abajo a la derecha (60 % a 200 %),
// se mantiene la proporcion y el tamano se guarda con el proyecto (proc.uiScale).
template <class Panel, class Proc>
class ScalableEditor : public juce::AudioProcessorEditor
{
public:
    explicit ScalableEditor (Proc& p) : juce::AudioProcessorEditor (&p), proc (p), panel (p)
    {
        addAndMakeVisible (panel);
        baseW = juce::jmax (1, panel.getWidth());
        baseH = juce::jmax (1, panel.getHeight());
        const float start = juce::jlimit (0.6f, 2.0f, proc.uiScale);
        setResizable (true, true);
        setResizeLimits (juce::roundToInt (baseW * 0.6f), juce::roundToInt (baseH * 0.6f), baseW * 2, baseH * 2);
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
        proc.uiScale = start;
        setSize (juce::roundToInt (baseW * start), juce::roundToInt (baseH * start));
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }

    void resized() override
    {
        const float s = (float) getWidth() / (float) baseW;
        proc.uiScale = s;
        panel.setBounds (0, 0, baseW, baseH);
        panel.setTransform (juce::AffineTransform::scale (s));
    }

    Panel& getPanel() { return panel; }

private:
    Proc& proc;
    Panel panel;
    int baseW = 1, baseH = 1;
};
