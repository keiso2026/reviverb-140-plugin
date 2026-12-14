#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::NormalisableRange<float> makeLogRange (float minValue, float maxValue, float interval)
{
    return juce::NormalisableRange<float> (
        minValue, maxValue,
        [] (float start, float end, float norm)
        {
            return start * std::pow (end / start, norm);
        },
        [] (float start, float end, float value)
        {
            return std::log (value / start) / std::log (end / start);
        },
        [minValue, maxValue] (float, float, float value)
        {
            return juce::jlimit (minValue, maxValue, value);
        });
}
} // namespace

SimplePlateAudioProcessor::SimplePlateAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    bypassParameter    = apvts.getRawParameterValue (bypassParameterID);
    preDelayParameter  = apvts.getRawParameterValue (preDelayParameterID);
    decayParameter     = apvts.getRawParameterValue (decayParameterID);
    dampingParameter   = apvts.getRawParameterValue (dampingParameterID);
    lowCutParameter    = apvts.getRawParameterValue (lowCutParameterID);
    highCutParameter   = apvts.getRawParameterValue (highCutParameterID);
    bassDecayParameter = apvts.getRawParameterValue (bassDecayParameterID);
    widthParameter     = apvts.getRawParameterValue (widthParameterID);
    mixParameter       = apvts.getRawParameterValue (mixParameterID);
    outputParameter    = apvts.getRawParameterValue (outputParameterID);
    presetParameter    = apvts.getRawParameterValue (presetParameterID);
}
SimplePlateAudioProcessor::~SimplePlateAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout SimplePlateAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { bypassParameterID, 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { preDelayParameterID, 1 }, "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " ms"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParameterID, 1 }, "Decay",
        makeLogRange (0.3f, 6.0f, 0.01f), 2.0f,
        juce::AudioParameterFloatAttributes().withLabel ("s")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " s"; })));
    auto hzAttributes = juce::AudioParameterFloatAttributes().withLabel ("Hz")
        .withStringFromValueFunction ([] (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                : juce::String ((int) std::lround (v)) + " Hz";
        });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { dampingParameterID, 1 }, "Damping",
        makeLogRange (2000.0f, 16000.0f, 10.0f), 8000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { lowCutParameterID, 1 }, "Low Cut",
        makeLogRange (20.0f, 500.0f, 1.0f), 80.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { highCutParameterID, 1 }, "High Cut",
        makeLogRange (4000.0f, 20000.0f, 10.0f), 18000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { bassDecayParameterID, 1 }, "Bass Decay",
        juce::NormalisableRange<float> (0.5f, 1.5f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("x")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " x"; })));
    auto percentAttributes = juce::AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " %"; });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { widthParameterID, 1 }, "Width",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixParameterID, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    auto outRange = juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f);
    outRange.setSkewForCentre (0.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { outputParameterID, 1 }, "Output", outRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { presetParameterID, 1 }, "Preset",
        juce::StringArray { "Init", "Vocal Plate", "Snare Plate", "Long Plate", "Dark Vintage",
                            "Short Plate", "Bright Air", "Warm Vocal", "Huge Plate", "Lo-Fi Plate" }, 0));
    return layout;
}

