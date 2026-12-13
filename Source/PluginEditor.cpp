#include "PluginEditor.h"

using namespace coroui;

namespace
{
    const char* kNoteNames[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };

    juce::String arrow (int s)
    {
        if (s > 0) return juce::String::fromUTF8 (" \xe2\x86\x91");   // ↑
        if (s < 0) return juce::String::fromUTF8 (" \xe2\x86\x93");   // ↓
        return {};
    }

    juce::String chromaticName (int semis)
    {
        static const char* names[] = { "Unisono", "2da m", "2da M", "3ra m", "3ra M", "4ta", "Tritono", "5ta", "6ta m", "6ta M", "7ma m", "7ma M" };
        const int a = std::abs (semis);
        if (a == 12) return "8va" + arrow (semis);
        if (a == 24) return "2 8vas" + arrow (semis);
        juce::String n = names[a % 12];
        if (a > 12) n += " +8va";
        return n + arrow (semis);
    }

    juce::String diatonicName (int semis)
    {
        static const char* names[] = { "Unisono", "2da", "3ra", "4ta", "5ta", "6ta", "7ma" };
        const int deg = coro::scales::semisToDegrees (std::abs (semis));
        if (deg == 7) return "8va" + arrow (semis);
        if (deg == 14) return "2 8vas" + arrow (semis);
        juce::String n = names[deg % 7];
        if (deg > 7) n += " +8va";
        return n + arrow (semis);
    }

    juce::String signedSt (int s) { return (s > 0 ? "+" : "") + juce::String (s) + " st"; }
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (juce::Label::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, panelHi);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, violetLo);
    setColour (juce::ComboBox::arrowColourId, violet);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, violetLo);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, panel);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const float lineW = juce::jmax (2.5f, radius * 0.16f);
    const bool enabled = s.isEnabled();

    juce::Path track;
    track.addCentredArc (c.x, c.y, radius - lineW, radius - lineW, 0.0f, start, end, true);
    g.setColour (panelHi.brighter (0.15f));
    g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Los parametros bipolares (pan, afinacion, intervalo) pintan desde el centro
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (start + end) * 0.5f : start;
    juce::Path val;
    val.addCentredArc (c.x, c.y, radius - lineW, radius - lineW, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setColour (enabled ? violet : violetLo);
    g.strokePath (val, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float inner = radius - lineW * 2.2f;
    g.setColour (panelHi);
    g.fillEllipse (c.x - inner, c.y - inner, inner * 2.0f, inner * 2.0f);
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -inner + 2.0f, 3.0f, inner * 0.55f, 1.5f);
    g.setColour (enabled ? text : textDim);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = (float) x + (float) w * 0.5f;
    const float trackW = 6.0f;
    juce::Rectangle<float> track (cx - trackW * 0.5f, (float) y, trackW, (float) h);
    g.setColour (panelHi.brighter (0.15f));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (s.isEnabled() ? violet : violetLo);
    g.fillRoundedRectangle (track.withTop (pos), 3.0f);
    g.setColour (text);
    g.fillRoundedRectangle (cx - 13.0f, pos - 5.0f, 26.0f, 10.0f, 3.0f);
    g.setColour (bg);
    g.fillRect (cx - 8.0f, pos - 0.5f, 16.0f, 1.0f);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    juce::Colour fill = on ? violet : panelHi;
    if (over) fill = fill.brighter (0.12f);
    if (down) fill = fill.darker (0.2f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? violet.brighter (0.3f) : violetLo);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool down)
{
    drawButtonBackground (g, b, {}, over, down);
    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, 1);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (panelHi);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (violetLo);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::Path p;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    p.addTriangle (ax - 5.0f, ay - 2.5f, ax + 5.0f, ay - 2.5f, ax, ay + 3.5f);
    g.setColour (violet);
    g.fillPath (p);
}

