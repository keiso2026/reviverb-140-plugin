# ReviVerb 140 - Specification v1.1

Status: v1.0 confirmed by user on 2026-12-02 ("recommended plan") and
built the same day. v1.1.0 additions (user presets, A/B comparison,
Mix default 100 %, common reverb fixes) implemented in source on
2026-12-03 per the user's instructions; the user instructed the
v1.1.0 build on 2026-12-14.
Date: 2026-12-02 (v1.0), 2026-12-03 (v1.1)

Rename (2026-12-03): the product was renamed from "Simple Plate" to
"ReviVerb 140", joining the ReviVerb series (the other Retro Verb
plugins were renamed to ReviVerb the same day). The modelled hardware
remains a vintage plate reverb; no maker or product name is used in
the product name.
The rename folds into the unbuilt v1.1.0 (version stays 1.1.0).
Unchanged: plugin code SPlt, manufacturer code Keis, bundle ID
com.keiso.simpleplate, parameter IDs, state format, user preset file
format, GitHub repo name (simple-plate-plugin) and workflow artifact
name (SimplePlate-macOS).

## 1. Basic Information
- Name: ReviVerb 140 (renamed from Simple Plate on 2026-12-03)
- Type: Plate reverb effect (vintage plate type). The product name
  does not use any maker's trademark; the vintage hardware is the
  sonic model only.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: SPlt
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later, fixed in
  both CMakeLists.txt (before project()) and the workflow; verified with
  vtool after the build. An empty/unparseable vtool result counts as
  unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.simpleplate
- Version display: small version label in the bottom-right corner of the
  GUI, taken from the project version definition (no hard-coded copy)

## 2. What is modelled from a vintage plate reverb
- A steel plate of about 2 m x 1 m, suspended on springs, driven by an
  input transducer and picked up by two pickups.
- Reverb density is high from the very start. There is no hall-style split
  into distinct early reflections followed by a late tail.
- Decay time on the hardware is set by felt damper pads moving toward or
  away from the plate (about 0.8 to 5 seconds). This is reproduced by the
  single main Decay knob.
- Target character: bright and metallic but not harsh; sits forward on
  vocals and snare. A large-hall sense of space is NOT a goal.

## 3. DSP
- Algorithm: Dattorro-type plate reverb (input diffusion allpasses plus a
  cross-coupled feedback tank), a proven design for plate sounds.
- Tank lowpass controls high-frequency decay, linked to Decay so that
  longer decays darken naturally and shorter decays stay tighter/brighter,
  like the hardware.
- Modulation: no user knob (the hardware has none). Internally only a very
  small amount, below the threshold of audible pitch movement.
- Pre-Delay (v1.1): the delay time is never smoothed (smoothing it
  varispeeds the read position and pitch-bends the signal). When the
  target changes by more than ~1.5 ms, the old tap and the new tap are
  crossfaded over 90 ms with both taps held static (dual-tap crossfade,
  the common keiso reverb rule from the 2026-12-03 ReviVerb 224 fix).
- Parameter smoothing (v1.1): Decay / Damping / Bass Decay / Low Cut /
  High Cut are smoothed over 120 ms (was 30-50 ms). Mix / Output /
  Width keep 20 ms, the ON/OFF crossfade stays ~40 ms.
- Preset change (v1.1): applying a factory or user preset dips the wet
  signal to zero over 50 ms and fades it back in over 50 ms instead of
  switching the sound instantly.
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay.
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).

## 4. Parameters
| Parameter  | Range              | Default | Notes |
|------------|--------------------|---------|-------|
| Pre-Delay  | 0-200 ms           | 20 ms   | |
| Decay      | 0.3-6.0 s (log)    | 2.0 s   | Main control, damper-pad equivalent |
| Damping    | 2-16 kHz equiv.    | 8 kHz   | High-frequency decay amount |
| Low Cut    | 20-500 Hz          | 80 Hz   | Input side, prevents muddiness |
| High Cut   | 4-20 kHz           | 18 kHz  | |
| Bass Decay | 0.5-1.5 x          | 1.0 x   | Low-frequency decay multiplier |
| Width      | 0-100 %            | 100 %   | |
| Mix        | 0-100 %            | 100 %   | v1.1: was 30 % in v1.0.0; the user uses sends, not inserts. Existing DAW-saved settings are unaffected |
| Output     | -24 to +12 dB      | 0 dB    | |
| ON/OFF     | -                  | ON      | 40 ms crossfade |

Not in v1.0 (revisit in v1.1 or later if wanted):
Freeze, Size knob (the hardware plate size is fixed), Gate, Ducking,
additional EQ bands.

## 4b. User presets and A/B comparison (v1.1, standard keiso spec)
- User presets: the current settings can be saved under a user-given
  name and are listed in the SAME preset menu as the factory presets,
  below a separator line as "User: <name>"; the menu also carries
  "Save User Preset..." and (while a user preset is selected)
  "Delete User Preset". Stored as one JSON file per preset in the
  user's application data folder under keiso/ReviVerb 140/User
  Presets, so they persist across DAW restarts. A preset stores ALL
  parameters except the preset selector itself. No file IO happens on
  the audio thread.
