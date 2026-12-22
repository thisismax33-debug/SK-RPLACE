#include "PluginEditor.h"
#include <cmath>

namespace AuraColours
{
    const juce::Colour bgDark      { 0xff16191f };
    const juce::Colour panelBg     { 0xff1f242d };
    const juce::Colour panelBorder { 0xff323946 };
    const juce::Colour cyan        { 0xff36d1dc };
    const juce::Colour amber       { 0xfff0a943 };
    const juce::Colour textPrimary { 0xffeef2f6 };
    const juce::Colour textMuted   { 0xff9aa4b2 };
}

AuraLookAndFeel::AuraLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff14171c));
    setColour (juce::ComboBox::outlineColourId, AuraColours::panelBorder);
    setColour (juce::ComboBox::textColourId, AuraColours::textPrimary);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c2028));
    setColour (juce::PopupMenu::textColourId, AuraColours::textPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, AuraColours::cyan.withAlpha (0.28f));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff272d38));
    setColour (juce::TextButton::textColourOffId, AuraColours::textPrimary);
}

void AuraLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider& slider)
{
    const float radius = static_cast<float> (juce::jmin (width, height)) * 0.40f;
    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer track
    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff2c3340));
    g.strokePath (bgArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active arc
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    juce::Path valArc;
    valArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (accent);
    g.strokePath (valArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knob body
    const float innerR = radius * 0.74f;
    g.setColour (juce::Colour (0xff12151a));
    g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (juce::Colour (0xff3a4250));
    g.drawEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

    // Pointer line
    juce::Path p;
    p.addRectangle (-1.2f, -innerR + 2.0f, 2.4f, innerR * 0.55f);
    p.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (AuraColours::textPrimary);
    g.fillPath (p);
}

AuraMasteringSamplerAudioProcessorEditor::AuraMasteringSamplerAudioProcessorEditor (AuraMasteringSamplerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&auraLnF);
    setSize (1180, 680);

    // Header
    setupPresetBox (masterPresetBox, { "Modern Pop", "Telugu Melody Vocal", "Acoustic Warmth", "Club Punch", "Clean Reset" });
    masterPresetBox.onChange = [this] { audioProcessor.applyMasterPreset (masterPresetBox.getSelectedItemIndex()); };
    addAndMakeVisible (masterPresetBox);

    bypassButton.setClickingTogglesState (true);
    bypassButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffc0392b));
    addAndMakeVisible (bypassButton);

    loadSampleButton.setColour (juce::TextButton::buttonColourId, AuraColours::cyan.withAlpha (0.25f));
    loadSampleButton.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Select Sample Track (WAV / MP3 / FLAC)", juce::File(), "*.wav;*.mp3;*.aiff;*.flac");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f.existsAsFile())
                    audioProcessor.loadSampleFile (f);
            });
    };
    addAndMakeVisible (loadSampleButton);

    playSampleButton.setClickingTogglesState (true);
    playSampleButton.setColour (juce::TextButton::buttonOnColourId, AuraColours::cyan.darker (0.4f));
    playSampleButton.onClick = [this] { audioProcessor.setSamplePlaying (playSampleButton.getToggleState()); };
    addAndMakeVisible (playSampleButton);

    matchButton.setColour (juce::TextButton::buttonColourId, AuraColours::amber.withAlpha (0.30f));
    matchButton.onClick = [this] { audioProcessor.matchSampleToOriginal (partBox.getSelectedItemIndex()); repaint(); };
    setupPresetBox (partBox, { "Match: Full Mix", "Match: Vocals", "Match: Instruments" });
    addAndMakeVisible (partBox);
    addAndMakeVisible (matchButton);

    // Tabs
    auto makeTab = [this] (juce::TextButton& b, ActiveTab tab)
    {
        b.onClick = [this, tab]
        {
            activeTab = tab;
            repaint();
        };
        addAndMakeVisible (b);
    };
    makeTab (tabSamplerBtn, ActiveTab::Sampler);
    makeTab (tabOriginalBtn, ActiveTab::OriginalTrack);
    makeTab (tabComparisonBtn, ActiveTab::Comparison);

    // Stem Isolation
    setupPresetBox (isolationModeBox, { "Full Mix", "Isolate Vocals", "Isolate Instruments" });
    addAndMakeVisible (isolationModeBox);

    auto setupHSlider = [this] (juce::Slider& s, juce::Label& l, const juce::String& txt, juce::Colour col)
    {
        s.setSliderStyle (juce::Slider::LinearHorizontal);
        s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 18);
        s.setColour (juce::Slider::trackColourId, col);
        s.setColour (juce::Slider::thumbColourId, col);
        addAndMakeVisible (s);

        l.setText (txt, juce::dontSendNotification);
        l.setColour (juce::Label::textColourId, AuraColours::textPrimary);
        l.setFont (juce::FontOptions (12.5f));
        addAndMakeVisible (l);
    };
    setupHSlider (vocalIsoSlider, vocalIsoLabel, "Isolate Vocals (%)", AuraColours::cyan);
    setupHSlider (instIsoSlider,  instIsoLabel,  "Isolate Instruments (%)", AuraColours::amber);

    // 1) EQ
    setupKnob (eqLowSlider,  eqLowLabel,  "Low",  AuraColours::cyan);
    setupKnob (eqMidSlider,  eqMidLabel,  "Mid",  AuraColours::cyan);
    setupKnob (eqHighSlider, eqHighLabel, "High", AuraColours::cyan);
    setupKnob (eqGainSlider, eqGainLabel, "Gain", AuraColours::cyan);
    setupPresetBox (eqPresetBox, { "Flat", "Melody Vocal", "High-Pass Air", "Modern Pop", "Hip-Hop Warm", "Acoustic Clarity" });
    eqPresetBox.onChange = [this] { audioProcessor.applyEqPreset (eqPresetBox.getSelectedItemIndex()); };
    addAndMakeVisible (eqPresetBox);

    // 2) Compression
    setupKnob (compThreshSlider,  compThreshLabel,  "Threshold", AuraColours::amber);
    setupKnob (compRatioSlider,   compRatioLabel,   "Ratio",     AuraColours::amber);
    setupKnob (compAttackSlider,  compAttackLabel,  "Attack",    AuraColours::amber);
    setupKnob (compReleaseSlider, compReleaseLabel, "Release",   AuraColours::amber);
    setupPresetBox (compPresetBox, { "Smooth", "Vocal Control", "Master Glue", "Punchy Beat", "Gentle Limit" });
    compPresetBox.onChange = [this] { audioProcessor.applyCompPreset (compPresetBox.getSelectedItemIndex()); };
    addAndMakeVisible (compPresetBox);

    // 3) Delay
    setupKnob (delayTimeSlider, delayTimeLabel, "Time",     AuraColours::amber);
    setupKnob (delayFbSlider,   delayFbLabel,   "Feedback", AuraColours::amber);
    setupKnob (delayMixSlider,  delayMixLabel,  "Mix",      AuraColours::amber);
    delayPingPongBtn.setColour (juce::ToggleButton::tickColourId, AuraColours::cyan);
    addAndMakeVisible (delayPingPongBtn);
    setupPresetBox (delayPresetBox, { "Echo", "Vocal Slapback", "Ping-Pong Wide", "Analog Tape", "Ambient Dotted 1/8" });
    delayPresetBox.onChange = [this] { audioProcessor.applyDelayPreset (delayPresetBox.getSelectedItemIndex()); };
    addAndMakeVisible (delayPresetBox);

    // 4) Reverb
    setupKnob (revSizeSlider,  revSizeLabel,  "Size",    AuraColours::amber);
    setupKnob (revDecaySlider, revDecayLabel, "Decay",   AuraColours::amber);
    setupKnob (revDampSlider,  revDampLabel,  "Damping", AuraColours::amber);
    setupKnob (revMixSlider,   revMixLabel,   "Mix",     AuraColours::amber);
    setupPresetBox (revPresetBox, { "Hall", "Lush Vocal Plate", "Warm Room", "Cinema Space", "Tight Studio" });
    revPresetBox.onChange = [this] { audioProcessor.applyReverbPreset (revPresetBox.getSelectedItemIndex()); };
    addAndMakeVisible (revPresetBox);

    // 5) Stereo Imaging
    setupHSlider (stereoWidthSlider, stereoWidthLabel, "Width (%)", AuraColours::amber);
    setupPresetBox (stereoPresetBox, { "Natural", "Wide", "Ultra Wide", "Focused Vocal", "Mono Check" });
    stereoPresetBox.onChange = [this] { audioProcessor.applyStereoPreset (stereoPresetBox.getSelectedItemIndex()); };
    addAndMakeVisible (stereoPresetBox);

    // 6) Auto-Tune
    setupPresetBox (atKeyBox, { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" });
    setupPresetBox (atScaleBox, { "Chromatic", "Major", "Natural Minor" });
    addAndMakeVisible (atKeyBox);
    addAndMakeVisible (atScaleBox);
    setupKnob (atRetuneSlider,   atRetuneLabel,   "Retune",   AuraColours::amber);
    setupKnob (atHumanizeSlider, atHumanizeLabel, "Humanize", AuraColours::amber);
    setupPresetBox (atPresetBox, { "Off", "Vocal Natural", "Melody Soft", "Modern Pop", "Hard Tune" });
    atPresetBox.onChange = [this] { audioProcessor.applyAutoTunePreset (atPresetBox.getSelectedItemIndex()); };
    addAndMakeVisible (atPresetBox);

    // Output Fader
    outputGainSlider.setSliderStyle (juce::Slider::LinearVertical);
    outputGainSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 52, 20);
    outputGainSlider.setColour (juce::Slider::trackColourId, AuraColours::cyan);
    outputGainSlider.setColour (juce::Slider::thumbColourId, AuraColours::textPrimary);
    addAndMakeVisible (outputGainSlider);
    outputGainLabel.setText ("Output", juce::dontSendNotification);
    outputGainLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (outputGainLabel);

    // APVTS Attachments
    auto& v = audioProcessor.apvts;
    bypassAtt       = std::make_unique<ButtonAtt> (v, "bypass", bypassButton);
    isoModeAtt      = std::make_unique<ComboAtt>  (v, "isolationMode", isolationModeBox);
    vocalIsoAtt     = std::make_unique<SliderAtt> (v, "vocalLevel", vocalIsoSlider);
    instIsoAtt      = std::make_unique<SliderAtt> (v, "instLevel",  instIsoSlider);
    outputGainAtt   = std::make_unique<SliderAtt> (v, "outputGain", outputGainSlider);

    eqLowAtt        = std::make_unique<SliderAtt> (v, "eqLow",  eqLowSlider);
    eqMidAtt        = std::make_unique<SliderAtt> (v, "eqMid",  eqMidSlider);
    eqHighAtt       = std::make_unique<SliderAtt> (v, "eqHigh", eqHighSlider);
    eqGainAtt       = std::make_unique<SliderAtt> (v, "eqGain", eqGainSlider);
    eqPresetAtt     = std::make_unique<ComboAtt>  (v, "eqPreset", eqPresetBox);

    compThreshAtt   = std::make_unique<SliderAtt> (v, "compThresh",  compThreshSlider);
    compRatioAtt    = std::make_unique<SliderAtt> (v, "compRatio",   compRatioSlider);
    compAttackAtt   = std::make_unique<SliderAtt> (v, "compAttack",  compAttackSlider);
    compReleaseAtt  = std::make_unique<SliderAtt> (v, "compRelease", compReleaseSlider);
    compPresetAtt   = std::make_unique<ComboAtt>  (v, "compPreset",  compPresetBox);

    delayTimeAtt    = std::make_unique<SliderAtt> (v, "delayTime",     delayTimeSlider);
    delayFbAtt      = std::make_unique<SliderAtt> (v, "delayFeedback", delayFbSlider);
    delayMixAtt     = std::make_unique<SliderAtt> (v, "delayMix",      delayMixSlider);
    pingPongAtt     = std::make_unique<ButtonAtt> (v, "delayPingPong", delayPingPongBtn);
    delayPresetAtt  = std::make_unique<ComboAtt>  (v, "delayPreset",   delayPresetBox);

    revSizeAtt      = std::make_unique<SliderAtt> (v, "revSize",    revSizeSlider);
    revDecayAtt     = std::make_unique<SliderAtt> (v, "revDecay",   revDecaySlider);
    revDampAtt      = std::make_unique<SliderAtt> (v, "revDamping", revDampSlider);
    revMixAtt       = std::make_unique<SliderAtt> (v, "revMix",     revMixSlider);
    revPresetAtt    = std::make_unique<ComboAtt>  (v, "revPreset",  revPresetBox);

    stereoWidthAtt  = std::make_unique<SliderAtt> (v, "stereoWidth",  stereoWidthSlider);
    stereoPresetAtt = std::make_unique<ComboAtt>  (v, "stereoPreset", stereoPresetBox);

    atKeyAtt        = std::make_unique<ComboAtt>  (v, "atKey",      atKeyBox);
    atScaleAtt      = std::make_unique<ComboAtt>  (v, "atScale",    atScaleBox);
    atRetuneAtt     = std::make_unique<SliderAtt> (v, "atRetune",   atRetuneSlider);
    atHumanizeAtt   = std::make_unique<SliderAtt> (v, "atHumanize", atHumanizeSlider);
    atPresetAtt     = std::make_unique<ComboAtt>  (v, "atPreset",   atPresetBox);
    masterPresetAtt = std::make_unique<ComboAtt>  (v, "masterPreset", masterPresetBox);

    const char* fxIds[] = { "eqOn", "compOn", "delayOn", "revOn", "stereoOn", "atOn" };
    for (size_t i = 0; i < fxButtons.size(); ++i)
    {
        auto& btn = fxButtons[i];
        btn.setClickingTogglesState (true);
        btn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff1e8c5a));
        addAndMakeVisible (btn);
        fxAtts[i] = std::make_unique<ButtonAtt> (v, fxIds[i], btn);
    }

    startTimerHz (30);
}

