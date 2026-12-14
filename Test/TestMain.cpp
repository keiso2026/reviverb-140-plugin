// Headless DSP sanity test for ReviVerb 140.
// Renders an impulse through the processor at several Decay settings and
// checks: output is finite, peak is bounded (no runaway feedback), the
// -60 dB tail time grows with Decay and is in a plausible range, stereo
// channels differ (decorrelated taps), and bypass passes dry through.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
void setParam (SimplePlateAudioProcessor& proc, const char* id, float plainValue)
{
    if (auto* param = proc.getValueTreeState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

struct RenderResult
{
    double peak = 0.0;
    double tailMinus60dB = -1.0; // seconds after impulse, -1 = never reached
    double stereoDiffRms = 0.0;
    double outputRms = 0.0; // RMS of the output over the whole render
    bool finite = true;
};

RenderResult renderImpulse (float decaySeconds, bool bypass)
{
    SimplePlateAudioProcessor proc;
    proc.prepareToPlay (48000.0, 512);
    setParam (proc, SimplePlateAudioProcessor::mixParameterID, 100.0f);
    setParam (proc, SimplePlateAudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, SimplePlateAudioProcessor::decayParameterID, decaySeconds);
    if (bypass)
        setParam (proc, SimplePlateAudioProcessor::bypassParameterID, 1.0f);

    const int blockSize = 512;
    const double seconds = 10.0;
    const int numBlocks = (int) (seconds * 48000.0 / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;

    std::vector<double> windowRms; // per 50 ms
    const int windowBlocks = (int) (0.05 * 48000.0 / blockSize); // ~4.7 -> use sample count instead
    juce::ignoreUnused (windowBlocks);
    double windowSum = 0.0;
    int windowCount = 0;
    const int windowSamples = 2400; // 50 ms at 48 kHz
    int sampleInWindow = 0;

    RenderResult result;
    double diffSum = 0.0;
    double outSum = 0.0;
    long long totalSamples = 0;
    bool impulseDone = false;

    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        if (! impulseDone && b >= 10) // 5120 samples of silence first (~107 ms)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            const double e = 0.5 * ((double) l * l + (double) r * r);
            windowSum += e;
            outSum += e;
            diffSum += (double) (l - r) * (l - r);
            ++totalSamples;
            if (++sampleInWindow >= windowSamples)
            {
                windowRms.push_back (std::sqrt (windowSum / windowSamples));
                windowSum = 0.0;
                sampleInWindow = 0;
                ++windowCount;
            }
        }
    }
    result.stereoDiffRms = std::sqrt (diffSum / (double) std::max<long long> (1, totalSamples));
    result.outputRms = std::sqrt (outSum / (double) std::max<long long> (1, totalSamples));

    // Peak window RMS, then first window after it that falls below -60 dB.
    double peakRms = 0.0;
    int peakIdx = 0;
    for (int i = 0; i < (int) windowRms.size(); ++i)
        if (windowRms[(size_t) i] > peakRms) { peakRms = windowRms[(size_t) i]; peakIdx = i; }
    const double threshold = peakRms * 0.001; // -60 dB
    for (int i = peakIdx + 1; i < (int) windowRms.size(); ++i)
    {
        if (windowRms[(size_t) i] < threshold)
        {
            // Window i starts at impulse time + (i - 10 blocks worth)...
            // Windows are counted from render start; impulse was in block 10
            // (~0.107 s in), i.e. around window 2. Report relative to the
            // peak window, which is good enough for a sanity check.
            result.tailMinus60dB = (i - peakIdx) * 0.05;
            break;
        }
    }
    proc.releaseResources();
    return result;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok) ++failures;
    };

    auto shortDecay = renderImpulse (0.5f, false);
    std::printf ("Decay 0.5s: peak=%.3f tail-60dB=%.2fs diffRMS=%.4f finite=%d\n",
                 shortDecay.peak, shortDecay.tailMinus60dB, shortDecay.stereoDiffRms, (int) shortDecay.finite);
    auto midDecay = renderImpulse (2.0f, false);
    std::printf ("Decay 2.0s: peak=%.3f tail-60dB=%.2fs diffRMS=%.4f outRMS=%.4f diff/out=%.2f finite=%d\n",
                 midDecay.peak, midDecay.tailMinus60dB, midDecay.stereoDiffRms, midDecay.outputRms,
                 midDecay.outputRms > 0.0 ? midDecay.stereoDiffRms / midDecay.outputRms : 0.0,
                 (int) midDecay.finite);
    auto longDecay = renderImpulse (4.0f, false);
    std::printf ("Decay 4.0s: peak=%.3f tail-60dB=%.2fs diffRMS=%.4f finite=%d\n",
                 longDecay.peak, longDecay.tailMinus60dB, longDecay.stereoDiffRms, (int) longDecay.finite);

    check (shortDecay.finite && midDecay.finite && longDecay.finite, "all samples finite (no NaN/inf)");
    check (shortDecay.peak > 0.01 && shortDecay.peak < 4.0, "short decay peak audible and bounded");
    check (midDecay.peak > 0.01 && midDecay.peak < 4.0, "mid decay peak audible and bounded");
    check (longDecay.peak > 0.01 && longDecay.peak < 4.0, "long decay peak audible and bounded");
    check (shortDecay.tailMinus60dB > 0.1 && shortDecay.tailMinus60dB < 1.5, "Decay 0.5 tail roughly 0.5 s");
    check (midDecay.tailMinus60dB > 1.0 && midDecay.tailMinus60dB < 3.5, "Decay 2.0 tail roughly 2 s");
    check (longDecay.tailMinus60dB > 2.5 && longDecay.tailMinus60dB < 7.0, "Decay 4.0 tail roughly 4 s");
    check (shortDecay.tailMinus60dB < midDecay.tailMinus60dB
           && midDecay.tailMinus60dB < longDecay.tailMinus60dB, "tail length follows Decay");
    // Decorrelation is judged relative to the output level: for two
    // uncorrelated equal-power channels diffRMS / channelRMS is ~1.41,
    // for identical (mono) channels it is 0. An absolute threshold is
    // meaningless here because the wet level of a single-sample impulse
    // is low and most of the render is silence.
    check (midDecay.outputRms > 0.0 && midDecay.stereoDiffRms > 0.5 * midDecay.outputRms,
           "stereo output decorrelated (diff RMS > 0.5 x output RMS)");

    auto bypassed = renderImpulse (2.0f, true);
    std::printf ("Bypass: peak=%.3f tail-60dB=%.2fs\n", bypassed.peak, bypassed.tailMinus60dB);
    check (bypassed.finite && bypassed.peak > 0.9 && bypassed.peak < 1.1, "bypass passes the dry impulse at unity");
    check (bypassed.tailMinus60dB >= 0.0 && bypassed.tailMinus60dB < 0.3, "bypass has no reverb tail");

    // ---- v1.1 checks (added 2026-12-03; the 11 checks above are the
    // original v1.0.0 suite with unchanged thresholds) ----

    // Mix default is 100 % since v1.1 (send use). The DSP checks above
    // set Mix explicitly to 100 %, so nothing there depended on the
    // old 30 % default.
    {
        SimplePlateAudioProcessor proc;
        const float mixDefault = proc.getValueTreeState()
            .getRawParameterValue (SimplePlateAudioProcessor::mixParameterID)->load();
        std::printf ("Mix default: %.1f %%\n", mixDefault);
        check (std::abs (mixDefault - 100.0f) < 0.01f, "v1.1: Mix default is 100 %");
    }

    // A/B comparison: edits auto-keep per slot, switching restores.
    {
        SimplePlateAudioProcessor p1;
        auto rawDecay = [&p1] {
            return p1.getValueTreeState()
                .getRawParameterValue (SimplePlateAudioProcessor::decayParameterID)->load();
        };
        setParam (p1, SimplePlateAudioProcessor::decayParameterID, 3.5f);
        setParam (p1, SimplePlateAudioProcessor::mixParameterID, 55.0f);
        p1.setActiveABSlot (1); // A keeps {3.5, 55}; B starts as a copy
        check (p1.getActiveABSlot() == 1, "v1.1: A/B switches to slot B");
        setParam (p1, SimplePlateAudioProcessor::decayParameterID, 1.2f); // edit on B
        p1.setActiveABSlot (0); // B keeps {1.2}; A is applied again
        std::printf ("A/B: back on A, decay=%.2f (expect 3.50)\n", rawDecay());
        check (std::abs (rawDecay() - 3.5f) < 0.01f, "v1.1: switching back to A restores its snapshot");
        p1.setActiveABSlot (1);
        std::printf ("A/B: back on B, decay=%.2f (expect 1.20)\n", rawDecay());
        check (std::abs (rawDecay() - 1.2f) < 0.01f, "v1.1: switching back to B restores its snapshot");

        // State round-trip: A/B slots and the active side survive.
        juce::MemoryBlock state;
        p1.getStateInformation (state);
        SimplePlateAudioProcessor p2;
        p2.setStateInformation (state.getData(), (int) state.getSize());
        check (p2.getActiveABSlot() == 1
               && p2.getABSlot (0).initialised && p2.getABSlot (1).initialised,
               "v1.1: A/B slots survive a state save/load round-trip");
        const auto slotA = p2.getABSlot (0);
        const auto itA = slotA.values.find (SimplePlateAudioProcessor::decayParameterID);
        check (itA != slotA.values.end() && std::abs (itA->second - 3.5f) < 0.01f,
               "v1.1: slot A contents survive the round-trip");
    }

    // A -> B copy button (added 2026-12-03, same behaviour as
    // ReviVerb 480's copyABSlotAToB): a slot-only operation that
    // never switches the active side and never changes the live
    // parameters.
    auto slotValue = [] (SimplePlateAudioProcessor& proc, int slot, const char* id, float fallback)
    {
        const auto& snapshot = proc.getABSlot (slot);
        const auto it = snapshot.values.find (id);
        return it != snapshot.values.end() ? it->second : fallback;
    };

    // Copy with A active: the live edits are captured into A first,
    // so B receives the edited values, not the stale stored snapshot.
    {
        SimplePlateAudioProcessor p6;
        auto rawDecay6 = [&p6] {
            return p6.getValueTreeState()
                .getRawParameterValue (SimplePlateAudioProcessor::decayParameterID)->load();
        };
        setParam (p6, SimplePlateAudioProcessor::decayParameterID, 3.5f);
        setParam (p6, SimplePlateAudioProcessor::mixParameterID, 55.0f);
        p6.setActiveABSlot (1); // A stores {3.5, 55}
        p6.setActiveABSlot (0); // back on A
        setParam (p6, SimplePlateAudioProcessor::decayParameterID, 1.8f); // edit on A (live only)
        p6.copyABSlotAToB();
        check (p6.getABSlot (1).initialised
               && std::abs (slotValue (p6, 1, SimplePlateAudioProcessor::decayParameterID, -1.0f) - 1.8f) < 0.01f
               && std::abs (slotValue (p6, 1, SimplePlateAudioProcessor::mixParameterID, -1.0f) - 55.0f) < 0.01f,
               "v1.1: copy A->B stores the edited A values in B");
        check (p6.getActiveABSlot() == 0 && std::abs (rawDecay6() - 1.8f) < 0.01f,
               "v1.1: copy A->B keeps the active slot and live values");
        setParam (p6, SimplePlateAudioProcessor::decayParameterID, 0.9f); // move live away
        p6.setActiveABSlot (1); // B is applied
        std::printf ("A->B copy: on B, decay=%.2f (expect 1.80)\n", rawDecay6());
        check (std::abs (rawDecay6() - 1.8f) < 0.01f,
               "v1.1: switching to B restores the copied values");
    }

    // Copy before A/B was ever used: A is seeded from the current
    // settings first, so both slots end up initialised with them.
    {
        SimplePlateAudioProcessor p7;
        setParam (p7, SimplePlateAudioProcessor::decayParameterID, 2.7f);
        check (! p7.getABSlot (0).initialised && ! p7.getABSlot (1).initialised,
               "v1.1: fresh processor has uninitialised A/B slots");
        p7.copyABSlotAToB();
        check (p7.getABSlot (0).initialised && p7.getABSlot (1).initialised
               && std::abs (slotValue (p7, 1, SimplePlateAudioProcessor::decayParameterID, -1.0f) - 2.7f) < 0.01f,
               "v1.1: copy from uninitialised state seeds A and B with current settings");
        const float liveDecay7 = p7.getValueTreeState()
            .getRawParameterValue (SimplePlateAudioProcessor::decayParameterID)->load();
        check (p7.getActiveABSlot() == 0 && std::abs (liveDecay7 - 2.7f) < 0.01f,
               "v1.1: copy from uninitialised state keeps active slot and live values");
    }

    // Copy with B active: A's STORED snapshot is the source (the live
    // settings belong to B and must not be captured into A), and the
    // live sound is left alone.
    {
        SimplePlateAudioProcessor p8;
        auto rawDecay8 = [&p8] {
            return p8.getValueTreeState()
                .getRawParameterValue (SimplePlateAudioProcessor::decayParameterID)->load();
        };
        setParam (p8, SimplePlateAudioProcessor::decayParameterID, 3.5f);
        p8.setActiveABSlot (1); // A stores {3.5}; now editing on B
        setParam (p8, SimplePlateAudioProcessor::decayParameterID, 1.2f); // live edit on B
        p8.copyABSlotAToB();
        check (std::abs (slotValue (p8, 1, SimplePlateAudioProcessor::decayParameterID, -1.0f) - 3.5f) < 0.01f
               && std::abs (slotValue (p8, 0, SimplePlateAudioProcessor::decayParameterID, -1.0f) - 3.5f) < 0.01f,
               "v1.1: copy with B active copies A's stored snapshot into B");
        check (p8.getActiveABSlot() == 1 && std::abs (rawDecay8() - 1.2f) < 0.01f,
               "v1.1: copy with B active keeps the active slot and live values");
    }

    // The copied B is part of the plugin state, so it survives a DAW
    // project save/load round-trip.
    {
        SimplePlateAudioProcessor p9;
        setParam (p9, SimplePlateAudioProcessor::decayParameterID, 2.2f);
        p9.copyABSlotAToB();
        juce::MemoryBlock state;
        p9.getStateInformation (state);
        SimplePlateAudioProcessor p10;
        p10.setStateInformation (state.getData(), (int) state.getSize());
        check (p10.getActiveABSlot() == 0
               && p10.getABSlot (0).initialised && p10.getABSlot (1).initialised
               && std::abs (slotValue (p10, 1, SimplePlateAudioProcessor::decayParameterID, -1.0f) - 2.2f) < 0.01f,
               "v1.1: copied B survives a state save/load round-trip");
    }

    // Backward compatibility: a v1.0.0 state (plain APVTS tree, no
    // ABState child) still loads, with empty A/B slots.
    {
        SimplePlateAudioProcessor p3;
        setParam (p3, SimplePlateAudioProcessor::decayParameterID, 4.2f);
        juce::MemoryBlock oldState;
        auto plainTree = p3.getValueTreeState().copyState();
        std::unique_ptr<juce::XmlElement> xml (plainTree.createXml());
        p3.copyXmlToBinary (*xml, oldState);

        SimplePlateAudioProcessor p4;
        p4.setStateInformation (oldState.getData(), (int) oldState.getSize());
        const float loadedDecay = p4.getValueTreeState()
            .getRawParameterValue (SimplePlateAudioProcessor::decayParameterID)->load();
        std::printf ("Old state: decay=%.2f (expect 4.20), AB initialised=%d/%d\n",
                     loadedDecay, (int) p4.getABSlot (0).initialised, (int) p4.getABSlot (1).initialised);
        check (std::abs (loadedDecay - 4.2f) < 0.01f, "v1.1: v1.0.0 state loads its parameters");
        check (! p4.getABSlot (0).initialised && ! p4.getABSlot (1).initialised
               && p4.getActiveABSlot() == 0,
               "v1.1: v1.0.0 state loads with empty A/B slots");
    }

    // User presets: save / list / load / delete round-trip, redirected
    // to a temporary folder so the real preset folder is untouched.
    {
        auto tempDir = juce::File::createTempFile ("simpleplate-presets");
        tempDir.deleteFile();
        tempDir.createDirectory();
        // Mirror the production layout: <root>/ReviVerb 140/User Presets
        simpleplate::userPresetDirectoryOverride() =
            tempDir.getChildFile ("ReviVerb 140").getChildFile ("User Presets");

        SimplePlateAudioProcessor p5;
        auto rawOf = [&p5] (const char* id) {
            return p5.getValueTreeState().getRawParameterValue (id)->load();
        };
        setParam (p5, SimplePlateAudioProcessor::decayParameterID, 2.7f);
        setParam (p5, SimplePlateAudioProcessor::dampingParameterID, 5000.0f);
        check (p5.saveUserPreset ("Test Preset"), "v1.1: user preset saves to file");
        check (p5.getUserPresetNames().contains ("Test Preset"), "v1.1: user preset is listed");
        setParam (p5, SimplePlateAudioProcessor::decayParameterID, 0.8f);
        setParam (p5, SimplePlateAudioProcessor::dampingParameterID, 12000.0f);
        check (p5.loadUserPreset ("Test Preset"), "v1.1: user preset loads from file");
        std::printf ("User preset round-trip: decay=%.2f (expect 2.70), damping=%.0f (expect 5000)\n",
                     rawOf (SimplePlateAudioProcessor::decayParameterID),
                     rawOf (SimplePlateAudioProcessor::dampingParameterID));
        check (std::abs (rawOf (SimplePlateAudioProcessor::decayParameterID) - 2.7f) < 0.01f
               && std::abs (rawOf (SimplePlateAudioProcessor::dampingParameterID) - 5000.0f) < 1.0f,
               "v1.1: user preset restores the saved values");
        check (p5.deleteUserPreset ("Test Preset") && ! p5.userPresetExists ("Test Preset"),
               "v1.1: user preset deletes");

        simpleplate::userPresetDirectoryOverride() = juce::File();
        tempDir.deleteFile();
    }

    // ---- Factory presets (5 added 2026-12-04 in v1.1: Short Plate /
    // Bright Air / Warm Vocal / Huge Plate / Lo-Fi Plate, appended at
    // indices 5-9 so the v1.0 indices 0-4 never move) ----
    // Presets apply inside processBlock (applyPresetIfChanged), so a
    // silent block is run after changing the choice parameter.
    auto runBlock = [] (SimplePlateAudioProcessor& proc)
    {
        juce::AudioBuffer<float> buffer (2, 64);
        juce::MidiBuffer midi;
        proc.processBlock (buffer, midi);
    };
    auto applyFactoryPreset = [&runBlock] (SimplePlateAudioProcessor& proc, int index)
    {
        runBlock (proc); // sync lastPreset to the current choice
        setParam (proc, SimplePlateAudioProcessor::presetParameterID, (float) index);
        runBlock (proc); // the change fires applyPresetIfChanged
    };
    auto rawParam = [] (SimplePlateAudioProcessor& proc, const char* id)
    {
        return proc.getValueTreeState().getRawParameterValue (id)->load();
    };

    // The factory presets live in the "preset" choice parameter (this
    // project does not use AudioProcessor programmes): 10 items, the
    // original five first, in order.
    {
        SimplePlateAudioProcessor proc;
        auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
            proc.getValueTreeState().getParameter (SimplePlateAudioProcessor::presetParameterID));
        check (choice != nullptr && choice->choices.size() == 10,
               "v1.1: factory preset count is 10");
        const juce::StringArray expectedNames { "Init", "Vocal Plate", "Snare Plate", "Long Plate", "Dark Vintage",
                                                "Short Plate", "Bright Air", "Warm Vocal", "Huge Plate", "Lo-Fi Plate" };
        bool namesOk = choice != nullptr && choice->choices.size() == expectedNames.size();
        for (int i = 0; namesOk && i < expectedNames.size(); ++i)
            namesOk = choice->choices[i] == expectedNames[i];
        check (namesOk, "v1.1: factory preset names and order (original five first)");
    }

    // A/B snapshots and user presets store parameter VALUES, never the
    // factory preset index (the preset parameter is excluded from
    // snapshots), so appending presets cannot break saved state.
    {
        SimplePlateAudioProcessor proc;
        const auto snapshot = proc.captureParameterSnapshot();
        check (snapshot.initialised
               && snapshot.values.find (SimplePlateAudioProcessor::presetParameterID) == snapshot.values.end(),
               "v1.1: snapshots exclude the factory preset selector");
    }

    // Every non-Init preset sets ONLY its listed parameters. Each test
    // starts from the Init values with Mix / Output deliberately
    // dirtied (55 % / -6 dB): both must survive, proving the presets
    // never touch them, and every unlisted parameter must stay at the
    // Init value.
    struct PresetExpectation
    {
        int index;
        const char* name;
        float preDelay, decay, damping, lowCut, highCut, bassDecay, width;
    };
    auto checkPreset = [&] (const PresetExpectation& e, const char* what)
    {
        SimplePlateAudioProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        setParam (proc, SimplePlateAudioProcessor::preDelayParameterID, 20.0f);
        setParam (proc, SimplePlateAudioProcessor::decayParameterID, 2.0f);
        setParam (proc, SimplePlateAudioProcessor::dampingParameterID, 8000.0f);
        setParam (proc, SimplePlateAudioProcessor::lowCutParameterID, 80.0f);
        setParam (proc, SimplePlateAudioProcessor::highCutParameterID, 18000.0f);
        setParam (proc, SimplePlateAudioProcessor::bassDecayParameterID, 1.0f);
        setParam (proc, SimplePlateAudioProcessor::widthParameterID, 100.0f);
        setParam (proc, SimplePlateAudioProcessor::mixParameterID, 55.0f);
        setParam (proc, SimplePlateAudioProcessor::outputParameterID, -6.0f);
        applyFactoryPreset (proc, e.index);
        const float preDelay = rawParam (proc, SimplePlateAudioProcessor::preDelayParameterID);
        const float decay    = rawParam (proc, SimplePlateAudioProcessor::decayParameterID);
        const float damping  = rawParam (proc, SimplePlateAudioProcessor::dampingParameterID);
        const float lowCut   = rawParam (proc, SimplePlateAudioProcessor::lowCutParameterID);
        const float highCut  = rawParam (proc, SimplePlateAudioProcessor::highCutParameterID);
        const float bass     = rawParam (proc, SimplePlateAudioProcessor::bassDecayParameterID);
        const float width    = rawParam (proc, SimplePlateAudioProcessor::widthParameterID);
        const float mix      = rawParam (proc, SimplePlateAudioProcessor::mixParameterID);
        const float output   = rawParam (proc, SimplePlateAudioProcessor::outputParameterID);
        std::printf ("Preset %-12s decay=%.2f preDelay=%.1f damping=%.0f lowCut=%.0f highCut=%.0f bass=%.2f width=%.0f mix=%.0f out=%.1f\n",
                     e.name, decay, preDelay, damping, lowCut, highCut, bass, width, mix, output);
        check (std::abs (preDelay - e.preDelay) < 0.15f
               && std::abs (decay - e.decay) < 0.02f
               && std::abs (damping - e.damping) < 20.0f
               && std::abs (lowCut - e.lowCut) < 2.0f
               && std::abs (highCut - e.highCut) < 20.0f
               && std::abs (bass - e.bassDecay) < 0.011f
               && std::abs (width - e.width) < 0.51f
               && std::abs (mix - 55.0f) < 0.51f
               && std::abs (output - (-6.0f)) < 0.11f, what);
        proc.releaseResources();
    };

    // The original five keep their exact v1.0 values.
    checkPreset ({ 1, "Vocal Plate",  35.0f, 2.4f, 9000.0f,  80.0f, 18000.0f, 1.0f, 100.0f },
                 "v1.1: Vocal Plate still applies its v1.0 values");
    checkPreset ({ 2, "Snare Plate",  5.0f,  1.4f, 12000.0f, 80.0f, 18000.0f, 1.0f, 100.0f },
                 "v1.1: Snare Plate still applies its v1.0 values");
    checkPreset ({ 3, "Long Plate",   50.0f, 4.5f, 6000.0f,  80.0f, 18000.0f, 1.0f, 100.0f },
                 "v1.1: Long Plate still applies its v1.0 values");
    checkPreset ({ 4, "Dark Vintage", 20.0f, 2.8f, 4000.0f,  80.0f, 8000.0f,  1.0f, 100.0f },
                 "v1.1: Dark Vintage still applies its v1.0 values");

    // The five new presets apply their specified values.
    checkPreset ({ 5, "Short Plate", 8.0f,  0.8f, 12000.0f, 120.0f, 18000.0f, 1.0f, 100.0f },
                 "v1.1: Short Plate applies its specified values");
    checkPreset ({ 6, "Bright Air",   25.0f, 1.8f, 14000.0f, 80.0f,  20000.0f, 1.0f, 100.0f },
                 "v1.1: Bright Air applies its specified values");
    checkPreset ({ 7, "Warm Vocal",   40.0f, 3.0f, 6000.0f,  80.0f,  10000.0f, 1.2f, 100.0f },
                 "v1.1: Warm Vocal applies its specified values");
    checkPreset ({ 8, "Huge Plate",   60.0f, 6.0f, 5000.0f,  80.0f,  18000.0f, 1.3f, 100.0f },
                 "v1.1: Huge Plate applies its specified values");
    checkPreset ({ 9, "Lo-Fi Plate",  15.0f, 2.0f, 3000.0f,  200.0f, 6000.0f,  1.0f, 70.0f },
                 "v1.1: Lo-Fi Plate applies its specified values");

    // Init is the exception: it resets EVERY parameter (including
    // Mix / Output) to the defaults.
    {
        SimplePlateAudioProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        setParam (proc, SimplePlateAudioProcessor::preDelayParameterID, 100.0f);
        setParam (proc, SimplePlateAudioProcessor::decayParameterID, 4.0f);
        setParam (proc, SimplePlateAudioProcessor::dampingParameterID, 3000.0f);
        setParam (proc, SimplePlateAudioProcessor::lowCutParameterID, 300.0f);
        setParam (proc, SimplePlateAudioProcessor::highCutParameterID, 5000.0f);
        setParam (proc, SimplePlateAudioProcessor::bassDecayParameterID, 1.4f);
        setParam (proc, SimplePlateAudioProcessor::widthParameterID, 40.0f);
        setParam (proc, SimplePlateAudioProcessor::mixParameterID, 55.0f);
        setParam (proc, SimplePlateAudioProcessor::outputParameterID, -6.0f);
        applyFactoryPreset (proc, 4); // move the choice away first
        applyFactoryPreset (proc, 0); // ...so switching back fires Init
        check (std::abs (rawParam (proc, SimplePlateAudioProcessor::preDelayParameterID) - 20.0f) < 0.15f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::decayParameterID) - 2.0f) < 0.02f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::dampingParameterID) - 8000.0f) < 20.0f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::lowCutParameterID) - 80.0f) < 2.0f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::highCutParameterID) - 18000.0f) < 20.0f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::bassDecayParameterID) - 1.0f) < 0.011f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::widthParameterID) - 100.0f) < 0.51f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::mixParameterID) - 100.0f) < 0.51f
               && std::abs (rawParam (proc, SimplePlateAudioProcessor::outputParameterID) - 0.0f) < 0.11f,
               "v1.1: Init still resets all parameters to the defaults");
        proc.releaseResources();
    }


    // ---- Editor sequences (preset re-selection fix, ported
    // 2026-12-14 from the shared template / ReviDrum V v1.2.2
    // pattern: plain PresetMenuButton -> openPresetMenu() +
    // processor requestPresetReapply()). These drive the actual
    // editor + menu-callback path headlessly via the presenter
    // test hook, not just processor functions. ----
    {
        SimplePlateAudioProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        std::unique_ptr<SimplePlateAudioProcessorEditor> editor (
            dynamic_cast<SimplePlateAudioProcessorEditor*> (proc.createEditor()));
        check (editor != nullptr, "editor: editor creates headlessly");

        std::function<void (int)> menuCallback;
        int menuItems = 0;
        editor->setPresetMenuPresenter (
            [&menuCallback, &menuItems] (juce::PopupMenu menu, std::function<void (int)> cb)
            {
                menuItems = menu.getNumItems();
                menuCallback = std::move (cb);
            });
        auto rawDecayEd = [&proc] {
            return proc.getValueTreeState()
                .getRawParameterValue (SimplePlateAudioProcessor::decayParameterID)->load();
        };

        runBlock (proc); // audio running: syncs lastPreset, as in a DAW
        // Sequence 1+2: open menu -> select Vocal Plate (id 2) ->
        // edit Decay -> open menu again -> re-select the SAME
        // preset -> the preset value is restored. (Also proves
        // the menu opens a second time: no latched popup state.)
        editor->openPresetMenu();
        check (editor->getPresetMenuOpenCount() == 1 && menuCallback != nullptr,
               "editor sequence: preset menu opens (1st time)");
        menuCallback (2); // Vocal Plate: Decay 2.4 s
        runBlock (proc);
        std::printf ("Editor: after selecting Vocal Plate, decay=%.2f (expect 2.40)\n", rawDecayEd());
        check (std::abs (rawDecayEd() - 2.4f) < 0.02f,
               "editor sequence: selecting a preset applies it");
        setParam (proc, SimplePlateAudioProcessor::decayParameterID, 0.9f); // edit
        editor->openPresetMenu();
        check (editor->getPresetMenuOpenCount() == 2,
               "editor sequence: preset menu opens again after selecting");
        menuCallback (2); // re-select the currently shown preset
        runBlock (proc);
        std::printf ("Editor: after re-selecting Vocal Plate, decay=%.2f (expect 2.40)\n", rawDecayEd());
        check (std::abs (rawDecayEd() - 2.4f) < 0.02f,
               "editor sequence: re-selecting the shown preset restores its value");

        // Sequence 3: open menu -> close without selecting (0)
        // -> nothing changes.
        setParam (proc, SimplePlateAudioProcessor::decayParameterID, 1.1f); // edit
        editor->openPresetMenu();
        menuCallback (0); // dismissed
        runBlock (proc);
        check (std::abs (rawDecayEd() - 1.1f) < 0.02f,
               "editor sequence: closing the menu without selecting changes nothing");

        // Sequence 4: edit -> switch A/B away and back (through
        // the actual A/B buttons) -> the edit survives on its side.
        juce::TextButton* buttonA = nullptr;
        juce::TextButton* buttonB = nullptr;
        for (auto* child : editor->getChildren())
            if (auto* b = dynamic_cast<juce::TextButton*> (child))
            {
                if (b->getButtonText() == "A") buttonA = b;
                if (b->getButtonText() == "B") buttonB = b;
            }
        check (buttonA != nullptr && buttonB != nullptr,
               "editor sequence: A/B buttons found in the editor");
        // triggerClick() posts a command message; dispatch it.
        auto clickButton = [] (juce::TextButton* b)
        {
            b->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        };
        setParam (proc, SimplePlateAudioProcessor::decayParameterID, 1.7f); // edit on A
        clickButton (buttonB); // switch to B (starts as a copy of A)
        std::printf ("Editor A/B: after B click active=%d decay=%.2f\n", proc.getActiveABSlot(), rawDecayEd());
        setParam (proc, SimplePlateAudioProcessor::decayParameterID, 2.9f); // edit on B
        clickButton (buttonA); // back to A
        std::printf ("Editor A/B: after A click active=%d decay=%.2f\n", proc.getActiveABSlot(), rawDecayEd());
        const float backOnA = rawDecayEd();
        clickButton (buttonB); // and back to B
        std::printf ("Editor A/B: back on A decay=%.2f (expect 1.70), back on B decay=%.2f (expect 2.90)\n",
                     backOnA, rawDecayEd());
        check (std::abs (backOnA - 1.7f) < 0.02f && std::abs (rawDecayEd() - 2.9f) < 0.02f,
               "editor sequence: A/B edits survive switching away and back");

        editor.reset();
        proc.releaseResources();
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