void SimplePlateAudioProcessor::setParameterValue (const char* parameterID, float plainValue)
{
    if (auto* param = apvts.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

//==============================================================================
// Parameter snapshots (user presets + A/B)

namespace
{
// Every parameter except the factory preset selector: snapshots must
// never re-trigger the lastPreset machinery when applied.
constexpr const char* snapshotParameterIDs[] = {
    SimplePlateAudioProcessor::bypassParameterID,
    SimplePlateAudioProcessor::preDelayParameterID,
    SimplePlateAudioProcessor::decayParameterID,
    SimplePlateAudioProcessor::dampingParameterID,
    SimplePlateAudioProcessor::lowCutParameterID,
    SimplePlateAudioProcessor::highCutParameterID,
    SimplePlateAudioProcessor::bassDecayParameterID,
    SimplePlateAudioProcessor::widthParameterID,
    SimplePlateAudioProcessor::mixParameterID,
    SimplePlateAudioProcessor::outputParameterID,
};
} // namespace

simpleplate::ParameterSnapshot SimplePlateAudioProcessor::captureParameterSnapshot()
{
    simpleplate::ParameterSnapshot snapshot;
    snapshot.initialised = true;
    for (auto* id : snapshotParameterIDs)
        if (auto* raw = apvts.getRawParameterValue (id))
            snapshot.values[id] = raw->load();
    return snapshot;
}

void SimplePlateAudioProcessor::applyParameterSnapshot (const simpleplate::ParameterSnapshot& snapshot)
{
    if (! snapshot.initialised)
        return;
    for (auto* id : snapshotParameterIDs)
    {
        const auto it = snapshot.values.find (id);
        if (it != snapshot.values.end())
            setParameterValue (id, it->second);
    }
}

//==============================================================================
// A/B comparison

void SimplePlateAudioProcessor::setActiveABSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == activeABSlot)
        return;

    // Auto-keep: the edits made while this slot was active are
    // captured into the outgoing slot before switching.
    auto current = captureParameterSnapshot();
    (activeABSlot == 0 ? abSlotA : abSlotB) = current;
    activeABSlot = slot;

    auto& incoming = (slot == 0 ? abSlotA : abSlotB);
    if (! incoming.initialised)
        incoming = current; // first visit: B starts as a copy of A
    else
        applyParameterSnapshot (incoming);
}

void SimplePlateAudioProcessor::copyABSlotAToB()
{
    // Copying is a slot-only operation: it never applies a snapshot,
    // switches the active slot, or changes the live parameters. If A
    // is active, its stored snapshot is first refreshed from the live
    // settings (the same capture used when switching away from A).
    // The same refresh also seeds A when neither slot has been used
    // yet, so B always ends up holding what A currently shows.
    // (Same behaviour as ReviVerb 480's copyABSlotAToB.)
    if (activeABSlot == 0 || ! abSlotA.initialised)
        abSlotA = captureParameterSnapshot();

    abSlotB = abSlotA;
}

//==============================================================================
// User presets (file IO on the message thread; see ParameterSnapshot.h)

bool SimplePlateAudioProcessor::saveUserPreset (const juce::String& name)
{
    return simpleplate::saveUserPreset (name, captureParameterSnapshot());
}

bool SimplePlateAudioProcessor::loadUserPreset (const juce::String& name)
{
    simpleplate::ParameterSnapshot snapshot;
    if (! simpleplate::loadUserPreset (name, snapshot))
        return false;
    applyParameterSnapshot (snapshot);
    requestWetFade(); // dip the wet signal around the switch (v1.1)
    return true;
}