Knob::Knob (const juce::String& name, bool small) : isSmall (small)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, small ? 14 : 16);
    slider.setColour (juce::Slider::textBoxTextColourId, textDim.brighter (0.3f));
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (small ? 10.0f : 11.5f, juce::Font::bold)));
    label.setColour (juce::Label::textColourId, textDim);
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (isSmall ? 13 : 16));
    slider.setBounds (r);
}

//==============================================================================
VoiceStrip::VoiceStrip (CoroAudioProcessor& p, int i) : proc (p), index (i)
{
    onButton.setButtonText ("CAPA " + juce::String (i + 1));
    onButton.setClickingTogglesState (true);
    dblButton.setClickingTogglesState (true);
    dblButton.setTooltip ("Doble: suma una copia extra de esta capa, abierta en estereo");
    addAndMakeVisible (onButton);
    addAndMakeVisible (interval);
    addAndMakeVisible (detune);
    addAndMakeVisible (pan);
    addAndMakeVisible (dblButton);

    interval.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    interval.slider.setMouseDragSensitivity (300);
    intervalName.setJustificationType (juce::Justification::centred);
    intervalName.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
    addAndMakeVisible (intervalName);

    level.setSliderStyle (juce::Slider::LinearVertical);
    level.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (level);
    copiesLabel.setJustificationType (juce::Justification::centred);
    copiesLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    copiesLabel.setColour (juce::Label::textColourId, violet.brighter (0.4f));
    copiesLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (copiesLabel);
    levelLabel.setJustificationType (juce::Justification::centred);
    levelLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    levelLabel.setColour (juce::Label::textColourId, textDim.brighter (0.3f));
    addAndMakeVisible (levelLabel);

    auto& s = proc.apvts;
    aOn  = std::make_unique<BA> (s, CoroAudioProcessor::vid (i, "on"), onButton);
    aDbl = std::make_unique<BA> (s, CoroAudioProcessor::vid (i, "dbl"), dblButton);
    aInt = std::make_unique<SA> (s, CoroAudioProcessor::vid (i, "int"), interval.slider);
    aDet = std::make_unique<SA> (s, CoroAudioProcessor::vid (i, "det"), detune.slider);
    aPan = std::make_unique<SA> (s, CoroAudioProcessor::vid (i, "pan"), pan.slider);
    aLvl = std::make_unique<SA> (s, CoroAudioProcessor::vid (i, "lvl"), level);
    level.setDoubleClickReturnValue (true, -6.0);
    pan.slider.setDoubleClickReturnValue (true, 0.0);
    detune.slider.setDoubleClickReturnValue (true, 0.0);
    refresh();
}

void VoiceStrip::refresh()
{
    isOn = onButton.getToggleState();
    const bool scaleMode = proc.apvts.getRawParameterValue ("mode")->load() > 0.5f;
    const int semis = (int) std::lround (interval.slider.getValue());
    if (scaleMode)
    {
        const int real = proc.getVoiceShift (index);
        intervalName.setText (diatonicName (semis) + "\n" + signedSt (isOn ? real : semis), juce::dontSendNotification);
    }
    else
        intervalName.setText (chromaticName (semis) + "\n" + signedSt (semis), juce::dontSendNotification);

    intervalName.setColour (juce::Label::textColourId, isOn ? text : textDim);
    levelLabel.setText (juce::String (level.getValue(), 1) + " dB", juce::dontSendNotification);
    {
        auto& s = proc.apvts;
        const bool ens = s.getRawParameterValue ("ens_on")->load() > 0.5f;
        const int base = ens ? (int) std::lround (s.getRawParameterValue ("ens_n")->load()) : 1;
        const int copies = juce::jmin (coro::kMaxCopies, base + (dblButton.getToggleState() ? 1 : 0));
        copiesLabel.setText (copies > 1 ? juce::String (copies) + " voces" : juce::String(), juce::dontSendNotification);
        copiesLabel.setVisible (isOn);
    }

    for (juce::Component* c : { (juce::Component*) &interval, (juce::Component*) &detune, (juce::Component*) &pan, (juce::Component*) &level, (juce::Component*) &dblButton })
        c->setAlpha (isOn ? 1.0f : 0.45f);

    const float m = proc.getVoiceMeter (index);
    if (std::abs (m - meter) > 0.003f) { meter = m; repaint(); }
}

void VoiceStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (isOn ? panelHi.withAlpha (0.9f) : panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (isOn ? violetLo : panelHi);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    // medidor de actividad al costado del fader
    auto lv = level.getBounds().toFloat();
    juce::Rectangle<float> m (lv.getRight() - 2.0f, lv.getY(), 4.0f, lv.getHeight());
    g.setColour (bg);
    g.fillRoundedRectangle (m, 2.0f);
    const float db = juce::Decibels::gainToDecibels (meter, -60.0f);
    const float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    g.setColour (violet.brighter (0.4f));
    g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * frac), 2.0f);
}

void VoiceStrip::resized()
{
    auto r = getLocalBounds().reduced (6);
    onButton.setBounds (r.removeFromTop (26));
    r.removeFromTop (6);
    interval.setBounds (r.removeFromTop (78));
    intervalName.setBounds (r.removeFromTop (34));
    r.removeFromTop (4);
    auto row = r.removeFromTop (66);
    detune.setBounds (row.removeFromLeft (row.getWidth() / 2));
    pan.setBounds (row);
    r.removeFromTop (4);
    dblButton.setBounds (r.removeFromBottom (24).reduced (10, 0));
    copiesLabel.setBounds (r.removeFromBottom (16));
    r.removeFromBottom (2);
    levelLabel.setBounds (r.removeFromBottom (16));
    level.setBounds (r.reduced (14, 2));
}

