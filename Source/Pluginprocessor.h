#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

struct FxProfile
{
    float rms = -60, low = 0, mid = 0, high = 0, crest = 0, width = 0, reverb = 0, echo = 0, echoMs = 0, cents = 50;
    int voiced = 0, key = 0, scale = 1;
};

class AuraMasteringSamplerAudioProcessor : public juce::AudioProcessor
{
public:
    AuraMasteringSamplerAudioProcessor();
    ~AuraMasteringSamplerAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Sample loading & analysis
    bool loadSampleFile (const juce::File& file);
    bool hasSampleLoaded() const { return sampleLoaded.load(); }
    juce::String getLoadedSampleName() const;
    void setSamplePlaying (bool shouldPlay) { samplePlaying.store (shouldPlay); }
    bool isSamplePlaying() const { return samplePlaying.load(); }
    void resetSamplePlayback() { sampleReadPos.store (0); }

    // Apply matched EQ, compression, and width from Sample -> Original Track
    void matchSampleToOriginal (int part); // 0 = full mix, 1 = vocals, 2 = instruments
    juce::String getReport() const { return report; }

    // Preset loaders
    void applyMasterPreset (int presetIndex);
    void applyEqPreset (int presetIndex);
    void applyCompPreset (int presetIndex);
    void applyDelayPreset (int presetIndex);
    void applyReverbPreset (int presetIndex);
    void applyStereoPreset (int presetIndex);
    void applyAutoTunePreset (int presetIndex);

    // Visualizers data access
    static constexpr int numSpectrumBins = 64;
    void getOriginalSpectrum (std::array<float, numSpectrumBins>& dest) const;
    void getSampleSpectrum (std::array<float, numSpectrumBins>& dest) const;
    void getOriginalWaveform (std::array<float, 128>& dest) const;
    void getSampleWaveformPreview (std::array<float, 128>& dest) const;
    void getVectorscopePoints (std::array<juce::Point<float>, 128>& dest) const;

    float getOutputPeakL() const { return outputPeakL.load(); }
    float getOutputPeakR() const { return outputPeakR.load(); }
    float getGainReductionDb() const { return gainReductionDb.load(); }
    float getOriginalRmsDb() const { return originalRmsDb.load(); }
    float getSampleRmsDb() const { return sampleRmsDb.load(); }
    float getOriginalWidthEst() const { return originalWidthEst.load(); }
    float getSampleWidthEst() const { return sampleWidthEst.load(); }
    float getDetectedPitchHz() const { return detectedPitchHz.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void updateDspParameters();
    void analyzeSampleBuffer();
    void pushFftSample (float monoSample);
    void setParamValue (const juce::String& paramId, float plainValue);

    double currentSampleRate = 44100.0;
    double sampleFileRate = 44100.0;
    bool isOn (const char* id) const { return apvts.getRawParameterValue (id)->load() > 0.5f; }
    static FxProfile measure (const juce::AudioBuffer<float>&, int numSamples, double sampleRate, int part);
    juce::AudioBuffer<float> songRing;
    juce::SpinLock songLock;
    int songPos = 0, songFilled = 0;
    juce::String report { "Load a sample, play your song, choose a part, press Apply FX." };

    // Sample storage
    juce::AudioFormatManager formatManager;
    juce::AudioBuffer<float> sampleBuffer;
    juce::CriticalSection sampleLock;
    juce::String loadedSampleName { "Drop Sample Audio (WAV / MP3 / FLAC)" };
    std::atomic<bool> sampleLoaded { false };
    std::atomic<bool> samplePlaying { false };
    std::atomic<int> sampleReadPos { 0 };

    // DSP: Stem Isolation filters (Mid-Side + Vocal Bandpass / Notch)
    juce::dsp::IIR::Filter<float> vocalHpL, vocalHpR, vocalLpL, vocalLpR;

    // DSP: 1) EQ (3-band per channel)
    juce::dsp::IIR::Filter<float> eqLowL, eqLowR;
    juce::dsp::IIR::Filter<float> eqMidL, eqMidR;
    juce::dsp::IIR::Filter<float> eqHighL, eqHighR;

    // DSP: 2) Compression
    juce::dsp::Compressor<float> compressor;

    // DSP: 3) Delay
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayL { 192000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayR { 192000 };

    // DSP: 4) Reverb
    juce::dsp::Reverb reverb;

    // DSP: 6) Auto-Tune (simple pitch detector + variable-rate ring buffer pitch shifter)
    static constexpr int pitchBufSize = 2048;
    std::array<float, pitchBufSize> pitchRingBuf {};
    int pitchWriteIdx = 0;
    float pitchReadIdx = 0.0f;
    float currentPitchRatio = 1.0f;
    std::atomic<float> detectedPitchHz { 0.0f };
    float estimatePitchHz();
    float quantizeToScaleHz (float freqHz, int rootKey, int scaleType);

    // FFT / Spectrum & Waveform Telemetry
    static constexpr int fftOrder = 10;
    static constexpr int fftSize = 1 << fftOrder;
    juce::dsp::FFT forwardFFT { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize> fftFifo {};
    std::array<float, fftSize * 2> fftData {};
    int fftFifoIndex = 0;

    mutable juce::SpinLock telemetryLock;
    std::array<float, numSpectrumBins> origSpectrum {};
    std::array<float, numSpectrumBins> sampleSpectrum {};
    std::array<float, 128> origWave {};
    std::array<float, 128> sampleWavePreview {};
    std::array<juce::Point<float>, 128> vectorPoints {};
    int origWaveWriteIdx = 0;
    int vectorWriteIdx = 0;

    // Analyzed profile metrics for Comparison & Auto-Match
    float sampleLowEnergy = 0.0f, sampleMidEnergy = 0.0f, sampleHighEnergy = 0.0f;
    float origLowEnergy = 0.0f, origMidEnergy = 0.0f, origHighEnergy = 0.0f;

    std::atomic<float> outputPeakL { 0.0f };
    std::atomic<float> outputPeakR { 0.0f };
    std::atomic<float> gainReductionDb { 0.0f };
    std::atomic<float> originalRmsDb { -60.0f };
    std::atomic<float> sampleRmsDb { -60.0f };
    std::atomic<float> originalWidthEst { 0.5f };
    std::atomic<float> sampleWidthEst { 0.5f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AuraMasteringSamplerAudioProcessor)
};
