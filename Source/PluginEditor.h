#pragma once

#include "PluginProcessor.h"
#include "ScalableEditor.h"

namespace coroui
{
    const juce::Colour bg       { 0xff0e0b14 };
    const juce::Colour panel    { 0xff17121f };
    const juce::Colour panelHi  { 0xff221a2e };
    const juce::Colour violet   { 0xff9b5cff };
    const juce::Colour violetLo { 0xff4a2a7a };
    const juce::Colour text     { 0xffe9e2f5 };
    const juce::Colour textDim  { 0xff8a7fa0 };

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
        void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    };

    // Perilla con nombre y valor
    struct Knob : public juce::Component
    {
        Knob (const juce::String& name, bool small = false);
        void resized() override;
        juce::Slider slider;
        juce::Label label;
        bool isSmall;
    };
}

//==============================================================================
class VoiceStrip : public juce::Component
{
public:
    VoiceStrip (CoroAudioProcessor&, int index);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    CoroAudioProcessor& proc;
    const int index;
    juce::TextButton onButton;
    coroui::Knob interval { "INTERVALO" }, detune { "AFIN.", true }, pan { "PAN", true };
    juce::Slider level;
    juce::TextButton dblButton { "x2" };
    juce::Label intervalName, levelLabel, copiesLabel;
    float meter = 0.0f;
    bool isOn = false;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> aInt, aDet, aPan, aLvl;
    std::unique_ptr<BA> aOn, aDbl;
};

//==============================================================================
class CoroPanel : public juce::Component, private juce::Timer
{
public:
    explicit CoroPanel (CoroAudioProcessor&);
    ~CoroPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    CoroAudioProcessor& proc;
    coroui::LookAndFeel lnf;

    void rebuildPresetMenu();
    void presetChosen();
    void savePresetDialog();

    juce::ComboBox modeBox, keyBox, scaleBox, presetBox, reverbBox;
    juce::Label modeLbl, keyLbl, scaleLbl, presetLbl, noteLabel;
    juce::TextButton savePreset { "GUARDAR" };
    juce::Array<juce::File> userPresetFiles;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String shownPreset, shownReverb;

    juce::OwnedArray<VoiceStrip> strips;
    juce::TextButton allOn { "TODAS ON" }, allOff { "TODAS OFF" }, addLayer { "+ CAPA" }, removeLayer { juce::String::fromUTF8 ("\xe2\x88\x92 CAPA") };
    juce::Label layersLabel;

    coroui::Knob lead { "VOZ" }, choir { "CORO" }, width { "ANCHO" }, human { "HUMANIZAR" }, glide { "GLIDE" }, lowcut { "LOW CUT" };
    coroui::Knob rvSize { "TAMANO" }, rvDamp { "BRILLO" }, rvWidth { "ANCHO" }, rvPre { "PRE-DELAY" }, rvMix { "REV CORO" }, rvLead { "REV VOZ" }, out { "SALIDA" };
    juce::TextButton rvOn { "REVERB" };
    coroui::Knob ensN { "VOCES X CAPA" }, ensTime { "DESTIEMPO" }, ensSpread { "DISPERSION" };
    juce::TextButton ensOn { "MULTIVOZ" };
    juce::Label ensHint;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> sliderAtt;
    std::unique_ptr<CA> aMode, aKey, aScale;
    std::unique_ptr<BA> aRvOn, aEnsOn;

    juce::Rectangle<int> voicesArea, mixArea, ensArea, reverbArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CoroPanel)
};

using CoroAudioProcessorEditor = ScalableEditor<CoroPanel, CoroAudioProcessor>;
