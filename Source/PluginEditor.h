#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "LuxxLookAndFeel.h"

// Live pitch graph + note read-outs
class PitchView : public juce::Component, private juce::Timer
{
public:
    explicit PitchView (LuxxetuneAudioProcessor& p);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    static juce::String noteString (float midi);

    LuxxetuneAudioProcessor& proc;
    static constexpr int N = 420;
    std::vector<float> detHist, outHist;
    float heldDet = -1.f, heldTgt = -1.f, centre = 60.f;
    int unvoicedTicks = 100;
    float pulse = 0.f;
};

class LuxxetuneAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LuxxetuneAudioProcessorEditor (LuxxetuneAudioProcessor&);
    ~LuxxetuneAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, bool bipolar = false);
    void showSettings();

    LuxxetuneAudioProcessor& proc;
    luxx::LuxxLookAndFeel laf;
    PitchView view;

    juce::ComboBox presetBox, keyBox, scaleBox, modeBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, settingsBtn { "SETTINGS" }, midiBtn { "MIDI TARGET" };
    juce::Slider speed, humanize, strength, formant, mix, inGain, outGain;
    std::array<juce::TextButton, 12> noteBtn;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> labels;
    bool notesVisible = false;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> sliderAtt;
    std::vector<std::unique_ptr<CA>> comboAtt;
    std::vector<std::unique_ptr<BA>> buttonAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LuxxetuneAudioProcessorEditor)
};