AuraMasteringSamplerAudioProcessorEditor::~AuraMasteringSamplerAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AuraMasteringSamplerAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name, juce::Colour accent)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setColour (juce::Slider::rotarySliderFillColourId, accent);
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, AuraColours::textMuted);
    l.setFont (juce::FontOptions (11.5f));
    addAndMakeVisible (l);
}

void AuraMasteringSamplerAudioProcessorEditor::setupPresetBox (juce::ComboBox& box, const juce::StringArray& items)
{
    int id = 1;
    for (const auto& item : items)
        box.addItem (item, id++);
    box.setSelectedId (1, juce::dontSendNotification);
}

bool AuraMasteringSamplerAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".mp3") || f.endsWithIgnoreCase (".flac") || f.endsWithIgnoreCase (".aiff"))
            return true;
    return false;
}

void AuraMasteringSamplerAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (!files.isEmpty())
    {
        audioProcessor.loadSampleFile (juce::File (files[0]));
        repaint();
    }
}

void AuraMasteringSamplerAudioProcessorEditor::timerCallback()
{
    for (auto& btn : fxButtons)
        btn.setButtonText (btn.getToggleState() ? "ON" : "OFF");
    repaint();
}

void AuraMasteringSamplerAudioProcessorEditor::drawTopDisplay (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff101318));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (AuraColours::panelBorder);
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    auto inner = area.reduced (10);

    if (activeTab == ActiveTab::Comparison)
    {
        auto leftBox = inner.removeFromLeft (inner.getWidth() / 2 - 6);
        inner.removeFromLeft (12);
        auto rightBox = inner;

        std::array<float, AuraMasteringSamplerAudioProcessor::numSpectrumBins> origSpec {}, sampSpec {};
        audioProcessor.getOriginalSpectrum (origSpec);
        audioProcessor.getSampleSpectrum (sampSpec);

        auto drawSpecBox = [&] (juce::Rectangle<int> r, const juce::String& title, const auto& spec, juce::Colour col, float rmsDb, float widthEst)
        {
            g.setColour (col);
            g.setFont (juce::FontOptions (13.0f).withStyle ("Bold"));
            g.drawText (title, r.removeFromTop (18), juce::Justification::left);

            g.setColour (AuraColours::textMuted);
            g.setFont (juce::FontOptions (11.5f));
            g.drawText ("RMS: " + juce::String (rmsDb, 1) + " dB   |   Stereo Width: " + juce::String (static_cast<int> (widthEst * 100.0f)) + "%",
                        r.removeFromTop (16), juce::Justification::left);

            juce::Path p;
            const float w = static_cast<float> (r.getWidth());
            const float h = static_cast<float> (r.getHeight());
            p.startNewSubPath (static_cast<float> (r.getX()), static_cast<float> (r.getBottom()));
            for (size_t i = 0; i < spec.size(); ++i)
            {
                const float px = static_cast<float> (r.getX()) + (static_cast<float> (i) / static_cast<float> (spec.size() - 1)) * w;
                const float py = static_cast<float> (r.getBottom()) - spec[i] * h;
                p.lineTo (px, py);
            }
            p.lineTo (static_cast<float> (r.getRight()), static_cast<float> (r.getBottom()));
            p.closeSubPath();

            g.setColour (col.withAlpha (0.25f));
            g.fillPath (p);
            g.setColour (col);
            g.strokePath (p, juce::PathStrokeType (1.6f));
        };

        drawSpecBox (leftBox,  "ORIGINAL TRACK (Live Input)", origSpec, AuraColours::cyan,
                     audioProcessor.getOriginalRmsDb(), audioProcessor.getOriginalWidthEst());
        drawSpecBox (rightBox, "SAMPLE TRACK (" + audioProcessor.getLoadedSampleName() + ")", sampSpec, AuraColours::amber,
                     audioProcessor.getSampleRmsDb(), audioProcessor.getSampleWidthEst());
        return;
    }

    // Sampler or Original Track waveform view
    const bool showSample = (activeTab == ActiveTab::Sampler);
    std::array<float, 128> wave {};
    if (showSample) audioProcessor.getSampleWaveformPreview (wave);
    else            audioProcessor.getOriginalWaveform (wave);

    g.setColour (AuraColours::textMuted);
    g.setFont (juce::FontOptions (12.0f));
    const juce::String headerText = showSample
        ? ("Sample: " + audioProcessor.getLoadedSampleName() + "  (Drag & Drop audio file here)")
        : "Original Track (Real-time DAW Audio Stream)";
    g.drawText (headerText, inner.removeFromTop (18), juce::Justification::left);

    g.drawText (audioProcessor.getReport(), inner.removeFromBottom (16), juce::Justification::left);

    const float midY = static_cast<float> (inner.getCentreY());
    const float halfH = static_cast<float> (inner.getHeight()) * 0.44f;
    const float barW = static_cast<float> (inner.getWidth()) / 128.0f;

    for (int i = 0; i < 128; ++i)
    {
        const float amp = wave[static_cast<size_t> (i)] * halfH;
        const float bx = static_cast<float> (inner.getX()) + static_cast<float> (i) * barW;
        g.setColour (showSample ? AuraColours::cyan : AuraColours::amber);
        g.fillRect (bx, midY - amp, std::max (1.5f, barW - 1.0f), std::max (2.0f, amp * 2.0f));
    }
}