- A/B comparison: two snapshots A and B. Edits are automatically kept
  on the currently selected side; the A/B buttons switch sides and
  restore the other side's snapshot. An uninitialised side starts as
  a copy of the current settings. Both snapshots and the active side
  are stored in the plugin state, so they survive DAW project
  save/load. State written by v1.0.0 (no A/B data) still loads, with
  empty slots.
- A -> B copy button (added 2026-12-03, same as ReviVerb 480): a
  small ">" button (ASCII, 28 px wide) between the A and B buttons
  copies A into B.
  If A is the active side, the current settings are captured into A
  first; if neither slot has been used yet, A is seeded from the
  current settings first. The copy never switches the active side
  and never changes the live sound, and the copied B is stored in
  the plugin state like any other slot content.
- Same design as ReviVerb 480 (ParameterSnapshot.h pattern).
- Preset re-selection (ported 2026-12-14, corrected pattern from
  ReviDrum V v1.2.2 / shared template): the preset trigger is a
  plain button (PresetMenuButton -> openPresetMenu(), the editor's
  own PopupMenu) plus the processor's requestPresetReapply(), so
  choosing the currently displayed preset again re-applies it.
  A ComboBox showPopup() override must NOT be used (it latches
  the menu open-once).

## 5. Presets (applied only on selection)
The original five (v1.0, indices 0-4):
- Init: the defaults above (resets ALL parameters, including Mix /
  Output)
- Vocal Plate: Decay 2.4 s / Pre-Delay 35 ms / Damping 9 kHz
- Snare Plate: Decay 1.4 s / Pre-Delay 5 ms / Damping 12 kHz
- Long Plate: Decay 4.5 s / Pre-Delay 50 ms / Damping 6 kHz
- Dark Vintage: Decay 2.8 s / High Cut 8 kHz / Damping 4 kHz

Five more added 2026-12-04 in v1.1 (user-approved, indices 5-9,
appended so the original indices never move; 10 presets total):
- Short Plate: Decay 0.8 s / Pre-Delay 8 ms / Damping 12 kHz /
  Low Cut 120 Hz
- Bright Air: Decay 1.8 s / Pre-Delay 25 ms / Damping 14 kHz /
  High Cut 20 kHz
- Warm Vocal: Decay 3.0 s / Pre-Delay 40 ms / Damping 6 kHz /
  High Cut 10 kHz / Bass Decay 1.2 x
- Huge Plate: Decay 6.0 s / Pre-Delay 60 ms / Damping 5 kHz /
  Bass Decay 1.3 x
- Lo-Fi Plate: Decay 2.0 s / Pre-Delay 15 ms / Damping 3 kHz /
  Low Cut 200 Hz / High Cut 6 kHz / Width 70 %

Like the original non-Init presets, the new ones set ONLY their
listed parameters; unlisted parameters keep their current values,
and Mix / Output are never touched (Init is the only full reset).

## 6. GUI
- Title: "ReviVerb 140" only (no developer name in the GUI)
- Layout: large Decay knob on the upper row; Pre-Delay / Damping /
  Bass Decay / Low Cut / High Cut on the lower row; Mix / Output / Width
  and ON/OFF on the right
- Version label: small, bottom-right, from the project version definition
- Size (proposed): about 640 x 360 px. Verify before delivery that no
  knob row or label overflows the window.

## 7. Confirmed decisions (2026-12-02)
1. Name was Simple Plate at the v1.0 confirmation; renamed to
   ReviVerb 140 on 2026-12-03 (see the rename note at the top).
2. Modulation has no knob; internal amount stays minimal.
3. No Freeze and no Size in v1.0.
4. Presets are the five listed above.

## 8. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- Mac build on GitHub Actions; if the arm64 runner fails to start, switch
  to macos-15-intel instead of re-queueing the same runner.
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user (load, sound, Decay/Damping behaviour, ON/OFF
  click check) is still required after delivery; do not call the plugin
  finished before that confirmation.

## Pending changes - all applied in v1.1.0 source (2026-12-03)
- Mix default 30 % -> 100 %: APPLIED (see section 4). Recorded
  2026-12-02; the user uses reverbs on sends, not inserts.
- Common reverb fix (recorded 2026-12-03 from the Retro Verb 224 DAW
  report): APPLIED - Pre-Delay dual-tap crossfade, other parameters'
  smoothing lengthened to 120 ms, preset-change wet fade 50 ms out /
  50 ms in (see section 3).
- User presets + A/B comparison: APPLIED (see section 4b).
- Factory presets 5 -> 10: APPLIED in v1.1.0 source on 2026-12-04
  (user approved all five additions; see section 5).
- Preset re-selection fix: APPLIED 2026-12-14 (see section 4b).
- v1.1.0 build instructed by the user on 2026-12-14.