void SimplePlateAudioProcessor::applyPresetIfChanged()
{
    const int preset = (int) presetParameter->load();
    if (lastPreset < 0)
    {
        lastPreset = preset;
        pendingPresetReapply.exchange (-1);
        return;
    }
    // An explicit re-apply request for the current preset (the
    // editor's menu re-selection) applies it even though the
    // preset parameter value itself did not change. A request
    // for any other index is stale (the parameter moved on) and
    // is dropped; the normal change path below handles that
    // case, so a preset is still applied exactly once per change.
    const bool reapply = pendingPresetReapply.exchange (-1) == preset;
    if (preset == lastPreset && ! reapply) return;
    lastPreset = preset;
    switch (preset)
    {
        case 0: // Init: reset everything to the defaults
            setParameterValue (preDelayParameterID, 20.0f);
            setParameterValue (decayParameterID, 2.0f);
            setParameterValue (dampingParameterID, 8000.0f);
            setParameterValue (lowCutParameterID, 80.0f);
            setParameterValue (highCutParameterID, 18000.0f);
            setParameterValue (bassDecayParameterID, 1.0f);
            setParameterValue (widthParameterID, 100.0f);
            setParameterValue (mixParameterID, 100.0f);
            setParameterValue (outputParameterID, 0.0f);
            break;
        case 1: // Vocal Plate
            setParameterValue (decayParameterID, 2.4f);
            setParameterValue (preDelayParameterID, 35.0f);
            setParameterValue (dampingParameterID, 9000.0f);
            break;
        case 2: // Snare Plate
            setParameterValue (decayParameterID, 1.4f);
            setParameterValue (preDelayParameterID, 5.0f);
            setParameterValue (dampingParameterID, 12000.0f);
            break;
        case 3: // Long Plate
            setParameterValue (decayParameterID, 4.5f);
            setParameterValue (preDelayParameterID, 50.0f);
            setParameterValue (dampingParameterID, 6000.0f);
            break;
        case 4: // Dark Vintage
            setParameterValue (decayParameterID, 2.8f);
            setParameterValue (highCutParameterID, 8000.0f);
            setParameterValue (dampingParameterID, 4000.0f);
            break;
        case 5: // Short Plate (added 2026-12-04, v1.1)
            setParameterValue (decayParameterID, 0.8f);
            setParameterValue (preDelayParameterID, 8.0f);
            setParameterValue (dampingParameterID, 12000.0f);
            setParameterValue (lowCutParameterID, 120.0f);
            break;
        case 6: // Bright Air (added 2026-12-04, v1.1)
            setParameterValue (decayParameterID, 1.8f);
            setParameterValue (preDelayParameterID, 25.0f);
            setParameterValue (dampingParameterID, 14000.0f);
            setParameterValue (highCutParameterID, 20000.0f);
            break;
        case 7: // Warm Vocal (added 2026-12-04, v1.1)
            setParameterValue (decayParameterID, 3.0f);
            setParameterValue (preDelayParameterID, 40.0f);
            setParameterValue (dampingParameterID, 6000.0f);
            setParameterValue (highCutParameterID, 10000.0f);
            setParameterValue (bassDecayParameterID, 1.2f);
            break;
        case 8: // Huge Plate (added 2026-12-04, v1.1)
            setParameterValue (decayParameterID, 6.0f);
            setParameterValue (preDelayParameterID, 60.0f);
            setParameterValue (dampingParameterID, 5000.0f);
            setParameterValue (bassDecayParameterID, 1.3f);
            break;
        case 9: // Lo-Fi Plate (added 2026-12-04, v1.1)
            setParameterValue (decayParameterID, 2.0f);
            setParameterValue (preDelayParameterID, 15.0f);
            setParameterValue (dampingParameterID, 3000.0f);
            setParameterValue (lowCutParameterID, 200.0f);
            setParameterValue (highCutParameterID, 6000.0f);
            setParameterValue (widthParameterID, 70.0f);
            break;
        default:
            break;
    }

    // Preset-change wet fade (v1.1 fix): dip the wet signal over
    // 50 ms and fade it back in over 50 ms (advanced per sample in
    // processBlock) instead of switching the sound instantly. If a
    // fade-in is already running, restart the dip from the current
    // gain so there is no step.
    wetFadeLength = juce::jmax (1, (int) (0.05 * currentSampleRate));
    wetFadePos = (int) ((1.0f - wetFadeGain) * (float) wetFadeLength);
    wetFadePhase = 1;
}

void SimplePlateAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    plate.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 1 };
    const int maxPreDelaySamples = (int) std::ceil (0.25 * sampleRate); // 250 ms headroom (> 200 ms max)
    preDelayLine.setMaximumDelayInSamples (maxPreDelaySamples);
    preDelayLine.prepare (spec);
    preDelayLine.reset();
    preDelayLine.setDelay ((float) (preDelayParameter->load() / 1000.0 * sampleRate));

    for (auto* f : { &lowCutFilterL, &lowCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::highpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (lowCutParameter->load());
        f->reset();
    }
    for (auto* f : { &highCutFilterL, &highCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (highCutParameter->load());
        f->reset();
    }

    // v1.1 fix: DSP parameter smoothing lengthened to 120 ms (fast
    // knob moves used to produce a brief smeared artefact at
    // 30-50 ms). Mix / Output / Width keep 20 ms, bypass 40 ms.
    smoothedDecay.reset (sampleRate, 0.12);
    smoothedDamping.reset (sampleRate, 0.12);
    smoothedBassDecay.reset (sampleRate, 0.12);
    smoothedLowCut.reset (sampleRate, 0.12);
    smoothedHighCut.reset (sampleRate, 0.12);
    smoothedWidth.reset (sampleRate, 0.02);
    smoothedMix.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedBypassGain.reset (sampleRate, 0.04);
    // Pre-Delay: no time smoothing any more; the dual-tap crossfade
    // state starts parked on the current value.
    preDelayActiveMs = preDelayFadeFromMs = preDelayFadeToMs = preDelayParameter->load();
    preDelayFading = false;
    preDelayFadePos = 0;
    preDelayLine.setDelay ((float) (preDelayActiveMs / 1000.0 * sampleRate));
    // Preset wet fade starts idle.
    wetFadePhase = 0;
    wetFadeGain = 1.0f;
    wetFadeRequested.store (false);
    smoothedDecay.setCurrentAndTargetValue (decayParameter->load());
    smoothedDamping.setCurrentAndTargetValue (dampingParameter->load());
    smoothedBassDecay.setCurrentAndTargetValue (bassDecayParameter->load());
    smoothedLowCut.setCurrentAndTargetValue (lowCutParameter->load());
    smoothedHighCut.setCurrentAndTargetValue (highCutParameter->load());
    smoothedWidth.setCurrentAndTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setCurrentAndTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setCurrentAndTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);
    plate.updateParameters (decayParameter->load(), dampingParameter->load(), bassDecayParameter->load());
    lastPreset = -1;
    setLatencySamples (0);
}

