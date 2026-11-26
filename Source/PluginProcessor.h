#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "PitchDetector.h"
#include "PsolaEngine.h"
#include "Scales.h"
#include "Presets.h"

class LuxxetuneAudioProcessor : public juce::AudioProcessor
{
public:
    LuxxetuneAudioProcessor();
    ~LuxxetuneAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- shared with the editor ----
    juce::AudioProcessorValueTreeState apvts;
    void applyPreset (int index);
    int getPresetIndex() const;
    std::array<bool, 12> getCurrentMask() const;

    std::atomic<float> visDet { -1.f }, visTgt { -1.f }, visOut { -1.f };   // MIDI note numbers (float), -1 = unvoiced

private:
    struct Snapshot
    {
        int key = 0, scale = 0;
        bool robotic = false, midiMode = false;
        float speed = 60, humanize = 20, strength = 100, formant = 0, refA = 440;
        std::array<bool, 12> mask {};
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateCorrection (const luxx::PitchDetector::Result&, const Snapshot&);
    float pickTarget (float m, const Snapshot&);

    luxx::PitchDetector detector;
    luxx::PsolaEngine engine;

    double sr = 44100.0;
    float hopSeconds = 0.004f;
    std::array<bool, 128> held {};
    int heldCount = 0;

    float curTarget = -1.f, mAvg = 60.f, corr = 0.f, unvoicedTime = 0.f;
    double t0Target = 400.0, ratioTarget = 1.0, fsTarget = 1.0;

    juce::SmoothedValue<float> inGain, outGain, mixSm;

    std::atomic<float> *pKey, *pScale, *pMode, *pSpeed, *pHuman, *pStrength, *pFormant, *pMix, *pIn, *pOut, *pMidi, *pRefA;
    std::array<std::atomic<float>*, 12> pNotes {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LuxxetuneAudioProcessor)
};