void AuraMasteringSamplerAudioProcessorEditor::drawEqCurve (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff101318));
    g.fillRoundedRectangle (area.toFloat(), 4.0f);

    const float low  = audioProcessor.apvts.getRawParameterValue ("eqLow")->load() / 12.0f;
    const float mid  = audioProcessor.apvts.getRawParameterValue ("eqMid")->load() / 12.0f;
    const float high = audioProcessor.apvts.getRawParameterValue ("eqHigh")->load() / 12.0f;

    const float cy = static_cast<float> (area.getCentreY());
    const float scaleY = static_cast<float> (area.getHeight()) * 0.36f;

    g.setColour (AuraColours::panelBorder);
    g.drawHorizontalLine (static_cast<int> (cy), static_cast<float> (area.getX()), static_cast<float> (area.getRight()));

    juce::Path curve;
    const int steps = 40;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (steps);
        const float wLow  = std::exp (-std::pow ((t - 0.12f) / 0.22f, 2.0f));
        const float wMid  = std::exp (-std::pow ((t - 0.50f) / 0.22f, 2.0f));
        const float wHigh = std::exp (-std::pow ((t - 0.88f) / 0.22f, 2.0f));
        const float yOff  = (low * wLow + mid * wMid + high * wHigh) * scaleY;
        const float px = static_cast<float> (area.getX()) + t * static_cast<float> (area.getWidth());
        const float py = cy - yOff;
        if (i == 0) curve.startNewSubPath (px, py);
        else        curve.lineTo (px, py);
    }

    g.setColour (AuraColours::cyan);
    g.strokePath (curve, juce::PathStrokeType (2.0f));
}