//==============================================================================
CoroAudioProcessorEditor::CoroAudioProcessorEditor (CoroAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    auto setupCombo = [this] (juce::ComboBox& box, juce::Label& lbl, const juce::String& name, const juce::StringArray& items)
    {
        box.addItemList (items, 1);
        addAndMakeVisible (box);
        lbl.setText (name, juce::dontSendNotification);
        lbl.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        lbl.setColour (juce::Label::textColourId, textDim);
        addAndMakeVisible (lbl);
    };
    auto& s = proc.apvts;
    setupCombo (modeBox, modeLbl, "MODO", s.getParameter ("mode")->getAllValueStrings());
    setupCombo (keyBox, keyLbl, "TONALIDAD", s.getParameter ("key")->getAllValueStrings());
    setupCombo (scaleBox, scaleLbl, "ESCALA", s.getParameter ("scale")->getAllValueStrings());
    setupCombo (presetBox, presetLbl, "PRESET", {});
    presetBox.setTextWhenNothingSelected ("Elegir preset...");
    rebuildPresetMenu();
    presetBox.onChange = [this] { presetChosen(); };
    savePreset.setTooltip ("Guardar la configuracion actual como preset propio");
    savePreset.onClick = [this] { savePresetDialog(); };
    addAndMakeVisible (savePreset);

    reverbBox.addItemList (CoroAudioProcessor::getReverbPresetNames(), 1);
    reverbBox.setTextWhenNothingSelected ("Tipo de reverb...");
    reverbBox.onChange = [this]
    {
        const int idx = reverbBox.getSelectedItemIndex();
        if (idx >= 0) proc.applyReverbPreset (idx);
    };
    addAndMakeVisible (reverbBox);
    aMode  = std::make_unique<CA> (s, "mode", modeBox);
    aKey   = std::make_unique<CA> (s, "key", keyBox);
    aScale = std::make_unique<CA> (s, "scale", scaleBox);

    noteLabel.setJustificationType (juce::Justification::centredRight);
    noteLabel.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    addAndMakeVisible (noteLabel);

    for (int i = 0; i < coro::kNumVoices; ++i)
        addAndMakeVisible (strips.add (new VoiceStrip (proc, i)));

    allOn.onClick  = [this] { proc.setAllVoices (true); };
    allOff.onClick = [this] { proc.setAllVoices (false); };
    addLayer.onClick = [this] { proc.addLayer(); };
    removeLayer.onClick = [this] { proc.removeLayer(); };
    for (auto* b : { &allOn, &allOff, &addLayer, &removeLayer }) addAndMakeVisible (b);
    layersLabel.setFont (juce::Font (juce::FontOptions (13.0f)));
    layersLabel.setColour (juce::Label::textColourId, textDim.brighter (0.3f));
    addAndMakeVisible (layersLabel);

    const std::pair<Knob*, const char*> knobs[] = {
        { &lead, "lead" }, { &choir, "choir" }, { &width, "width" }, { &human, "human" }, { &glide, "glide" }, { &lowcut, "lowcut" },
        { &rvSize, "rv_size" }, { &rvDamp, "rv_damp" }, { &rvWidth, "rv_width" }, { &rvPre, "rv_pre" }, { &rvMix, "rv_mix" }, { &rvLead, "rv_lead" }, { &out, "out" },
        { &ensN, "ens_n" }, { &ensTime, "ens_time" }, { &ensSpread, "ens_spread" } };
    for (auto& [k, id] : knobs)
    {
        addAndMakeVisible (*k);
        sliderAtt.push_back (std::make_unique<SA> (s, id, k->slider));
    }
    lead.slider.setDoubleClickReturnValue (true, 0.0);
    out.slider.setDoubleClickReturnValue (true, 0.0);
    human.slider.setTooltip ("Pequenas diferencias de tiempo y afinacion entre capas, como un coro real");
    glide.slider.setTooltip ("Que tan rapido siguen las armonias los cambios de nota");
    lowcut.slider.setTooltip ("Filtro de graves solo para las armonias");

    rvOn.setClickingTogglesState (true);
    addAndMakeVisible (rvOn);
    aRvOn = std::make_unique<BA> (s, "rv_on", rvOn);

    ensOn.setClickingTogglesState (true);
    ensOn.setTooltip ("Convierte cada capa en varias voces, como si fueran tomas grabadas en distintos momentos");
    addAndMakeVisible (ensOn);
    aEnsOn = std::make_unique<BA> (s, "ens_on", ensOn);
    ensTime.slider.setTooltip ("Cuanto se atrasa cada toma respecto de la otra (hasta 120 ms)");
    ensSpread.slider.setTooltip ("Cuanto se abren en estereo y se desafinan las copias entre si");
    ensHint.setText ("cada capa = varias tomas", juce::dontSendNotification);
    ensHint.setFont (juce::Font (juce::FontOptions (11.5f)));
    ensHint.setColour (juce::Label::textColourId, textDim);
    addAndMakeVisible (ensHint);

    setSize (1180, 800);
    startTimerHz (30);
}

CoroAudioProcessorEditor::~CoroAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void CoroAudioProcessorEditor::timerCallback()
{
    int active = 0;
    for (auto* st : strips) st->refresh();
    for (int v = 0; v < coro::kNumVoices; ++v)
        if (proc.apvts.getRawParameterValue (CoroAudioProcessor::vid (v, "on"))->load() > 0.5f) ++active;
    layersLabel.setText (juce::String (active) + " de " + juce::String (coro::kNumVoices) + " capas activas", juce::dontSendNotification);

    const bool ens = proc.apvts.getRawParameterValue ("ens_on")->load() > 0.5f;
    for (auto* k : { &ensN, &ensTime, &ensSpread }) k->setAlpha (ens ? 1.0f : 0.45f);

    // mostrar el nombre del preset / reverb elegidos (tambien al reabrir el proyecto)
    const auto pn = proc.getCurrentPresetName();
    if (pn != shownPreset)
    {
        shownPreset = pn;
        rebuildPresetMenu();
    }
    const auto rn = proc.getCurrentReverbName();
    if (rn != shownReverb)
    {
        shownReverb = rn;
        const int idx = CoroAudioProcessor::getReverbPresetNames().indexOf (rn);
        if (idx >= 0) reverbBox.setSelectedItemIndex (idx, juce::dontSendNotification);
        else reverbBox.setSelectedId (0, juce::dontSendNotification);
    }

    const bool scaleMode = proc.apvts.getRawParameterValue ("mode")->load() > 0.5f;
    keyBox.setEnabled (scaleMode);
    scaleBox.setEnabled (scaleMode);

    const float hz = proc.getDetectedHz();
    if (hz > 40.0f)
    {
        const int midi = (int) std::lround (69.0 + 12.0 * std::log2 (hz / 440.0));
        noteLabel.setText (juce::String (kNoteNames[coro::posMod (midi, 12)]) + juce::String (midi / 12 - 1)
                           + "   " + juce::String (juce::roundToInt (hz)) + " Hz", juce::dontSendNotification);
        noteLabel.setColour (juce::Label::textColourId, violet.brighter (0.3f));
    }
    else
    {
        noteLabel.setText ("--", juce::dontSendNotification);
        noteLabel.setColour (juce::Label::textColourId, textDim);
    }
}

void CoroAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    g.setColour (violet);
    g.setFont (juce::Font (juce::FontOptions (40.0f, juce::Font::bold)));
    g.drawText ("CORO", 20, 14, 140, 44, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText (juce::String::fromUTF8 ("armon\xc3\xad" "as \xc2\xb7 capas \xc2\xb7 reverb"), 22, 54, 200, 16, juce::Justification::centredLeft);

    g.setColour (textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("NOTA DETECTADA", getWidth() - 220, 16, 200, 14, juce::Justification::centredRight);

    for (auto area : { mixArea, ensArea, reverbArea })
    {
        g.setColour (panel);
        g.fillRoundedRectangle (area.toFloat(), 10.0f);
        g.setColour (panelHi);
        g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 10.0f, 1.0f);
    }
    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    g.drawText ("MEZCLA", mixArea.getX() + 16, mixArea.getY() + 10, 200, 20, juce::Justification::centredLeft);

    g.setColour (violetLo);
    g.fillRect (20, 78, getWidth() - 40, 1);
}

void CoroAudioProcessorEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (80).reduced (20, 10);
    header.removeFromLeft (190);
    noteLabel.setBounds (header.removeFromRight (190).withTrimmedTop (20));
    auto placeCombo = [&header] (juce::ComboBox& box, juce::Label& lbl, int w)
    {
        auto col = header.removeFromLeft (w);
        header.removeFromLeft (12);
        lbl.setBounds (col.removeFromTop (18));
        box.setBounds (col.removeFromTop (30));
    };
    placeCombo (modeBox, modeLbl, 130);
    placeCombo (keyBox, keyLbl, 100);
    placeCombo (scaleBox, scaleLbl, 160);
    placeCombo (presetBox, presetLbl, 230);
    savePreset.setBounds (header.removeFromLeft (86).withTrimmedTop (18).withHeight (30));

    r.removeFromTop (8);
    r = r.reduced (20, 0).withTrimmedBottom (10);
    auto right = r.removeFromRight (390);
    r.removeFromRight (16);

    auto bottom = r.removeFromBottom (52).withTrimmedTop (12);
    allOn.setBounds (bottom.removeFromLeft (110));  bottom.removeFromLeft (8);
    allOff.setBounds (bottom.removeFromLeft (110)); bottom.removeFromLeft (24);
    removeLayer.setBounds (bottom.removeFromLeft (100)); bottom.removeFromLeft (8);
    addLayer.setBounds (bottom.removeFromLeft (100)); bottom.removeFromLeft (16);
    layersLabel.setBounds (bottom);

    voicesArea = r.withTrimmedBottom (4);
    const int gap = 6;
    const int sw = (voicesArea.getWidth() - gap * (coro::kNumVoices - 1)) / coro::kNumVoices;
    for (int i = 0; i < coro::kNumVoices; ++i)
        strips[i]->setBounds (voicesArea.getX() + i * (sw + gap), voicesArea.getY(), sw, voicesArea.getHeight());

    right.removeFromBottom (4);
    mixArea = right.removeFromTop (232);
    right.removeFromTop (10);
    ensArea = right.removeFromTop (160);
    right.removeFromTop (10);
    reverbArea = right;

    auto layoutKnobs = [] (juce::Rectangle<int> area, std::initializer_list<Knob*> ks, int cols)
    {
        const int rows = ((int) ks.size() + cols - 1) / cols;
        const int kw = area.getWidth() / cols, kh = area.getHeight() / rows;
        int i = 0;
        for (auto* k : ks) { k->setBounds (area.getX() + (i % cols) * kw, area.getY() + (i / cols) * kh, kw, kh); ++i; }
    };
    auto mixInner = mixArea.reduced (12).withTrimmedTop (24);
    layoutKnobs (mixInner, { &lead, &choir, &width, &human, &glide, &lowcut }, 3);

    auto ensInner = ensArea.reduced (12);
    auto ensTop = ensInner.removeFromTop (26);
    ensOn.setBounds (ensTop.removeFromLeft (110).translated (4, 0));
    ensTop.removeFromLeft (12);
    ensHint.setBounds (ensTop);
    ensInner.removeFromTop (4);
    layoutKnobs (ensInner, { &ensN, &ensTime, &ensSpread }, 3);

    auto rvInner = reverbArea.reduced (12);
    auto rvTop = rvInner.removeFromTop (26);
    rvOn.setBounds (rvTop.removeFromLeft (110).translated (4, 0));
    rvTop.removeFromLeft (12);
    reverbBox.setBounds (rvTop.reduced (0, 0));
    rvInner.removeFromTop (6);
    layoutKnobs (rvInner, { &rvSize, &rvDamp, &rvWidth, &rvPre, &rvMix, &rvLead, &out }, 4);
}

