#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout LuxxetuneAudioProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto fromText = [] (const String& s) { return s.getFloatValue(); };
    auto intText  = [] (float v, int) { return String ((int) std::round (v)); };
    auto pctText  = [] (float v, int) { return String ((int) std::round (v)) + " %"; };
    auto dbText   = [] (float v, int) { return String (v, 1) + " dB"; };

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale",
        StringArray { "Chromatic", "Major", "Minor", "Custom" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode",
        StringArray { "Natural", "Robotic" }, 0));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "speed", 1 }, "Retune Speed",
        NormalisableRange<float> (0.f, 100.f, 0.1f), 60.f,
        AudioParameterFloatAttributes().withStringFromValueFunction (intText).withValueFromStringFunction (fromText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "humanize", 1 }, "Humanize",
        NormalisableRange<float> (0.f, 100.f, 0.1f), 30.f,
        AudioParameterFloatAttributes().withStringFromValueFunction (intText).withValueFromStringFunction (fromText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "strength", 1 }, "Correction Strength",
        NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f,
        AudioParameterFloatAttributes().withStringFromValueFunction (pctText).withValueFromStringFunction (fromText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "formant", 1 }, "Formant",
        NormalisableRange<float> (-6.f, 6.f, 0.1f), 0.f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v >= 0 ? "+" : "") + String (v, 1) + " st"; })
                                       .withValueFromStringFunction (fromText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Dry/Wet",
        NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f,
        AudioParameterFloatAttributes().withStringFromValueFunction (pctText).withValueFromStringFunction (fromText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "inGain", 1 }, "Input Gain",
        NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f,
        AudioParameterFloatAttributes().withStringFromValueFunction (dbText).withValueFromStringFunction (fromText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "outGain", 1 }, "Output Gain",
        NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f,
        AudioParameterFloatAttributes().withStringFromValueFunction (dbText).withValueFromStringFunction (fromText)));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "midi", 1 }, "MIDI Target", false));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "refA", 1 }, "Reference A4",
        NormalisableRange<float> (415.f, 466.f, 0.1f), 440.f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " Hz"; })
                                       .withValueFromStringFunction (fromText)));
    for (int i = 0; i < 12; ++i)
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "note" + String (i), 1 },
                                                            String ("Custom ") + luxx::noteName (i), true));
    return { p.begin(), p.end() };
}

LuxxetuneAudioProcessor::LuxxetuneAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LUXXETUNE", createLayout())
{
    pKey = apvts.getRawParameterValue ("key");      pScale = apvts.getRawParameterValue ("scale");
    pMode = apvts.getRawParameterValue ("mode");    pSpeed = apvts.getRawParameterValue ("speed");
    pHuman = apvts.getRawParameterValue ("humanize"); pStrength = apvts.getRawParameterValue ("strength");
    pFormant = apvts.getRawParameterValue ("formant"); pMix = apvts.getRawParameterValue ("mix");
    pIn = apvts.getRawParameterValue ("inGain");    pOut = apvts.getRawParameterValue ("outGain");
    pMidi = apvts.getRawParameterValue ("midi");    pRefA = apvts.getRawParameterValue ("refA");
    for (int i = 0; i < 12; ++i) pNotes[(size_t) i] = apvts.getRawParameterValue ("note" + String (i));
}

bool LuxxetuneAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo()) return false;
    return in == out;
}

void LuxxetuneAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const int latency = (int) (0.022 * sr);
    setLatencySamples (latency);
    detector.prepare (sr);
    engine.prepare (sr, latency);
    hopSeconds = (float) (detector.getHopSamplesHost() / sr);
    held.fill (false); heldCount = 0;
    curTarget = -1.f; mAvg = 60.f; corr = 0.f; unvoicedTime = 0.f;
    t0Target = 0.008 * sr; ratioTarget = 1.0; fsTarget = 1.0;
    inGain.reset (sr, 0.02);  inGain.setCurrentAndTargetValue (Decibels::decibelsToGain (pIn->load()));
    outGain.reset (sr, 0.02); outGain.setCurrentAndTargetValue (Decibels::decibelsToGain (pOut->load()));
    mixSm.reset (sr, 0.02);   mixSm.setCurrentAndTargetValue (pMix->load() * 0.01f);
}

std::array<bool, 12> LuxxetuneAudioProcessor::getCurrentMask() const
{
    std::array<bool, 12> custom {}, mask {};
    for (size_t i = 0; i < 12; ++i) custom[i] = pNotes[i]->load() > 0.5f;
    luxx::buildMask ((int) pKey->load(), (int) pScale->load(), custom, mask);
    return mask;
}