void AuraMasteringSamplerAudioProcessorEditor::drawVuMeter (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff101318));
    g.fillRoundedRectangle (area.toFloat(), 4.0f);

    const float gr = audioProcessor.getGainReductionDb(); // -24 .. 0
    const float norm = std::clamp ((gr + 24.0f) / 24.0f, 0.0f, 1.0f);
    const float cx = static_cast<float> (area.getCentreX());
    const float cy = static_cast<float> (area.getBottom()) - 4.0f;
    const float r  = static_cast<float> (area.getHeight()) * 0.82f;

    juce::Path arc;
    arc.addCentredArc (cx, cy, r, r, 0.0f, -0.95f, 0.95f, true);
    g.setColour (AuraColours::textMuted.withAlpha (0.5f));
    g.strokePath (arc, juce::PathStrokeType (1.5f));

    const float needleAngle = -0.85f + norm * 1.70f;
    g.setColour (AuraColours::amber);
    g.drawLine (cx, cy, cx + std::sin (needleAngle) * r, cy - std::cos (needleAngle) * r, 2.0f);

    g.setColour (AuraColours::textMuted);
    g.setFont (juce::FontOptions (10.5f));
    g.drawText ("GR " + juce::String (gr, 1) + " dB", area.reduced (4), juce::Justification::centredBottom);
}

