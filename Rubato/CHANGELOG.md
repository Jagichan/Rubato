# Rubato v2.0.0 — Change Log & Documentation Tracker

## v2.0.0 Highlights

### Version & Metadata
* Bumped `version.h`, `Rubato.rc` (`FILEVERSION`/`PRODUCTVERSION` `2.0.0.0`), and `README.md` to **`v2.0.0`**.

### Inspector Expression Editing Suite (`inspector.h`, `main.cpp`)
* **Note Overlay Behind the Inspector:** Displays faint horizontal note bars (scaled across the track's key range) directly behind the curve canvas so *meends*, scoops, and breath dips line up accurately to exact note start/end ticks.
* **`Ctrl+Click` to Start New Curve:** When no segment is actively being edited, plain clicks on empty canvas never drop stray points—use **`Ctrl+Click`** to start a new curve (then plain clicks continue it until `Esc` or right-click end).
* **Rectangular Marquee Selection, Copy/Paste & Smooth:** Drag across empty canvas when idle to draw a selection rectangle capturing any points inside it; use **`Ctrl+C` / `Ctrl+V`** (or right-click) to copy/paste into any bar with fresh `seg` IDs, **`Delete`** to remove selected points, or **Smooth segment** (cosine ease).
* **Freehand Pencil Draw (`Alt + drag`):** Hold `Alt` and drag across the Inspector canvas to sketch a continuous expression curve; auto-simplifies dense points into clean editable handles (RDP-style tolerance) on release as its own independent segment.

---

# Rubato v1.9.0 — Change Log & Documentation Tracker

## v1.9.0 Highlights

### Expandable Inspector Lane & Interactive Graphical Curve Editor (`inspector.h`, `fx/fx_overrides.h`, `main.cpp`)
* **Collapsible Lower Inspector Pane (`RubatoInspectorPane`):** Starts **collapsed** (`26 px` bar) with a quick **`▲`/`▼`** toggle button that expands/collapses back to the **last height the user resized it to** (draggable horizontal splitter, `110–600 px`, saved in `Rubato.ini`).
* **Before / After Diff Overlay (`Diff`):** Displays original (dashed grey) vs. processed (lane color) curves with `AlphaBlend` delta shading across `PITCH`, `EXP (CC11)`, `MOD (CC1)`, `BREATH (CC2)`, `VOL (CC7)`, `VEL`, and `INT %`.
* **Non-Destructive Mouse-Editable Control Points:** Click empty canvas to add points, drag to move (`Shift` snaps to center), right-click for `Delete point` / `Linear ramp` / `Step / hold` / `Clear active lane`, or press `Delete` to remove the selected point.
* **Per-Bar `Intensity %` Curve (`INT %`):** Scales expressive FX depth per bar inside `ApplyChainWithIntensityCurve`, replacing the flat whole-track scalar when curve points exist.
* **Non-Destructive Export vs. Apply:** **Export MIDI** exports the full preview (effects + curve overrides) *without* baking or clearing; only **Apply All FXs** makes them permanent and clears overrides.
* **`.rpj` Persistence:** Saves/loads edited points via backward-compatible `ovr=<track>;<lane>;<tick>;<value>;<mode>` lines.

### Portable `Rubato.ini` & Modularity (`settings.h`, `favorites.h`, `fx/fx_overrides.h`)
* Added portable **`Rubato.ini`** next to `Rubato.exe` for Favorites, Recent files, and Inspector preferences (with one-time migration from `HKCU\Software\Rubato` and `%APPDATA%\Rubato\Rubato.ini` fallback if read-only).
* Modularized non-destructive curve overrides into platform-independent `Rubato/fx/fx_overrides.h` and the Inspector UI into `Rubato/inspector.h`.

### Undo / Redo Expansion (`main.cpp`)
* Expanded `MAX_UNDO_STEPS` from `10` → **`100`**, capturing and restoring graphical curve `overrides` on every point add/move/delete/mode-change/clear.

---

# Rubato v1.8.0 — Change Log & Documentation Tracker

## v1.8.0 Highlights

### Wind Instrument Organic Fluctuations (`midi_fx.h`, `main.cpp`)
* **`HumanControllersFx`:** Replaced constant-rate pure sine vibrato with continuous phase-integrated evolving vibrato (per-note rate/depth personality, slow organic rate & depth modulation, asymmetrical onset/release envelope, subtle 2nd-harmonic waveform asymmetry), added multi-rate embouchure micro-drift (`ppq/2` layered with `ppq*3`), added subtle air-pressure-coupled pitch lift on sustained notes, and lowered active-note pitch-bend quantization threshold (`14` → `4`) so delicate 2–8c fluctuations are emitted smoothly.
* **`BreathFx`:** Added a medium-rate diaphragm ripple noise layer (`ppq/4`) alongside slow drift (`ppq*2`) and fast turbulence (`ppq/8`), added per-note attack/chiff/swell-shape randomization and slight per-note gain variation so repeated notes never share identical robotic envelopes, and added subtle breath micro-tremolo on sustained notes (`>= 350 ms`).
* **Wind / Reed / Ethnic Presets:** Tuned drift, vibrato, and turbulence defaults on Western and Indian wind/reed presets (`Bansuri`, `Flute`, `Alto/Baritone Sax`, `Clarinet`, `English horn`, `Oboe`, `Nadaswaram`) while keeping studio/soft presets restrained.
* **Bansuri Calibration (50 Raga MIDIs):** Measured `D:\Rubato\sampleIndian\LIB\Clips\Bansuri\Ragas` — CC11 carries all dynamics (0–105, avg 47.0, 0 CC2 events), velocity stays flat (~80), and continuous pitch bend (`|PB|` avg 86.5c, ±200c range) carries ornaments (`< 85 ms` grace notes avg 0.78%). Updated the 3 Bansuri presets with `gapDip=90`, `floor=98–100`, `velArc=0–4`, `glide=68–72`, and leaner `mod=34–38`.
* **New Western Flute Style Presets (7):** Added alphabetically under `Wind - flutes and pipes`: `Flute - Blues (bent & gritty)`, `Flute - Classical (orchestral pure)`, `Flute - Country (warm fiddle-like)`, `Flute - Folk / Celtic (cuts, dry)`, `Flute - Jazz (swung & scoops)`, `Flute - Pop (clean studio hook)`, and `Flute - Rock (driving & bright)`.
* **Cross-Instrument Ethnic Calibration:** Scanned `Bansuri High/Sharp`, `Nadaswaram`, `Shehnai`, `Surnaii`, `Sarod`, `Sitar`, `Surbahar`, `Veena`, `Aahs`, `Sargam`, and `Swarmandal` in `D:\Rubato\sampleIndian\LIB\Clips\`. Refined `Nadaswaram` and `Shehnai` presets (`gapMs=65`, `gapDip=84–88`, `velArc=12–16`, `mod=52–58` for wide reed velocity & `0–116` CC11 breath drops) and trimmed `Sitar` `mod` (`40–45 → 24–26`) to reflect its sparse CC1 vs `Veena` (`683` CC1 events/clip).
* **New Ethnic Presets (`Surbahar`, `Surnaii`, staged for next version):** Added `Surbahar - deep bass meend` (plucked bass *meend* with zero CC11, no added grace notes, and sparse CC1) and `Surnaii - folk reed & gamaka` (active CC11/CC2 breath expression, 38 ms *kan-swar* phrase-start ornaments, moderate CC1, and wind *meend*) under `Ethnic`, guarded by `#if defined(RUBATO_ENABLE_NEXT_ETHNIC_PRESETS)` (commented out in `version.h`).

### Per-Track A/B Bypass (`main.cpp`)
* Added an **`A/B`** column (column 7, right after `FX`) on every track strip: **`B`** (green) = processed with FX, **`A`** (orange) = bypassed to original raw track, **`--`** (grey) = no active FX on track.
* Works live during playback, persists in `.rpj` project files (backward-compatible 8th field on `track=` lines), and is preserved in Undo/Redo snapshots. Global `Bypass FX` remains available.

### Redo Support (`Ctrl+Y`) (`main.cpp`)
* Added a 10-step `redo` stack mirroring `undo` (cleared on new edit, MIDI open, or project load).
* Added **`ID_REDO`**, **Edit > Redo (`Ctrl+Y`)**, `Ctrl+Y` accelerator, and unified `CaptureSnapshot()` / `ApplySnapshot()` helpers for Apply, Delete track, Korg channel move, and Loop seam fix.

### Housekeeping
* Updated `README.md` and `CHANGELOG.md` to `v1.8.0`.
* Moved stray backup files (`midi_fx (2).h`, `Rubato_v1.7.0*.zip`) into `_archive\`.

---

# Rubato v1.7.0 — Change Log & Documentation Tracker

This file tracks all DSP engine upgrades, new effects, preset revisions, and UI additions made in v1.7.0 so the User Guide (`Rubato_User_Guide_v1.7.0.pdf`) can be updated cleanly once all features are finalized.

---

## 1. Core DSP & Expression Engine (`midi_fx.h`)

### Split-Boundary Pre-Exit *Meend* (`HumanControllersFx`)
* Measured against real human Indian classical MIDI recordings (`bansuri_human.mid`, `bansuri_human_1.mid`, `nadaswaram.mid`, `sarod_human.mid`).
* **Winds & Bowed Strings (`glide >= 35`, `fall > 0`, `mode = 1` or `2`):** Automatically splits connected *meend* slides across the actual transition boundary `min(prev.msE, next.msS)` — outgoing note glides ~55% toward the target pitch and incoming note finishes the remaining ~45% onto `0c`.
* **Plucked Fretless Strings (`Sitar`, `Sarod`, `Veena`, `glide >= 45`, `fall = 0`, `mode = 1` or `2`):** Now enables **full split-boundary entry + exit *meend*** (widened `240 ms` gap / `130 ms` min note to match real Veena/Sitar phrasing) **plus mid-note lateral string-pull *gamaka / andolan* arches** (`+85` to `+155c` smooth sinusoidal pull-and-release on sustained notes $\ge 360\text{ ms}$).
* **Note-On Pitch Bend Sync & `OptimizeFx` Protection:** Exact `NoteOn` ticks are sampled so pitch scoops/meends fire immediately before `NoteOn`, and `Controller Auto-Optimizer` always preserves Pitch Bend events within `±2` ticks of any `NoteOn`.

### Upgraded `Strum / Guitar Accompaniment` (`StrumFx`)
* Expanded from 6 to **10 parameters** (backward-compatible defaults for older `.rps` / `.rpj` files):
  * `Spread (ms/note)`, `Direction 1/2/3`, `Chord window (ms)`, `Velocity taper %`, `Random (ms)`, `Seed (0=auto)`
  * **NEW `Pattern 0-6`:**
    * `0` = Single strum only
    * `1` = Folk / Pop Strum (`D . D U . U D U`)
    * `2` = Rock Driving 8ths (`D U D U D U D U`)
    * `3` = Lyrical Arpeggio Accompaniment (rolling fingerpicked strings that ring cleanly)
    * `4` = Syncopated Rhythm Fill (`D . . U . D . U . D U . . D .`)
    * `5` = Waltz 3/4 (bass + down/up feel)
    * `6` = Tight 16th Chug (accented strokes + short muted ghost hits)
  * **NEW `Min hold (ms)`:** Chords held $\ge$ `Min hold` are sliced into the chosen rhythmic pattern; shorter chords get a single clean strum.
  * **NEW `Upstroke Vel %`:** Scales upstroke velocity relative to downstrokes (`70–85%`).
  * **NEW `Gate %`:** Controls note sustain between strokes (`50–70%` tight/muted, `85–100%` ringing/lyrical).

### New Effect #14 — `Drum & Percussion Groove` (`DrumGrooveFx`)
* **Strict Channel 10 / Percussion Gating (`Perc only = 1` by default):**
  * Only processes **Channel 10 (`ch == 9`)**, channels with GM Percussive programs (`113–120` / `Timpani 48`), or tracks whose Track Name contains percussion keywords (`drum`, `perc`, `tabla`, `dhol`, `mridang`, `kit`, `taal`, `tala`, `conga`, `bongo`, `cajon`, `rhythm`, `pakhawaj`, `ghatam`, `kanjira`).
  * Melodic tracks (Piano, Flute, Guitar, Strings, etc.) are safely left untouched unless `Perc only` is manually set to `0`.
* **Built-In Drum & Indian *Taal* Pattern Generator (`Pattern 0-11`, `Mode 0/1/2`):**
  * `Mode 0` = Groove Only (keep original hits, apply swing/pocket/ghosts/accents), `Mode 1` = Replace Pattern (generate new pattern across the track's active bars), `Mode 2` = Layer Pattern (keep original + add generated pattern).
  * `Pattern 1–5` (Western kits with 4-bar fills): `1=Pop`, `2=Rock`, `3=Jazz`, `4=Blues`, `5=Ballad`.
  * `Pattern 6–11` (Indian *Taals* mapped to GM percussion with *Dha/Dhin/Na/Tin/Ti/TirKita* bols & ghungroo pulse): `6=Dadra (6)`, `7=Rupak (7)`, `8=Keherwa (8)`, `9=Jhaptal (10)`, `10=Ektaal (12)`, `11=Teentaal (16)`.
* **Parameters (10):** `Pattern 0-11`, `Mode 0/1/2`, `Swing %`, `Snare/Back (ms)`, `HiHat/Top (ms)`, `Accent Vel +/-`, `Ghost / Fill %`, `Humanize (ms)`, `Seed (0=auto)`, `Perc only (1/0)`.
* **Supported Metric & Indian *Taal* Cycles:**
  * `0` = Off, `3` = 3/4 Waltz, `4` = 4/4 Pop/Rock/Jazz/Ballad
  * `6` = **Dadra** (6-beat: Sam=1, Khali=4) & 6/8 Blues/Ballad
  * `7` = **Rupak** (7-beat: Khali=1, Tali=4, 6)
  * `8` = **Keherwa** (8-beat: Sam=1, Khali=5)
  * `10` = **Jhaptal** (10-beat: Sam=1, Tali=3, 8, Khali=6)
  * `12` = **Ektaal** (12-beat: Sam=1, Tali=5, 9, 11, Khali=3, 7)
  * `16` = **Teentaal** (16-beat: Sam=1, Tali=5, 13, Khali=9)

### New Effect #15 — `Legato & Sustain Pedal` (`LegatoPedalFx`)
* **Monophonic Legato Overlap / Detach (`Overlap +/- ms`, `Max gap ms`):** Enforces clean 15–40 ms overlaps for SWAM, Kontakt, and Korg DNC legato voices while preserving real rests.
* **Automatic Sustain Pedal (`Auto Pedal 1/0`, `Pedal lift ms`, `Min chord gap`):** Generates clean `CC64` re-pedaling on chord changes for Piano, Harp, and Guitar.

### New Effect #16 — `Raga / Shruti Micro-Tuner` (`ShrutiFx`)
* Applies distinct microtonal pitch-bend offsets relative to **Tonic (`-1` = auto-detect, `0–11` = C..B)** across 5 tuning tables: `0 = Just Intonation`, `1 = Hindustani Shruti` (ati-komal flat 2/3/6/7, bright tivra 4), `2 = Carnatic Melakarta` (bright Ga2/Ma2/Ni3), `3 = Arabic Maqam` (-50c quarter-tones), `4 = Blues / Blue Notes`. Default `Min note` = `40 ms`.
* With `Blend PB = 1`, layers micro-tuning cleanly on top of `Human Pitch / Mod / Expr` scoops and *meends*.

### Multi-File, Instrument-Aware Preset Learner — *"Learn preset from human MIDI..."* (`LearnPresetFromMIDIs`)
* Accessible from **MFX Chain → Presets → Learn preset from human MIDI...** and **MIDI Process → Learn preset from human MIDI...**.
* Opens a dedicated modal dialog allowing the user to pick from **9 calibrated Instrument Classes** (`Auto-detect`, `Sitar / Sarod`, `Veena`, `Bansuri / Flute`, `Shehnai / Nadaswaram`, `Sarangi / Violin / Cello`, `Guitar / Harp / Mandolin`, `Piano / Organ / Accordion`, `Drums & Percussion`), calibrated against 218 real human raga recordings, and automatically sets `Output = 3` (**CC11 Expression + CC2 Breath**) on Indian Wind/Reed presets so Breath & Chiff are always active and select **multiple human-played `.mid` files at once**. Extracts per-file statistics, filters keyswitches/drone triggers for solo instruments, applies **IQR outlier trimming** across files so outlier recordings cannot skew the result, and synthesizes a full chain including `Phrase Finder`, `Ornament / Grace Notes` (from `< 85 ms` grace density), `Melodic Run Shaper`, `Humanize`, `Human Pitch / Mod / Expr`, `Breath` / `Strum` / `Legato & Pedal` (only where appropriate), and `Controller Auto-Optimizer`.

---

## 2. Factory Preset Library (96 Presets across 10 Categories — All Alphabetically Sorted)

* **Alphabetical Enforcement:** All factory categories are ordered alphabetically in `BuildFactoryPresets()`, and `ScanPresets()` guarantees case-insensitive alphabetical sorting within every category (including `User presets`).
* **Sitar Deduplication:** Removed duplicate `Sitar (meend slides)` from Plucked; consolidated Sitar exclusively under `Ethnic`. Renamed category to **`Plucked - guitar, harp, bass`**.
* **Rebuilt Guitar Strumming & Accompaniment Presets (6):** Moved `Strum / Guitar Accompaniment` before `Humanize`, raised spreads to audible values (`10–26 ms/string`), and enabled rhythmic patterns on held chords (`lyric rhythm fill`, `lyrical accompaniment`, `pop / rock accompaniment`, `rhythm strumming`, `strumming`, `tight strumming`).
* **Audited Western & Ethnic Presets:** Lowered random `Drift` to `2–3c`, standardized Breath output to `CC11`, added `Controller Auto-Optimizer` to controller-heavy presets, added `Marimba - warm wooden mallets` to Mallets, and added `Piano - expressive w/ auto pedal` to Keys & Voice.
* **New `Drums & Percussion` Category (11 Presets):**
  * **Western:** `Ballad - soft brushes & pocket`, `Blues - slow 6/8 & 12/8 shuffle`, `Jazz - swung ride & ghost snare`, `Pop - tight studio pocket`, `Rock - driving backbeat & pocket`.
  * **Ethnic (Indian Taals):** `Ethnic - Dadra (6-beat taal)`, `Ethnic - Ektaal (12-beat taal)`, `Ethnic - Jhaptal (10-beat taal)`, `Ethnic - Keherwa (8-beat taal)`, `Ethnic - Rupak (7-beat taal)`, `Ethnic - Teentaal (16-beat taal)`.

* **New Ready-Made Shruti & Legato/Pedal Presets (9 Added):**

  * **Ethnic:** `Shruti - Arabic Maqam micro-tuning`, `Shruti - Carnatic 22-shruti tuning`, `Shruti - Hindustani 22-shruti tuning`.

  * **General:** `Auto sustain pedal (CC64 on chords)`, `Legato overlap - solo winds & strings (25 ms)`, `Legato overlap - tight synth / DNC (15 ms)`, `Micro-tuning - Just Intonation`, `Micro-tuning - Blues / Blue Notes`.

  * **Plucked:** `Harp - flowing w/ auto sustain pedal`.


---

## Learned Gestures (`GestureFx`, effect #17)
* The preset learner stores each played note's pitch-bend curve (20 ms steps) with its length, interval, swara and phrase position. For Sitar / Sarod / Veena it replaces `Human Pitch / Mod / Expr` and `Ornament` with this replay.
* `.rps` and `.rpj` files keep the library as an extra field on the `fx=` line.
* Chikari / drone / keyswitch notes no longer disturb plucked-string bends.
* Gestures now cover every instrument class: expression, breath and modulation (winds, reeds, bowed), velocity, sustain pedal and bends (keyboard, fretted), velocity and micro-timing per hit (drums, channel 10).

## Seeds
* The MFX Chain window shows `Used: <seed>` beside the Seed box of every effect that has one.
* `New variation` is disabled for effects without a Seed.

## Factory presets learned from human playing
* Added to `Ethnic`: Bansuri, Nadaswaram, Sitar and Veena "learned from human playing" (100 factory presets). Data lives in the new file `factory_gestures.h`.

## Fixes
* The Section list now updates its `(n fx)` count as soon as effects are added, removed, muted or loaded from a preset.
* `&` now appears in effect, preset and category names in menus.
* `Learned Gestures` is no longer in the `Insert` menu; it is added only by MIDI learning (or by loading a preset made that way).

## MFX Chain window
* All parameter boxes, including Seed, are the same width and aligned.
* ADSR envelope styles moved from `Insert` to `Presets`; choosing one adds it to the end of the chain.
* Preset families, presets and ADSR styles are listed alphabetically.
* The window has a fixed size.
* The chain dialog shows a red "BYPASS ALL FX IS ON" banner (with a button to switch bypass off) while Bypass FX is on; the title shows [ALL FX BYPASSED].
* The chain dialog shows which preset the whole-track chain or section came from ("edited" once changed); the track strip shows it too; it is saved in `.rpj` projects.
* The five micro-tuning presets (3 Shruti, Just Intonation, Blues) moved from `Ethnic` and `General` to a new `Presets > Tuning` menu; choosing one adds it to the end of the chain.