float LuxxetuneAudioProcessor::pickTarget (float m, const Snapshot& s)
{
    if (s.midiMode)
    {
        if (heldCount == 0) return m;
        float best = m, bestD = 1e9f;
        for (int n = 0; n < 128; ++n)
        {
            if (! held[(size_t) n]) continue;
            const float cand = (float) n + 12.f * std::round ((m - (float) n) / 12.f);
            const float d = std::abs (m - cand);
            if (d < bestD) { bestD = d; best = cand; }
        }
        return best;
    }

    const int base = (int) std::lround (m);
    float best = -1.f, bestD = 1e9f;
    for (int k = -6; k <= 6; ++k)
    {
        const int cand = base + k;
        if (! s.mask[(size_t) (((cand % 12) + 12) % 12)]) continue;
        const float d = std::abs (m - (float) cand);
        if (d < bestD) { bestD = d; best = (float) cand; }
    }
    if (best < 0.f) return m;   // no notes enabled -> no correction

    // hysteresis: keep the current target unless the new one is clearly closer
    if (curTarget >= 0.f && curTarget == std::floor (curTarget)
        && s.mask[(size_t) ((((int) curTarget % 12) + 12) % 12)]
        && std::abs (m - curTarget) <= bestD + 0.15f)
        return curTarget;
    return best;
}

void LuxxetuneAudioProcessor::updateCorrection (const luxx::PitchDetector::Result& r, const Snapshot& s)
{
    const float dt = hopSeconds;
    if (r.voiced)
    {
        unvoicedTime = 0.f;
        const float m = 69.f + 12.f * std::log2 (r.f0 / s.refA);
        const float target = pickTarget (m, s);
        if (target != curTarget) { curTarget = target; mAvg = m; }
        mAvg += (m - mAvg) * (1.f - std::exp (-dt / 0.15f));

        const float hum = s.robotic ? 0.f : s.humanize * 0.01f;
        const float str = s.robotic ? 1.f : s.strength * 0.01f;
        const float cT  = str * (target - m + hum * (m - mAvg));

        const float sp  = 1.f - s.speed * 0.01f;
        const float tau = s.robotic ? 0.f : 0.45f * sp * sp;
        const float alpha = tau < 1e-4f ? 1.f : 1.f - std::exp (-dt / tau);
        corr += (cT - corr) * alpha;
        corr = jlimit (-12.f, 12.f, corr);

        t0Target = sr / (double) r.f0;
        visDet.store (m); visTgt.store (target); visOut.store (m + corr);
    }
    else
    {
        unvoicedTime += dt;
        if (unvoicedTime > 0.06f) corr *= std::exp (-dt / 0.05f);
        t0Target = 0.008 * sr;
        visDet.store (-1.f); visTgt.store (-1.f); visOut.store (-1.f);
        curTarget = -1.f;
    }
    ratioTarget = std::pow (2.0, (double) corr / 12.0);
}

void LuxxetuneAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    for (int ch = numIn; ch < numOut; ++ch) buffer.clear (ch, 0, numSamples);

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())       held[(size_t) m.getNoteNumber()] = true;
        else if (m.isNoteOff()) held[(size_t) m.getNoteNumber()] = false;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) held.fill (false);
    }
    heldCount = 0;
    for (bool b : held) heldCount += b ? 1 : 0;

    Snapshot s;
    s.key = (int) pKey->load(); s.scale = (int) pScale->load();
    s.robotic = pMode->load() > 0.5f; s.midiMode = pMidi->load() > 0.5f;
    s.speed = pSpeed->load(); s.humanize = pHuman->load(); s.strength = pStrength->load();
    s.formant = pFormant->load(); s.refA = pRefA->load(); s.mask = getCurrentMask();
    fsTarget = std::pow (2.0, (double) s.formant / 12.0);

    inGain.setTargetValue (Decibels::decibelsToGain (pIn->load()));
    outGain.setTargetValue (Decibels::decibelsToGain (pOut->load()));
    mixSm.setTargetValue (pMix->load() * 0.01f);

    const int chans = jmin (2, jmin (numIn, numOut));
    if (chans < 1) return;
    float* d0 = buffer.getWritePointer (0);
    float* d1 = chans > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float gi = inGain.getNextValue(), go = outGain.getNextValue(), mx = mixSm.getNextValue();
        const float x[2] = { d0[i] * gi, d1 != nullptr ? d1[i] * gi : d0[i] * gi };

        detector.push (0.5f * (x[0] + x[1]));
        luxx::PitchDetector::Result r;
        if (detector.consumeResult (r)) updateCorrection (r, s);

        engine.setTargets (t0Target, ratioTarget, fsTarget);
        float wet[2], dry[2];
        engine.tick (x, wet, dry);

        d0[i] = (dry[0] * (1.f - mx) + wet[0] * mx) * go;
        if (d1 != nullptr) d1[i] = (dry[1] * (1.f - mx) + wet[1] * mx) * go;
    }
}

void LuxxetuneAudioProcessor::applyPreset (int index)
{
    const auto& t = luxx::presetTable();
    if (index < 0 || index >= (int) t.size()) return;
    const auto& p = t[(size_t) index];
    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("scale", (float) p.scale); set ("mode", (float) p.mode);
    set ("speed", p.speed); set ("humanize", p.humanize); set ("strength", p.strength);
    set ("formant", p.formant); set ("mix", p.mix);
    apvts.state.setProperty ("preset", index, nullptr);
}

int LuxxetuneAudioProcessor::getPresetIndex() const { return (int) apvts.state.getProperty ("preset", 0); }

void LuxxetuneAudioProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void LuxxetuneAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessorEditor* LuxxetuneAudioProcessor::createEditor() { return new LuxxetuneAudioProcessorEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LuxxetuneAudioProcessor(); }
