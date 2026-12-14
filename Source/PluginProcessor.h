#pragma once
#include <JuceHeader.h>
#include "DattorroPlate.h"
#include "ParameterSnapshot.h"

// ReviVerb 140 - vintage plate reverb (Dattorro-type tank).
// Algorithm reference: J. Dattorro, "Effect Design, Part 1: Reverberator
// and Other Filters", JAES Vol. 45, Issue 9, pp. 660-684, September 1997.
// Original implementation from the published topology (see DattorroPlate.h).
// Parameters (APVTS):
//  bypass    bool, false=ON. ~40 ms crossfade, DSP always runs so the
//            tank state never goes stale.
//  preDelay  0..200 ms, default 20. Dual-tap crossfade (v1.1): the
//            delay time itself is never smoothed (that pitch-bends);
//            old/new taps crossfade over 90 ms when the target moves
//            by more than ~1.5 ms.
//  decay     0.3..6.0 s (true log range), default 2.0. Main control;
//            the vintage hardware damper-pad equivalent.
//  damping   2000..16000 Hz (log), default 8000. Tank feedback lowpass:
//            high frequencies decay faster; longer decays darken.
//  lowCut    20..500 Hz (log), default 80. Input highpass.
//  highCut   4000..20000 Hz (log), default 18000. Wet output lowpass.
//  bassDecay 0.5..1.5 x, default 1.0. Low-band decay-time multiplier.
//  width     0..100 %, default 100. Wet stereo width (mid/side).
//  mix       0..100 %, default 100 (v1.1; the user uses sends, not
//            inserts. v1.0.0 shipped 30 %. DAW-saved settings are
//            unaffected - only the fresh-instance default changed).
//  output    -24..+12 dB, default 0.
//  preset    choice of 10 factory presets: Init/Vocal Plate/Snare
//            Plate/Long Plate/Dark Vintage (v1.0) plus Short Plate/
//            Bright Air/Warm Vocal/Huge Plate/Lo-Fi Plate (added
//            2026-12-04 in v1.1, appended so the original indices
//            0-4 never move). Changing it sets the listed parameters
//            (lastPreset pattern, never applied on state load) and
//            dips the wet signal (50 ms out / 50 ms in, v1.1). Init
//            resets all parameters; the other presets set only their
//            listed parameters and never touch Mix / Output.
// User presets (v1.1): named snapshots saved as JSON files, shown in
//            the editor's preset menu as "User: <name>" (see
//            ParameterSnapshot.h). A/B comparison (v1.1): two
//            snapshots auto-kept while editing, persisted in the DAW
//            state, plus an A -> B copy button in the editor (same
//            as ReviVerb 480). Both exclude the preset selector.
class SimplePlateAudioProcessor final : public juce::AudioProcessor
{
public:
    SimplePlateAudioProcessor();
    ~SimplePlateAudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }

    // --- Parameter snapshots (user presets + A/B; message thread) ---
    // Captures / applies the plain values of every parameter except
    // the factory preset selector.
    simpleplate::ParameterSnapshot captureParameterSnapshot();
    void applyParameterSnapshot (const simpleplate::ParameterSnapshot& snapshot);

    // --- A/B comparison ---
    // Switching slots auto-keeps the current edits in the outgoing
    // slot; an uninitialised incoming slot starts as a copy of the
    // current settings, an initialised one is applied.
    int getActiveABSlot() const { return activeABSlot; }
    void setActiveABSlot (int slot);
    void copyABSlotAToB();
    const simpleplate::ParameterSnapshot& getABSlot (int slot) const
    { return slot == 1 ? abSlotB : abSlotA; }

    // --- User presets (file IO; message thread only) ---
    juce::StringArray getUserPresetNames() const { return simpleplate::listUserPresetNames(); }
    bool userPresetExists (const juce::String& name) const { return simpleplate::userPresetExists (name); }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name) { return simpleplate::deleteUserPreset (name); }

    // Ask the audio thread to dip the wet signal briefly (used when a
    // user preset is loaded from the editor; factory preset changes
    // start the same fade directly inside processBlock).
    void requestWetFade() { wetFadeRequested.store (true); }

    // GUI preset-menu re-selection: choosing the factory preset
    // that is ALREADY current changes no parameter value, so the
    // processBlock change poll (applyPresetIfChanged) would never
    // re-apply it. The editor calls this right after setting the
    // preset parameter from the menu; the next processBlock then
    // applies that preset once more. (Corrected pattern from
    // ReviDrum V v1.2.2 / shared template; the editor half is
    // PresetMenuButton + the editor's own PopupMenu - keep the
    // two halves together, never a ComboBox showPopup override.)
    void requestPresetReapply (int index) { pendingPresetReapply.store (index); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID    = "bypass";
    static constexpr const char* preDelayParameterID  = "preDelay";
    static constexpr const char* decayParameterID     = "decay";
    static constexpr const char* dampingParameterID   = "damping";
    static constexpr const char* lowCutParameterID    = "lowCut";
    static constexpr const char* highCutParameterID   = "highCut";
    static constexpr const char* bassDecayParameterID = "bassDecay";
    static constexpr const char* widthParameterID     = "width";
    static constexpr const char* mixParameterID       = "mix";
    static constexpr const char* outputParameterID    = "output";
    static constexpr const char* presetParameterID    = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* preDelayParameter = nullptr;
    std::atomic<float>* decayParameter = nullptr;
    std::atomic<float>* dampingParameter = nullptr;
    std::atomic<float>* lowCutParameter = nullptr;
    std::atomic<float>* highCutParameter = nullptr;
    std::atomic<float>* bassDecayParameter = nullptr;
    std::atomic<float>* widthParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* presetParameter = nullptr;
    int lastPreset = -1;
    // Editor-requested re-application of the current factory
    // preset; consumed by applyPresetIfChanged(). -1 = none.
    std::atomic<int> pendingPresetReapply { -1 };

    // A/B slots (message-thread owned; the audio thread never reads
    // them - switching applies values through the parameters).
    simpleplate::ParameterSnapshot abSlotA, abSlotB;
    int activeABSlot = 0;

    DattorroPlate plate;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;
    juce::dsp::StateVariableTPTFilter<float> lowCutFilterL, lowCutFilterR;
    juce::dsp::StateVariableTPTFilter<float> highCutFilterL, highCutFilterR;

    // Pre-Delay dual-tap crossfade (v1.1 fix): the delay time itself
    // is never smoothed (that pitch-bends the signal). When the target
    // changes by more than ~1.5 ms, the old tap and the new tap are
    // crossfaded over 90 ms with both taps held static.
    float preDelayActiveMs = 20.0f;   // current static tap (not fading)
    float preDelayFadeFromMs = 20.0f, preDelayFadeToMs = 20.0f;
    bool preDelayFading = false;
    int preDelayFadePos = 0, preDelayFadeLength = 1;

    // Preset-change wet fade (v1.1 fix): when a factory or user preset
    // is applied, the wet signal dips to zero over 50 ms and fades
    // back in over 50 ms instead of switching the sound instantly.
    int wetFadePhase = 0; // 0 = idle, 1 = fading out, 2 = fading in
    int wetFadePos = 0, wetFadeLength = 1;
    float wetFadeGain = 1.0f;
    std::atomic<bool> wetFadeRequested { false };

    // v1.1 fix: DSP parameter smoothing lengthened to 120 ms (fast
    // knob moves used to produce a brief smeared artefact at 30-50 ms).
    // Mix / Output / Width are output-stage controls and keep their
    // shorter smoothing, as on ReviVerb 480; bypass stays 40 ms.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedDecay, smoothedDamping, smoothedBassDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedLowCut, smoothedHighCut;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedWidth, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimplePlateAudioProcessor)
};