//==============================================================================
void CoroAudioProcessorEditor::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    const auto factory = CoroAudioProcessor::getFactoryPresets();
    const auto current = proc.getCurrentPresetName();
    int selectId = 0;
    juce::String lastCat;
    for (int i = 0; i < factory.size(); ++i)
    {
        if (factory[i].category != lastCat)
        {
            if (lastCat.isNotEmpty()) presetBox.addSeparator();
            presetBox.addSectionHeading (factory[i].category);
            lastCat = factory[i].category;
        }
        presetBox.addItem (factory[i].name, i + 1);
        if (factory[i].name == current) selectId = i + 1;
    }

    userPresetFiles = proc.getUserPresets();
    presetBox.addSeparator();
    presetBox.addSectionHeading ("MIS PRESETS");
    for (int i = 0; i < userPresetFiles.size(); ++i)
    {
        presetBox.addItem (userPresetFiles[i].getFileNameWithoutExtension(), 1000 + i);
        if (userPresetFiles[i].getFileNameWithoutExtension() == current) selectId = 1000 + i;
    }
    presetBox.addItem ("Guardar preset actual...", 900);
    presetBox.addItem ("Abrir carpeta de presets", 901);
    presetBox.setSelectedId (selectId, juce::dontSendNotification);
}

void CoroAudioProcessorEditor::presetChosen()
{
    const int id = presetBox.getSelectedId();
    if (id <= 0) return;
    if (id == 900) { savePresetDialog(); presetBox.setSelectedId (0, juce::dontSendNotification); shownPreset = "#"; return; }
    if (id == 901)
    {
        auto folder = CoroAudioProcessor::getUserPresetFolder();
        folder.createDirectory();
        folder.startAsProcess();
        shownPreset = "#";
        return;
    }
    if (id >= 1000)
    {
        const int idx = id - 1000;
        if (idx < userPresetFiles.size()) proc.loadUserPreset (userPresetFiles[idx]);
        return;
    }
    proc.applyPreset (id - 1);
}

void CoroAudioProcessorEditor::savePresetDialog()
{
    auto folder = CoroAudioProcessor::getUserPresetFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Guardar preset de CORO", folder.getChildFile ("Mi coro.coropreset"), "*.coropreset");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (file != juce::File())
                                  proc.saveUserPreset (file);
                              shownPreset = "#";   // fuerza a reconstruir la lista
                          });
}
