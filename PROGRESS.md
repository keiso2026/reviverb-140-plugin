# ReviVerb 140 - progress notes

- 2026-12-02: v1.0.0 project created at ~/workspace/vst-simple-plate/
  - Vendor keiso, manufacturer Keis, plugin code SPlt, bundle ID com.keiso.simpleplate, JUCE 8.0.10
  - Spec confirmed by user the same day; spec kept in SPEC.md.
  - DSP: Dattorro-type plate (original implementation from J. Dattorro, "Effect Design, Part 1: Reverberator and Other Filters", JAES 45(9), 1997; citation in Source/DattorroPlate.h and README). Parameters, presets, GUI per SPEC.md.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project()) and in the workflow configure step; runner macos-15-intel; workflow .github/workflows/build-mac.yml with a strict vtool minos check (FAILS if a value is empty/unparseable; parses LC_BUILD_VERSION "minos" and LC_VERSION_MIN_MACOSX "version"; Intel limit 10.13, arm64 limit 11.0), artifact name SimplePlate-macOS.
  - README carries a generic trademark disclaimer (original work inspired by a vintage plate reverb; not affiliated with or endorsed by any maker) and no VST logo is used anywhere.
- 2026-12-02: LICENSE election recorded - the user chose **AGPLv3 for ALL his plugin repositories**, including Simple Plate (this resolves the earlier "pending" note).
  - The full official AGPL-3.0 text was added verbatim (unmodified) as LICENSE at the project root.
  - README's Licence section now states: the project is licensed under AGPL-3.0; it uses JUCE 8 under its AGPLv3 open-source licence; the corresponding source is this repository.
  - Note for the other plugin repos (TrialGain / TrialSynth / Simple Exciter / Simple Haas / Simple FM Synth / Simple Additive Synth): the same AGPLv3 election applies to them per the user's decision, but adding LICENSE files there is outside this task.
- 2026-12-02: Local Linux build completed and verified.
  - `cmake --build build` (Release, tests ON in cache) succeeded with no
    errors: VST3 ("Simple Plate.vst3", .so 4.9 MB), Standalone
    ("Simple Plate", 5.6 MB) and the SimplePlateTest harness all built.
    This is a code check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0): ALL
    11 checks PASSED. Measured -60 dB tail times (from peak window RMS):
    Decay 0.5 s -> 1.10 s, Decay 2.0 s -> 2.10 s, Decay 4.0 s -> 3.85 s
    (monotonic with Decay; the 0.5 s setting measures long because the
    test measures from the peak 50 ms window RMS while the plate is
    still building density - sanity range, not a lab RT60 measurement).
    Wet peak 0.021 at all settings (bounded, no runaway feedback), all
    samples finite (no NaN/inf). Bypass: peak 1.000, tail 0.05 s
    (dry impulse at unity, no reverb tail).
  - Stereo decorrelation: the original test used an absolute diff-RMS
    threshold (0.001 over the whole 10 s render, mostly silence) and
    failed at 0.0006. A direct measurement of DattorroPlate over the
    tail region gives L/R correlation = -0.000 and diff RMS = 1.41 x
    channel RMS - exactly the value for uncorrelated equal-power
    channels, so the DSP was correct and the test threshold was
    mis-calibrated. Test/TestMain.cpp now judges decorrelation
    relatively (diff RMS > 0.5 x output RMS; measured ratio 1.41).
    No plugin DSP code was changed.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 640x360, padding 16 -> content 608x328, y 16..344):
    title 30 + gap 6 + preset row 28 + gap 10 + row A 150 + gap 6 +
    row B 98 = 328 exactly. Row A: Decay column 200 + gap 12 +
    3 x 132 = 608 exactly. Row B: 5 x 121 = 605 <= 608. Rotary areas
    fit their text boxes (row A 130-20=110 high, row B 80-16=64 high,
    both below the column widths). Version label sits at y 344..358,
    below the content area (ends 344), so it cannot overlap a knob.
    No overflow found.
  - Workflow .github/workflows/build-mac.yml parses as YAML
    (runner macos-15-intel) and contains the strict vtool step:
    empty/unparseable minos sets fail=1, no binaries found sets
    fail=1, limits Intel 10.13 / arm64 11.0, step exits with $fail.
    Deployment target 10.13 confirmed in both CMakeLists.txt
    (before project()) and the workflow configure step.
