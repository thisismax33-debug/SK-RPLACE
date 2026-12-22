#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class AuraLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AuraLookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class AuraMasteringSamplerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                                 public juce::FileDragAndDropTarget,
                                                 private juce::Timer
{
public:
    explicit AuraMasteringSamplerAudioProcessorEditor (AuraMasteringSamplerAudioProcessor&);
    ~AuraMasteringSamplerAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    enum class ActiveTab { Sampler = 0, OriginalTrack = 1, Comparison = 2 };

    void timerCallback() override;
    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name, juce::Colour accent);
    void setupPresetBox (juce::ComboBox& box, const juce::StringArray& items);
    void drawTopDisplay (juce::Graphics& g, juce::Rectangle<int> area);
    void drawEqCurve (juce::Graphics& g, juce::Rectangle<int> area);
    void drawVuMeter (juce::Graphics& g, juce::Rectangle<int> area);
    void drawVectorscope (juce::Graphics& g, juce::Rectangle<int> area);
    void drawOutputMeters (juce::Graphics& g, juce::Rectangle<int> area);

    AuraMasteringSamplerAudioProcessor& audioProcessor;
    AuraLookAndFeel auraLnF;
    ActiveTab activeTab { ActiveTab::Sampler };

    // Header Controls
    juce::ComboBox masterPresetBox;
    juce::TextButton bypassButton { "Before" };
    juce::TextButton loadSampleButton { "Load Sample" };
    juce::TextButton playSampleButton { "Play Sample" };
    juce::TextButton matchButton { "Apply FX" };
    juce::ComboBox partBox;
    std::array<juce::TextButton, 6> fxButtons;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 6> fxAtts;

    // Tab buttons
    juce::TextButton tabSamplerBtn { "Sampler" };
    juce::TextButton tabOriginalBtn { "Original Track" };
    juce::TextButton tabComparisonBtn { "Comparison" };

    // Stem Isolation Controls
    juce::ComboBox isolationModeBox;
    juce::Slider vocalIsoSlider, instIsoSlider;
    juce::Label vocalIsoLabel, instIsoLabel;

    // 1) EQ
    juce::Slider eqLowSlider, eqMidSlider, eqHighSlider, eqGainSlider;
    juce::Label eqLowLabel, eqMidLabel, eqHighLabel, eqGainLabel;
    juce::ComboBox eqPresetBox;

    // 2) Compression
    juce::Slider compThreshSlider, compRatioSlider, compAttackSlider, compReleaseSlider;
    juce::Label compThreshLabel, compRatioLabel, compAttackLabel, compReleaseLabel;
    juce::ComboBox compPresetBox;

    // 3) Delay
    juce::Slider delayTimeSlider, delayFbSlider, delayMixSlider;
    juce::Label delayTimeLabel, delayFbLabel, delayMixLabel;
    juce::ToggleButton delayPingPongBtn { "Ping-Pong" };
    juce::ComboBox delayPresetBox;

    // 4) Reverb
    juce::Slider revSizeSlider, revDecaySlider, revDampSlider, revMixSlider;
    juce::Label revSizeLabel, revDecayLabel, revDampLabel, revMixLabel;
    juce::ComboBox revPresetBox;

    // 5) Stereo Imaging
    juce::Slider stereoWidthSlider;
    juce::Label stereoWidthLabel;
    juce::ComboBox stereoPresetBox;

    // 6) Auto-Tune
    juce::ComboBox atKeyBox, atScaleBox, atPresetBox;
    juce::Slider atRetuneSlider, atHumanizeSlider;
    juce::Label atRetuneLabel, atHumanizeLabel;

    // Output Fader
    juce::Slider outputGainSlider;
    juce::Label outputGainLabel;

    // Attachments
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ButtonAtt> bypassAtt, pingPongAtt;
    std::unique_ptr<ComboAtt>  isoModeAtt, eqPresetAtt, compPresetAtt, delayPresetAtt, revPresetAtt, stereoPresetAtt, atKeyAtt, atScaleAtt, atPresetAtt, masterPresetAtt;
    std::unique_ptr<SliderAtt> vocalIsoAtt, instIsoAtt, outputGainAtt;
    std::unique_ptr<SliderAtt> eqLowAtt, eqMidAtt, eqHighAtt, eqGainAtt;
    std::unique_ptr<SliderAtt> compThreshAtt, compRatioAtt, compAttackAtt, compReleaseAtt;
    std::unique_ptr<SliderAtt> delayTimeAtt, delayFbAtt, delayMixAtt;
    std::unique_ptr<SliderAtt> revSizeAtt, revDecayAtt, revDampAtt, revMixAtt;
    std::unique_ptr<SliderAtt> stereoWidthAtt, atRetuneAtt, atHumanizeAtt;

    std::unique_ptr<juce::FileChooser> fileChooser;

    // Cached visual areas
    juce::Rectangle<int> topDisplayArea, eqCurveArea, vuMeterArea, vectorscopeArea, outputMeterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuraMasteringSamplerAudioProcessorEditor)
};