void SimplePlateAudioProcessor::releaseResources() {}

bool SimplePlateAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

double SimplePlateAudioProcessor::getTailLengthSeconds() const
{
    return (double) decayParameter->load()
         + (double) preDelayParameter->load() / 1000.0
         + 0.05;
}

void SimplePlateAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    applyPresetIfChanged();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numIn < 1 || numOut < 2) return;

    // A user preset was loaded from the editor: start the same wet
    // dip the factory preset path uses (see applyPresetIfChanged).
    if (wetFadeRequested.exchange (false) && wetFadePhase == 0)
    {
        wetFadeLength = juce::jmax (1, (int) (0.05 * currentSampleRate));
        wetFadePos = 0;
        wetFadePhase = 1;
    }

    // Block-rate smoothed values for the tank and the filters.
    smoothedDecay.setTargetValue (decayParameter->load());
    smoothedDamping.setTargetValue (dampingParameter->load());
    smoothedBassDecay.setTargetValue (bassDecayParameter->load());
    smoothedLowCut.setTargetValue (lowCutParameter->load());
    smoothedHighCut.setTargetValue (highCutParameter->load());
    smoothedDecay.skip (numSamples);
    smoothedDamping.skip (numSamples);
    smoothedBassDecay.skip (numSamples);
    smoothedLowCut.skip (numSamples);
    smoothedHighCut.skip (numSamples);
    plate.updateParameters (smoothedDecay.getCurrentValue(),
                            smoothedDamping.getCurrentValue(),
                            smoothedBassDecay.getCurrentValue());
    const float lowCutHz  = smoothedLowCut.getCurrentValue();
    const float highCutHz = smoothedHighCut.getCurrentValue();
    lowCutFilterL.setCutoffFrequency (lowCutHz);
    lowCutFilterR.setCutoffFrequency (lowCutHz);
    highCutFilterL.setCutoffFrequency (highCutHz);
    highCutFilterR.setCutoffFrequency (highCutHz);

    // Pre-Delay target (v1.1 fix): start / retarget the dual-tap
    // crossfade when the target moves by more than ~1.5 ms. The tap
    // positions themselves never glide.
    {
        const float targetMs = preDelayParameter->load();
        if (! preDelayFading && std::abs (targetMs - preDelayActiveMs) > 1.5f)
        {
            preDelayFadeFromMs = preDelayActiveMs;
            preDelayFadeToMs = targetMs;
            preDelayFadePos = 0;
            preDelayFadeLength = juce::jmax (1, (int) (0.09 * currentSampleRate));
            preDelayFading = true;
        }
        else if (preDelayFading && std::abs (targetMs - preDelayFadeToMs) > 0.01f)
        {
            const float alpha = (float) preDelayFadePos / (float) preDelayFadeLength;
            preDelayFadeFromMs = preDelayFadeFromMs + (preDelayFadeToMs - preDelayFadeFromMs) * alpha;
            preDelayFadeToMs = targetMs;
            preDelayFadePos = 0;
        }
    }

    smoothedWidth.setTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL; // mono in: same signal to both sides
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    const float preDelayFromSamples = (float) (preDelayFadeFromMs / 1000.0 * currentSampleRate);
    const float preDelayToSamples = (float) (preDelayFadeToMs / 1000.0 * currentSampleRate);
    const float preDelayActiveSamples = (float) (preDelayActiveMs / 1000.0 * currentSampleRate);

    for (int n = 0; n < numSamples; ++n)
    {
        const float width = smoothedWidth.getNextValue();
        const float mix = smoothedMix.getNextValue();
        const float outGain = smoothedOutputGain.getNextValue();
        const float wetAmt = smoothedBypassGain.getNextValue();

        const float dryL = inL[n], dryR = inR[n];

        // The tank always runs, even while bypassed, so its state stays
        // live and un-bypassing never produces a click or a cold start.
        const float filteredL = lowCutFilterL.processSample (0, dryL);
        const float filteredR = lowCutFilterR.processSample (0, dryR);
        const float tankIn = (filteredL + filteredR) * 0.5f;
        preDelayLine.pushSample (0, tankIn);
        float delayed = 0.0f;
        if (preDelayFading)
        {
            const float alpha = (float) preDelayFadePos / (float) preDelayFadeLength;
            const float oldTap = preDelayLine.popSample (0, preDelayFromSamples, false);
            const float newTap = preDelayLine.popSample (0, preDelayToSamples, true);
            delayed = oldTap * (1.0f - alpha) + newTap * alpha;
            if (++preDelayFadePos >= preDelayFadeLength)
            {
                preDelayFading = false;
                preDelayActiveMs = preDelayFadeToMs;
            }
        }
        else
        {
            delayed = preDelayLine.popSample (0, preDelayActiveSamples, true);
        }

        float wetL = 0.0f, wetR = 0.0f;
        plate.process (delayed, wetL, wetR);
        wetL = highCutFilterL.processSample (0, wetL);
        wetR = highCutFilterR.processSample (0, wetR);

        // Preset-change wet fade: advance the dip / return.
        if (wetFadePhase == 1)
        {
            wetFadeGain = 1.0f - (float) (++wetFadePos) / (float) wetFadeLength;
            if (wetFadePos >= wetFadeLength)
            {
                wetFadeGain = 0.0f;
                wetFadePhase = 2;
                wetFadePos = 0;
            }
        }
        else if (wetFadePhase == 2)
        {
            wetFadeGain = (float) (++wetFadePos) / (float) wetFadeLength;
            if (wetFadePos >= wetFadeLength)
            {
                wetFadeGain = 1.0f;
                wetFadePhase = 0;
            }
        }
        wetL *= wetFadeGain;
        wetR *= wetFadeGain;

        // Stereo width on the wet signal (mid/side).
        const float mid  = (wetL + wetR) * 0.5f;
        const float side = (wetL - wetR) * 0.5f * width;
        wetL = mid + side;
        wetR = mid - side;

        const float processedL = (dryL * (1.0f - mix) + wetL * mix) * outGain;
        const float processedR = (dryR * (1.0f - mix) + wetR * mix) * outGain;

        outL[n] = dryL * (1.0f - wetAmt) + processedL * wetAmt;
        outR[n] = dryR * (1.0f - wetAmt) + processedR * wetAmt;
    }
}