void AuraMasteringSamplerAudioProcessorEditor::drawVectorscope (juce::Graphics& g, juce::Rectangle<int> area)
{
    const float size = static_cast<float> (juce::jmin (area.getWidth(), area.getHeight()));
    const float cx = static_cast<float> (area.getCentreX());
    const float cy = static_cast<float> (area.getCentreY());
    const float r  = size * 0.46f;

    g.setColour (juce::Colour (0xff101318));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (AuraColours::panelBorder);
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
    g.drawLine (cx - r, cy, cx + r, cy, 0.8f);
    g.drawLine (cx, cy - r, cx, cy + r, 0.8f);

    std::array<juce::Point<float>, 128> pts {};
    audioProcessor.getVectorscopePoints (pts);
    g.setColour (AuraColours::cyan.withAlpha (0.75f));
    for (const auto& pt : pts)
    {
        const float px = cx + (pt.x - pt.y) * 0.5f * r;
        const float py = cy - (pt.x + pt.y) * 0.5f * r;
        g.fillEllipse (px - 1.5f, py - 1.5f, 3.0f, 3.0f);
    }
}

void AuraMasteringSamplerAudioProcessorEditor::drawOutputMeters (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff101318));
    g.fillRoundedRectangle (area.toFloat(), 4.0f);

    const float pL = std::clamp (audioProcessor.getOutputPeakL(), 0.0f, 1.0f);
    const float pR = std::clamp (audioProcessor.getOutputPeakR(), 0.0f, 1.0f);

    auto inner = area.reduced (6);
    const int barW = (inner.getWidth() - 4) / 2;

    auto drawBar = [&] (juce::Rectangle<int> r, float lvl)
    {
        const int fillH = static_cast<int> (lvl * static_cast<float> (r.getHeight()));
        auto filled = r.removeFromBottom (fillH);
        g.setColour (lvl > 0.85f ? juce::Colour (0xffe74c3c) : AuraColours::cyan);
        g.fillRect (filled);
    };

    drawBar (inner.removeFromLeft (barW), pL);
    inner.removeFromLeft (4);
    drawBar (inner.removeFromLeft (barW), pR);
}

void AuraMasteringSamplerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (AuraColours::bgDark);

    // Header bar
    g.setColour (juce::Colour (0xff12151a));
    g.fillRect (0, 0, getWidth(), 48);
    g.setColour (AuraColours::textPrimary);
    g.setFont (juce::FontOptions (19.0f).withStyle ("Bold"));
    g.drawText ("Aura  Mastering & Stem Sampler", 16, 10, 340, 28, juce::Justification::left);

    // Highlight active tab
    auto styleTab = [this] (juce::TextButton& btn, ActiveTab t)
    {
        const bool active = (activeTab == t);
        btn.setColour (juce::TextButton::buttonColourId, active ? AuraColours::cyan : juce::Colour (0xff232934));
        btn.setColour (juce::TextButton::textColourOffId, active ? juce::Colours::black : AuraColours::textPrimary);
    };
    styleTab (tabSamplerBtn, ActiveTab::Sampler);
    styleTab (tabOriginalBtn, ActiveTab::OriginalTrack);
    styleTab (tabComparisonBtn, ActiveTab::Comparison);

    // Draw Top Waveform / Comparison Display
    drawTopDisplay (g, topDisplayArea);

    // Mastering section header
    g.setColour (AuraColours::textPrimary);
    g.setFont (juce::FontOptions (15.5f).withStyle ("Bold"));
    g.drawText ("Mastering Chain", 16, 304, 200, 22, juce::Justification::left);

    // Draw 6 module panel frames + Output frame
    const int yTop = 330;
    const int hMod = 334;
    const std::array<juce::String, 6> titles { "1) EQ", "2) Compression", "3) Delay", "4) Reverb", "5) Stereo", "6) Auto-Tune" };
    const int modW = 172;
    const int gap = 8;

    for (int i = 0; i < 6; ++i)
    {
        juce::Rectangle<int> box (16 + i * (modW + gap), yTop, modW, hMod);
        g.setColour (AuraColours::panelBg);
        g.fillRoundedRectangle (box.toFloat(), 7.0f);
        g.setColour (AuraColours::panelBorder);
        g.drawRoundedRectangle (box.toFloat(), 7.0f, 1.0f);

        g.setColour (AuraColours::textPrimary);
        g.setFont (juce::FontOptions (13.5f).withStyle ("Bold"));
        g.drawText (titles[static_cast<size_t> (i)], box.getX() + 10, box.getY() + 8, modW - 20, 20, juce::Justification::left);
    }

    // Output panel
    juce::Rectangle<int> outBox (16 + 6 * (modW + gap), yTop, getWidth() - (16 + 6 * (modW + gap)) - 16, hMod);
    g.setColour (AuraColours::panelBg);
    g.fillRoundedRectangle (outBox.toFloat(), 7.0f);
    g.setColour (AuraColours::panelBorder);
    g.drawRoundedRectangle (outBox.toFloat(), 7.0f, 1.0f);

    // Sub-visualizers
    drawEqCurve (g, eqCurveArea);
    drawVuMeter (g, vuMeterArea);
    drawVectorscope (g, vectorscopeArea);
    drawOutputMeters (g, outputMeterArea);
}