- GitHub upload set for the new repo keiso2026/simple-plate-plugin
  (repo path = local path below; everything else, including build/,
  configure.log, build.log and build-test.log, is excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/DattorroPlate.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: PENDING - ready for browser upload.
  The GitHub connector reports not_connected (checked 2026-12-02 via
  /opt/hatch/bin/github status), so the repo creation, file upload and
  Mac build must go through the signed-in browser route by the parent
  agent, as with the previous plugins. Local verification above is
  complete; do not treat the Mac build as done.
- DAW check by user: not yet.
- 2026-12-02: GitHub repo keiso2026/simple-plate-plugin (Public) created via signed-in browser; all 13 files at correct paths (LICENSE included). Mac build Run #1 (macos-15-intel) SUCCESS, 22:56-23:05 JST. Artifact SimplePlate-macOS 12.1 MB contains VST3 and AU. vtool minos verified with real values: VST3 / AU / Standalone all Intel 10.13 / arm64 11.0.
- DAW check by user: not yet.
- 2026-12-02: Pending change recorded: Mix default 30 % -> 100 % in a later revision (user uses reverbs on sends). No rebuild for this alone.

- 2026-12-03: PENDING common reverb fix (reported on Retro Verb 224,
  user decision: no rebuild for this alone; apply at the next build).
  Moving a parameter quickly (esp. Pre-Delay) produces a brief
  smeared / pitchy artefact. At the next build: (1) Pre-Delay uses a
  dual-tap crossfade (80-100 ms, taps static, fade starts when the
  change exceeds ~1-2 ms) instead of smoothing the delay time;
  (2) other parameters' smoothing lengthened to 100-150 ms;
  (3) Program change gets a short wet fade (50-100 ms).
  Full details in ~/workspace/vst-retro-verb-224/PROGRESS.md.

- 2026-12-03: v1.1.0 implemented in SOURCE ONLY (not pushed to GitHub,
  no Mac build run; both wait for the user's separate instruction).
  - User presets (standard keiso spec, same design as Retro Verb 480):
    new Source/ParameterSnapshot.h - snapshot = all parameters except
    the preset selector; JSON files in the user application data
    folder under keiso/Simple Plate/User Presets (one file per
    preset, persists across DAW restarts, no file IO on the audio
    thread). The editor's preset ComboBox is now managed manually
    (the ComboBoxAttachment is gone): factory presets 1-5, then a
    separator and "User: <name>" items, then a separator and
    "Save User Preset..." / "Delete User Preset" actions. Save flow
    asks for a name and confirms before overwriting a different
    existing preset; delete asks for confirmation.
  - A/B comparison: processor holds two snapshots; switching slots
    auto-keeps the current edits in the outgoing slot, an
    uninitialised incoming slot starts as a copy of the current
    settings. A/B buttons added in the preset row; the active slot is
    lit. Slots + active side are stored in the DAW state as an
    "ABState" child of the APVTS tree (JSON strings); a v1.0.0 state
    without that child loads with empty slots (verified by test).
  - Mix default 30 % -> 100 % (user uses sends). Init preset follows
    (resets Mix to 100 %). DAW-saved settings are unaffected.
  - Common reverb fix (from the 2026-12-03 Retro Verb 224 memo)
    applied: (1) Pre-Delay dual-tap crossfade - delay time is never
    smoothed; a target change > ~1.5 ms crossfades old/new static
    taps over 90 ms (same code pattern as Retro Verb 480);
    (2) Decay / Damping / Bass Decay / Low Cut / High Cut smoothing
    lengthened to 120 ms (Mix / Output / Width keep 20 ms, bypass
    40 ms, as on the 480); (3) preset changes (factory and user) dip
    the wet signal 50 ms out / 50 ms in.
  - Version bumped to 1.1.0 in CMakeLists (project VERSION, test app
    VERSION and its JucePlugin_VersionString); the GUI label takes it
    from ProjectInfo as before. No hard-coded version strings in
    Source (the only "1.0.0" mentions left are comments about the
    v1.0.0 state format). "1.1.0" confirmed present in the built
    Standalone and test binaries via strings.
  - GUI layout re-verified arithmetically (window unchanged
    640x360, padding 16 -> content 608x328): preset row is now
    Preset label 56 + gap 6 + combo 200 + gap 8 + A 26 + gap 4 +
    B 26 + slack 206 + ON toggle 76 = 608 exactly. Rows A and B are
    unchanged (Decay 200 + gap 12 + 3x132 = 608; 5x121 = 605 <= 608;
    vertical 30+6+28+10+150+6+98 = 328). Version label still in the
    bottom strip (y 344..358). No overflow.
  - Local Linux build (Release, tests ON): SUCCESS, exit 0 - VST3
    (.so 5.2 MB), Standalone (5.9 MB) and SimplePlateTest all built.
    Build notes: the version bump regenerated JuceHeader, so this was
    a full rebuild; it needs the extracted X11 dev headers via
    CPATH/LIBRARY_PATH (~/workspace/x11-headers) in this environment,
    and -j1 (parallel -j2 got cc1plus OOM-killed on the big JUCE
    unity files).
  - DSP test suite: ALL 23 checks PASSED (exit 0). The original 11
    checks are unchanged with unchanged thresholds and produced the
    identical numbers as v1.0.0 (peak 0.021 at Decay 0.5/2.0/4.0 s,
    tails 1.10 / 2.10 / 3.85 s, bypass peak 1.000 / tail 0.05 s,
    diff/out ratio 1.41) - static sound is unchanged. 12 new v1.1
    checks added, all PASS: Mix default = 100.0 %; A/B switch to B,
    back to A restores Decay 3.50, back to B restores Decay 1.20;
    A/B slots + active side survive a getState/setState round-trip
    (slot A Decay 3.5 intact); a v1.0.0-format state (plain APVTS
    tree, no ABState child) loads Decay 4.20 with both slots
    uninitialised; user preset save/list/load/delete round-trip
    against a TEMP folder (via a test-only directory override in
    ParameterSnapshot.h; the real preset folder is untouched) -
    saved Decay 2.70 / Damping 5000 restored exactly.
  - Test setup adjustments: NONE to the original 11 checks (they set
    Mix and Pre-Delay explicitly, so the Mix default change did not
    affect them). The new checks are additive only.
  - Docs updated: SPEC.md (v1.1 spec: section 3 DSP notes, section
    4b user presets + A/B, Mix default, pending-change section now
    marked applied), README.md (Mix default, preset wet fade note,
    user preset + A/B sections, project layout, v1.1.0 changelog).
    LICENSE untouched.
  - DAW check by user: not yet (needs the Mac build first).

- 2026-12-03: Product renamed "Simple Plate" -> "ReviVerb 140"
  (SOURCE ONLY - GitHub upload / Mac build NOT done; they remain for
  a later, separately instructed build). The user extended the
  ReviVerb series rename (Retro Verb -> ReviVerb, done for RM / 224 /
  QR / 480) to this plugin. Version stays 1.1.0 - the rename folds
  into the unbuilt v1.1.0.
  - Changed: CMakeLists PRODUCT_NAME -> "ReviVerb 140" (built
    bundles are now "ReviVerb 140.vst3" / "ReviVerb 140.component",
    standalone app "ReviVerb 140"); the test target's
    JucePlugin_Name and the test-option description follow the new
    name (test harness only); GUI title label -> "ReviVerb 140";
    user preset folder userApplicationDataDirectory / keiso /
    "ReviVerb 140" / "User Presets" (ParameterSnapshot.h
    getUserPresetDirectory); SPEC.md and README.md now use the new
    name throughout, including the install paths and xattr examples
    (README history section records the rename; SPEC carries a
    rename note); source comments updated; this file's header
    updated (the historical entries above keep the old name as the
    record of v1.0.0 / v1.1.0 at the time).
  - No migration from the old preset folder: v1.1.0 was never built
    or released, so no user presets exist under
    keiso/Simple Plate/User Presets.
  - Deliberately UNCHANGED: plugin code SPlt, manufacturer code
    Keis, bundle ID com.keiso.simpleplate (DAW recognition
    preserved), parameter IDs, plugin state / A/B state format, the
    user-preset file format string "SimplePlateUserPreset" (never
    shown to the user; loadUserPreset does not check it, so preset
    files stay interchangeable), C++ class names
    (SimplePlateAudioProcessor etc.), the "simpleplate" namespace,
    CMake project/target names (SimplePlate / SimplePlateTest -
    internal identifiers only), source file names, the GitHub
    repository name simple-plate-plugin, the workflow artifact name
    SimplePlate-macOS, DSP behaviour and all parameter defaults
    (Mix stays 100 %).
  - Verification: local Linux build succeeded (exit 0; VST3
    "ReviVerb 140.vst3", Standalone "ReviVerb 140" and
    SimplePlateTest all built; generated JuceHeader.h
    ProjectInfo::projectName is "ReviVerb 140", versionString
    still "1.1.0"; the old-name artefacts still in build/ are stale
    outputs of earlier builds, not produced by this one). DSP test
    suite: ALL 23 checks PASSED, thresholds unchanged, numbers
    identical to before the rename (peak 0.021, tails 1.10 / 2.10 /
    3.85 s, bypass 1.000 / 0.05 s, diff/out 1.41, Mix default
    100.0 %, A/B round-trip Decay 3.50 <-> 1.20, v1.0.0 state loads
    Decay 4.20 with empty slots, user preset round-trip Decay 2.70 /
    Damping 5000 - the round-trip now runs against a temp
    "ReviVerb 140/User Presets" folder via the test override).
    GUI title fit: the title label spans the full 608 px content
    width (centred, 20 pt bold); "ReviVerb 140" is 12 characters,
    exactly the same count as "Simple Plate", so the rendered width
    (~160 px) is unchanged in practice - no overflow or truncation,
    layout arithmetic otherwise identical. Grep of the tree
    (excluding build/ and logs): no user-visible "Simple Plate"
    remains - the only hits are this rename record, the rename
    notes in SPEC.md / README.md, and the historical entries above.

## Pending - at next build (noted 2026-12-03)
- Rename the GitHub repository simple-plate-plugin -> reviverb-140-plugin
  at the time of the next Mac build (user instruction relayed from the
  ReviVerb RM chat, 2026-12-03; same treatment as RM, whose repo was
  renamed retro-verb-rm-plugin -> reviverb-rm-plugin). Do NOT rename now.
  GitHub redirects the old URL automatically.

## 2026-12-03 - A -> B copy button added (folds into unbuilt v1.1.0)
- User instruction relayed from the ReviVerb 480 chat: every plugin
  with A/B comparison gets the same A -> B copy button as ReviVerb
  480's v1.2.0. Source + local tests only; no GitHub upload, no Mac
  build. Version stays 1.1.0.
- Implementation (mirrors 480 exactly):
  - Processor: new SimplePlateAudioProcessor::copyABSlotAToB()
    (Source/PluginProcessor.h/.cpp, right after setActiveABSlot).
    Slot-only operation: never applies a snapshot, never switches the
    active slot, never touches the live parameters. If A is active,
    A's stored snapshot is first refreshed from the live settings
    (same capture as switching away from A); the same refresh seeds
    A when neither slot has been used yet. If B is active and A is
    initialised, A's STORED snapshot is the source (live settings
    belong to B and are not captured into A). The copied B is
    initialised and persists via the existing ABState state tree.
  - Editor: abCopyButton declared between abButtonA and abButtonB
    (PluginEditor.h); text is the right-arrow glyph (fromUTF8),
    title/tooltip
    "Copy A to B", same dark button colour as 480; onClick calls
    copyABSlotAToB() + updateABButtons().
  - Layout (preset row, y 52..80, content width 608): Preset label
    56 + gap 6 + combo 200 + gap 8 + A 26 + gap 4 + copy 22 + gap 4
    + B 26 = 352 from the left, ON toggle 76 on the right; total
    428 <= 608, slack 180. The row previously had 206 px of slack,
    so the button (22 + 4 gap = 26 px) fits without shrinking any
    other element. All other rows unchanged; total height still 360.
- Verification: local Linux build succeeded (exit 0, -j1 with
  CPATH/LIBRARY_PATH -> ~/workspace/x11-headers). DSP test suite:
  ALL 32 checks PASSED (was 23; +9 new copy checks, existing
  thresholds unchanged and measured values identical: peak 0.021,
  tails 1.10 / 2.10 / 3.85 s, bypass 1.000 / 0.05 s, diff/out 1.41,
  Mix default 100.0 %). New checks: copy with A active stores the
  edited values in B (Decay 1.80 / Mix 55) and switching to B
  restores them; copy keeps active slot + live values in all cases;
  copy from the uninitialised state seeds both slots (Decay 2.70);
  copy with B active copies A's stored snapshot (Decay 3.50) without
  touching the live B edit (1.20); copied B survives a state
  save/load round-trip (Decay 2.20, active side preserved).
- SPEC.md section 4b and README.md (A/B section + v1.1.0 change
  history) updated with the copy button description.

## 2026-12-04 - Five factory presets added (folds into unbuilt v1.1.0)

- User approved all five proposed additions in the main chat on
  2026-12-04 ("add all five"). Source + local tests only; no GitHub
  upload, no Mac build. Version stays 1.1.0.
- Factory presets are now 10. The five new ones are APPENDED at
  indices 5-9 of the "preset" choice parameter, so the original five
  keep indices 0-4 and their exact values (state compatibility:
  A/B snapshots and user presets store parameter VALUES, never the
  factory index - the preset selector is excluded from snapshots -
  and the choice parameter's stored normalised value for indices
  0-4 shifts only because the item count grew, which is exactly why
  presets are never applied on state load, the existing lastPreset
  pattern).
- Design check: the existing non-Init presets set ONLY their listed
  parameters (Init is the only full reset). The new presets follow
  the same pattern - Mix / Output untouched, unlisted parameters
  keep their current values.
- Full applied parameter sets (values not listed keep whatever they
  were; shown here as the resulting state when applied from the
  Init defaults):
  - 5 Short Plate: Decay 0.8 s, Pre-Delay 8 ms, Damping 12 kHz,
    Low Cut 120 Hz (High Cut 18 kHz, Bass Decay 1.0 x, Width 100 %
    unchanged)
  - 6 Bright Air: Decay 1.8 s, Pre-Delay 25 ms, Damping 14 kHz,
    High Cut 20 kHz (Low Cut 80 Hz, Bass Decay 1.0 x, Width 100 %
    unchanged)
  - 7 Warm Vocal: Decay 3.0 s, Pre-Delay 40 ms, Damping 6 kHz,
    High Cut 10 kHz, Bass Decay 1.2 x (Low Cut 80 Hz, Width 100 %
    unchanged)
  - 8 Huge Plate: Decay 6.0 s, Pre-Delay 60 ms, Damping 5 kHz,
    Bass Decay 1.3 x (Low Cut 80 Hz, High Cut 18 kHz, Width 100 %
    unchanged)
  - 9 Lo-Fi Plate: Decay 2.0 s, Pre-Delay 15 ms, Damping 3 kHz,
    Low Cut 200 Hz, High Cut 6 kHz, Width 70 % (Bass Decay 1.0 x
    unchanged)
- Changes: PluginProcessor.cpp (choice StringArray + switch cases
  5-9 in applyPresetIfChanged), PluginProcessor.h (preset comment),
  PluginEditor.cpp (factoryPresetNames now 10 entries; the preset
  menu rebuilds from this list, IDs 1..10), Test/TestMain.cpp
  (+13 checks).
- Verification: local Linux build succeeded (exit 0, -j1 with
  CPATH/LIBRARY_PATH -> ~/workspace/x11-headers). DSP test suite:
  ALL 46 checks PASSED (33 pre-existing + 13 new; note the earlier
  "32" figure in this file was a miscount - the suite printed 33
  PASS lines before this change too). Existing thresholds unchanged
  and measured values identical to the pre-change run: peak 0.021,
  tails 1.10 / 2.10 / 3.85 s, bypass 1.000 / 0.05 s, diff/out 1.41,
  Mix default 100.0 %. New checks: preset count is 10; names and
  order (original five first); snapshots exclude the preset
  selector; each of the 9 non-Init presets applies its exact values
  from an Init start with Mix 55 % / Output -6 dB deliberately
  dirtied and surviving (proves Mix / Output untouched and unlisted
  parameters unchanged); Init still resets everything including
  Mix / Output.
- SPEC.md section 5 and README.md (parameter table, preset table,
  v1.1.0 change history) updated to 10 presets.

## 2026-12-10 - Pending for next update: preset re-selection fix

- User decision (2026-12-10): port the preset re-selection fix
  (corrected pattern in ReviDrum V v1.2.2) into this plugin as part of its
  NEXT update. Do NOT rebuild or release for this fix alone.
- Defect: re-selecting the currently displayed preset does
  nothing - the ComboBox suppresses the change notification
  when the selected id is unchanged, and the processor's
  preset-apply poll skips unchanged selector values - so after
  tweaking knobs there is no way to re-apply the shown preset.
- Fix pattern (CORRECTED 2026-12-10): editor-side plain
  button trigger (PresetMenuButton -> openPresetMenu() showing
  the editor's own PopupMenu) plus processor-side
  requestPresetReapply() honoured by the apply poll, as
  implemented in ReviDrum V v1.2.2 and now in the shared
  template (~/workspace/vst-template/, see TEMPLATE-NOTES.md).
  Do NOT use the earlier v1.2.1 PresetComboBox showPopup()
  override: it latches JUCE ComboBox's private menuActive
  flag, so the menu opens only once (user-reported in DAW).
- Registration only: no source changes, no version bump.

## Pending for next update (recorded 2026-12-11, user request)
- README install section: Automator folder-action explanation added
  locally (auto-remove quarantine on copy into VST3/Components).
  Include README.md in the next GitHub upload/build; no standalone
  rebuild or upload for this alone.


## 元ネタ固有名詞のぼかし（保留・2026-12-13）

- 次回のソース修正・ビルド・GitHub反映のタイミングで、README.md / SPEC.md / PROGRESS.md / ソース・テスト内コメントに残る元ネタ固有名詞（Dattorro型・論文引用は学術用語として残す）を、一般的な表現へぼかすか削除する（ユーザー指示 2026-12-13）。この作業だけのための単独アップロード・単独ビルドはしない。
- 型番だけの表記（オペアンプ型番、テープ型番など）はそのままでよい。ハース効果・Dattorro型のような学術・一般用語も残す。
- 免責文でメーカー名を挙げる形も対象。製品名・プラグインコード・バンドルID・パラメーターID・保存形式は変えない。

## 2026-12-14 - v1.1.0 build instructed; pending folds applied, local verification done

- User instructed the build ("build it") on 2026-12-14. The pending
  folds whose trigger is this build/upload were applied first:
  - A -> B copy button label is ASCII ">" at 28 px wide (was the
    U+2192 arrow glyph at 22 px; it rendered as "..." in Studio
    One). Preset row re-verified: 56+6+200+8+26+4+28+4+26+76 =
    434 <= 608 content width, slack 174, window still 640x360.
  - Preset re-selection fix ported (corrected v1.2.2 button
    pattern): editor trigger is now a plain PresetMenuButton ->
    openPresetMenu() showing the editor's own PopupMenu (factory
    presets, "User: <name>" items, Save / Delete actions
    preserved), plus processor requestPresetReapply() honoured
    by the apply poll. No ComboBox showPopup() override anywhere.
  - Trademark cleanup of all public text (README / SPEC /
    PROGRESS / CMakeLists description / source and test
    comments): the original hardware's maker/product name is no
    longer named anywhere in the upload set; the model is
    described generically as a vintage plate reverb, and the
    disclaimer was reworded generically. Dattorro topology and
    paper citation kept (academic term). Grep of the whole
    upload set for the maker name: zero hits.
  - README verified: Automator folder-action section present,
    install steps 1-5 with copy-paste xattr commands carrying
    the real "ReviVerb 140.vst3" / "ReviVerb 140.component"
    paths, AGPLv3 licence section and LICENSE file present.
  - UI capture tool added (Tools/CaptureMain.cpp, opt-in CMake
    option, same as the shared template).
- Local Linux build succeeded (Release, -j1, CPATH/LIBRARY_PATH
  -> ~/workspace/x11-headers): VST3 "ReviVerb 140.vst3",
  Standalone, test harness and capture tool all built.
- Test suite: ALL 54 checks PASSED (46 pre-existing with
  thresholds unchanged and measured values identical - peak
  0.021, tails 1.10 / 2.10 / 3.85 s, bypass 1.000 / 0.05 s,
  diff/out 1.41 - plus 8 new editor-sequence checks driving
  the actual editor/menu path headlessly: menu opens, selecting
  a preset applies it, menu opens again after selecting,
  re-selecting the shown preset restores its value after an
  edit, closing the menu without selecting changes nothing,
  A/B buttons found, and A/B edits survive switching away and
  back through the actual buttons).
- UI capture rendered to ui-capture.png (1280x720, 2x) and
  inspected: preset button, A / ">" / B buttons and ON toggle
  all fit with no overflow, overlap or clipped labels; version
  label v1.1.0 bottom-right.
- Remaining in this build session: GitHub upload via the
  signed-in browser route, repository rename
  simple-plate-plugin -> reviverb-140-plugin, Mac build on
  Actions (macos-15-intel), artifact + vtool minos
  verification, then the build result entry here.