juce::AudioProcessorEditor* SimplePlateAudioProcessor::createEditor()
{ return new SimplePlateAudioProcessorEditor (*this); }

void SimplePlateAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        // A/B slots ride along as a child tree of the APVTS state so
        // they survive DAW save / reopen. v1.0.0 states simply never
        // wrote this child (see setStateInformation).
        juce::ValueTree abState ("ABState");
        abState.setProperty ("activeSlot", activeABSlot, nullptr);
        abState.setProperty ("slotA", simpleplate::snapshotToJSONString (abSlotA), nullptr);
        abState.setProperty ("slotB", simpleplate::snapshotToJSONString (abSlotB), nullptr);
        state.addChild (abState, -1, nullptr);

        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}
void SimplePlateAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        // Read the A/B child (if any) before handing the tree to the
        // APVTS. Missing child = v1.0.0 state: slots stay empty.
        auto abChild = tree.getChildWithName ("ABState");
        abSlotA = {};
        abSlotB = {};
        activeABSlot = 0;
        if (abChild.isValid())
        {
            abSlotA = simpleplate::snapshotFromJSONString (abChild.getProperty ("slotA", "").toString());
            abSlotB = simpleplate::snapshotFromJSONString (abChild.getProperty ("slotB", "").toString());
            activeABSlot = juce::jlimit (0, 1, (int) abChild.getProperty ("activeSlot", 0));
        }
        apvts.replaceState (tree);
        lastPreset = -1;
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SimplePlateAudioProcessor(); }