void AuraMasteringSamplerAudioProcessorEditor::resized()
{
    // Header controls
    masterPresetBox.setBounds (370, 11, 240, 26);
    loadSampleButton.setBounds (630, 11, 110, 26);
    playSampleButton.setBounds (748, 11, 100, 26);
    matchButton.setBounds      (856, 11, 110, 26);
    bypassButton.setBounds     (getWidth() - 106, 11, 90, 26);

    partBox.setBounds (576, 58, 230, 30);
    for (int i = 0; i < 6; ++i)
        fxButtons[static_cast<size_t> (i)].setBounds (16 + i * 180 + 122, 338, 42, 20);

    // Tabs row
    tabSamplerBtn.setBounds    (16,  58, 180, 30);
    tabOriginalBtn.setBounds   (202, 58, 180, 30);
    tabComparisonBtn.setBounds (388, 58, 180, 30);

    // Top Display + Stem Isolation Right Panel
    topDisplayArea = juce::Rectangle<int> (16, 98, 790, 194);

    const int isoX = 820;
    const int isoW = 250;
    isolationModeBox.setBounds (isoX, 98, isoW, 28);
    vocalIsoLabel.setBounds    (isoX, 138, isoW, 20);
    vocalIsoSlider.setBounds   (isoX, 160, isoW, 28);
    instIsoLabel.setBounds     (isoX, 204, isoW, 20);
    instIsoSlider.setBounds    (isoX, 226, isoW, 28);

    outputMeterArea = juce::Rectangle<int> (1084, 98, 80, 194);

    // Bottom 6 Mastering Panels
    const int yTop = 330;
    const int modW = 172;
    const int gap = 8;

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h)
    {
        s.setBounds (x, y, w, h - 16);
        l.setBounds (x, y + h - 16, w, 16);
    };

    // Panel 0: EQ
    int px = 16;
    eqCurveArea = juce::Rectangle<int> (px + 10, yTop + 34, modW - 20, 74);
    placeKnob (eqLowSlider,  eqLowLabel,  px + 10, yTop + 118, 72, 74);
    placeKnob (eqMidSlider,  eqMidLabel,  px + 90, yTop + 118, 72, 74);
    placeKnob (eqHighSlider, eqHighLabel, px + 10, yTop + 200, 72, 74);
    placeKnob (eqGainSlider, eqGainLabel, px + 90, yTop + 200, 72, 74);
    eqPresetBox.setBounds (px + 10, yTop + 294, modW - 20, 26);

    // Panel 1: Compression
    px += modW + gap;
    vuMeterArea = juce::Rectangle<int> (px + 10, yTop + 34, modW - 20, 74);
    placeKnob (compThreshSlider,  compThreshLabel,  px + 10, yTop + 118, 72, 74);
    placeKnob (compRatioSlider,   compRatioLabel,   px + 90, yTop + 118, 72, 74);
    placeKnob (compAttackSlider,  compAttackLabel,  px + 10, yTop + 200, 72, 74);
    placeKnob (compReleaseSlider, compReleaseLabel, px + 90, yTop + 200, 72, 74);
    compPresetBox.setBounds (px + 10, yTop + 294, modW - 20, 26);

    // Panel 2: Delay
    px += modW + gap;
    placeKnob (delayTimeSlider, delayTimeLabel, px + 46, yTop + 38,  80, 72);
    placeKnob (delayFbSlider,   delayFbLabel,   px + 46, yTop + 116, 80, 72);
    placeKnob (delayMixSlider,  delayMixLabel,  px + 14, yTop + 196, 72, 72);
    delayPingPongBtn.setBounds (px + 86, yTop + 220, 80, 26);
    delayPresetBox.setBounds   (px + 10, yTop + 294, modW - 20, 26);

    // Panel 3: Reverb
    px += modW + gap;
    placeKnob (revSizeSlider,  revSizeLabel,  px + 10, yTop + 62,  72, 82);
    placeKnob (revDecaySlider, revDecayLabel, px + 90, yTop + 62,  72, 82);
    placeKnob (revDampSlider,  revDampLabel,  px + 10, yTop + 174, 72, 82);
    placeKnob (revMixSlider,   revMixLabel,   px + 90, yTop + 174, 72, 82);
    revPresetBox.setBounds (px + 10, yTop + 294, modW - 20, 26);

    // Panel 4: Stereo Imaging
    px += modW + gap;
    vectorscopeArea = juce::Rectangle<int> (px + 16, yTop + 42, modW - 32, 140);
    stereoWidthLabel.setBounds  (px + 10, yTop + 200, modW - 20, 18);
    stereoWidthSlider.setBounds (px + 10, yTop + 222, modW - 20, 30);
    stereoPresetBox.setBounds   (px + 10, yTop + 294, modW - 20, 26);

    // Panel 5: Auto-Tune
    px += modW + gap;
    atKeyBox.setBounds   (px + 10, yTop + 38, modW - 20, 24);
    atScaleBox.setBounds (px + 10, yTop + 68, modW - 20, 24);
    placeKnob (atRetuneSlider,   atRetuneLabel,   px + 46, yTop + 104, 80, 80);
    placeKnob (atHumanizeSlider, atHumanizeLabel, px + 46, yTop + 194, 80, 80);
    atPresetBox.setBounds (px + 10, yTop + 294, modW - 20, 26);

    // Output column
    px += modW + gap;
    const int outW = getWidth() - px - 16;
    outputGainLabel.setBounds  (px + 4, yTop + 10, outW - 8, 22);
    outputGainSlider.setBounds (px + 8, yTop + 38, outW - 16, 282);
}
