// Copyright (C) 2026 O.Jagannatha Rao (JagiChan)
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.
//
// midi_fx.h - MIDI FX (effects) that transform a Track.  Platform independent.
// (c) 2026, O.Jagannatha Rao (JagiChan)
#pragma once
#include <memory>
#include <random>
#include <map>
#include <cwchar>
#include <cstring>
#include "midi_core.h"

namespace mc {

enum FxType {
    FX_TRANSPOSE = 0, FX_QUANTIZE, FX_HUMANIZE, FX_VELOCITY, FX_AUTOPHRASE,
    FX_HUMANCC, FX_BREATH, FX_STRUM, FX_ADSR,
    FX_RUBATO, FX_MELODICRUN, FX_ORNAMENT, FX_OPTIMIZE,
    FX_DRUMGROOVE, FX_LEGATOPEDAL, FX_SHRUTI, FX_GESTURE, FX_CCREMAP,
    FX_COUNT
};

const int FX_MAXP = 10;   // maximum parameters per effect

// Describes an effect and its numeric parameters for the UI and for presets.
struct FxDesc {
    const wchar_t* id;          // stable id used in preset files
    const wchar_t* name;
    int            np;
    int            seedIdx;     // index of the "seed" parameter, or -1
    const wchar_t* label[FX_MAXP];
    double         def[FX_MAXP];
    const wchar_t* hint;        // how the effect works (shown in the description box)
    const wchar_t* phint[FX_MAXP];   // what each parameter does (shown while its box has the focus)
};

inline const FxDesc& GetFxDesc(int t) {
    static const FxDesc d[FX_COUNT] = {
        { L"transpose", L"Transpose", 2, -1,
          { L"Semitones (+/-)", L"Skip drums (1/0)" }, { 0, 1 },
          L"Moves every note up or down by whole semitones (12 = one octave). Notes pushed outside the MIDI range are removed. "
          L"Drums (channel 10) can be left alone.",
          { L"Semitones: 12 = one octave up, -12 = one octave down.",
            L"1 = leave the drum channel (10) untouched, 0 = transpose it as well." } },

        { L"quantize", L"Quantizer", 6, -1,
          { L"Grid: 1/N note", L"Strength %", L"Start offset (ticks)", L"Shift onward %", L"Duration grid 1/N", L"Reduce dur (ticks)" },
          { 16, 100, 0, 0, 0, 0 },
          L"Snaps note starts to a rhythmic grid. Strength 100% puts notes exactly on the grid; lower values move them only part of the way "
          L"and keep some of the original feel. Start offset moves the whole grid, Shift onward delays every second grid point (swing), "
          L"and the duration settings tidy the note lengths.",
          { L"Grid size: 16 = sixteenth notes, 8 = eighth notes, 4 = quarter notes, 32 = thirty-second notes.",
            L"100 = notes land exactly on the grid, 50 = halfway, 0 = no change.",
            L"Moves the whole grid by this many MIDI ticks (positive = later). Small values (2-6) give a laid-back feel.",
            L"Delays every second grid point by this % of the grid size (swing / shuffle). 0 = straight.",
            L"Rounds note lengths to this grid (16 = sixteenth). 0 = leave the lengths alone.",
            L"Shortens every note by this many ticks. A value of 1 removes overlaps between neighbouring notes." } },

        { L"humanize", L"Humanize (timing/velocity)", 4, 3,
          { L"Timing +/- ms", L"Velocity +/-", L"Length +/- %", L"Seed (0=auto)" }, { 10, 5, 3, 0 },
          L"Adds the small random imperfections of a live player to the start time (in milliseconds), the velocity and the length of each note. "
          L"The random values follow a bell curve: most notes stay close to the original and a few drift further. "
          L"The same seed always gives the same result; \"New variation\" draws another one.",
          { L"Largest random shift of a note start in milliseconds. Typical: legato wind 1-4, guitar 6-12, ensembles 10-18.",
            L"Largest random change of the velocity (loudness) of a note.",
            L"Largest random change of the length of a note, in percent.",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation." } },

        { L"velocity", L"Velocity", 2, -1,
          { L"Scale %", L"Offset (+/-)" }, { 100, 0 },
          L"Scales and then shifts all note velocities: new velocity = old x Scale% + Offset. Use it to bring a flat or too quiet/loud "
          L"recording to the level a preset expects before humanizing.",
          { L"100 = unchanged, 50 = half as strong, 120 = 20% stronger.",
            L"Added after scaling. Raw recordings at velocity 82 become 96 with an offset of +14." } },

        { L"autophrase", L"Phrase Finder", 5, -1,
          { L"Min length (/16)", L"Max length (/16)", L"Pause >= (/16)", L"Sensitivity %", L"Prefer 1/2/3" },
          { 12, 20, 4, 40, 3 },
          L"Finds the musical phrases - the places where a player would take a breath or lift the bow - and hands them to the effects BELOW it in "
          L"the chain (Human Pitch/Mod/Expr, Breath & Phrase Dynamics, Phrase Tempo / Rubato, Ornaments). A phrase is between Min and Max long, measured in sixteenth notes. "
          L"It ends at a rest of at least 'Pause', otherwise at the best break inside the allowed length, preferring long notes, big pitch "
          L"jumps and velocity drops. The phrase starts are shown as small red marks on the track strip. Put it first in the chain.",
          { L"Shortest phrase in sixteenth notes (12 = three beats).",
            L"Longest phrase in sixteenth notes (20 = five beats). The phrase is cut at the best place before this length.",
            L"A rest of at least this many sixteenth notes always ends a phrase.",
            L"How strongly big pitch jumps and velocity drops attract a phrase break, 0-100.",
            L"What to look at when choosing a break: 1 = velocity drops, 2 = pitch jumps, 3 = both." } },

        { L"humancc", L"Human Pitch / Mod / Expr", 10, 9,
          { L"Drift (cents)", L"Vibrato (cents)", L"Scoop-in (cents)", L"Scoop on 0-3", L"Glide (c/semitone)",
            L"Fall-off (cents)", L"Modulation max", L"Long note (ms)", L"Expression %", L"Seed (0=auto)" },
          { 5, 8, 60, 2, 0, 0, 40, 450, 0, 0 },
          L"Draws the pitch-wheel and modulation movement of a live player. Drift: slow tuning wander. Vibrato: pitch vibrato that grows on long "
          L"notes. Scoop-in: a note starts slightly flat and slides up into pitch (skipped on simultaneous chords so harmony stays in tune). "
          L"Glide: finger/fret slide into upward melodic leaps. Fall-off: the pitch drops at the end of a phrase. Modulation: a vibrato-depth bell on long notes. "
          L"The pitch-bend range of your synth is set in the box at the bottom right.",
          { L"Slow random tuning wander in cents (100 cents = 1 semitone). 3-6 is natural.",
            L"Depth of pitch vibrato on long notes, in cents. It fades in after a short delay. 0 = none.",
            L"How flat a note starts, in cents, before sliding up into pitch. About 60 for a wind scoop or a guitar pick dip.",
            L"Which notes scoop: 0 = none, 1 = first note of each phrase, 2 = long notes approached from below (winds), 3 = every monophonic note (plucked strings).",
            L"Bidirectional meend / finger slide into melodic intervals (both upward and downward), in cents per semitone (guitar ~20, violin ~15, Indian meend 45-75). 0 = off.",
            L"Pitch drop on the last long note of a phrase, in cents (sax / trumpet 40-80).",
            L"Peak of the modulation-wheel (CC1) bell on long notes, 0-127. 0 = off.",
            L"Only notes at least this long (milliseconds) get vibrato and modulation.",
            L"Random expression (CC11) wobble in percent. 0 = leave CC11 alone (use Breath & Phrase Dynamics for expression).",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation." } },

        { L"breath", L"Breath & Phrase Dynamics", 10, 8,
          { L"Breath depth %", L"Phrase arc %", L"Note pulse %", L"Turbulence %", L"Breath gap (ms)",
            L"Gap dip %", L"Velocity arc (+/-)", L"Output 1-6", L"Seed (0=auto)", L"Depth floor %" },
          { 70, 40, 70, 20, 76, 70, 20, 3, 0, 0 },
          L"Shapes the loudness or timbre the way a wind player or bow does. Every note gets a breath attack that relaxes and swells toward the next note; "
          L"every phrase rises and falls; and a breath is taken between phrases. Velocity arc applies the same phrase shape to note velocities. "
          L"Output: 1 = Expression (CC11), 2 = Breath (CC2), 3 = both, 4 = Brightness (CC74), 5 = Volume (CC7). Phrases come from the Phrase Finder above it.",
          { L"How far the loudness moves, in percent of the controller range. 100 matches the reference flute (values from about 90 to 127).",
            L"How much the loudness rises and falls across each phrase.",
            L"Strength of the attack / relax / swell shape inside every note.",
            L"Airy noise and a small 'chiff' at note starts. Only written to Breath (CC2).",
            L"The last note of every phrase is shortened so that this many milliseconds are left for the breath. 0 = keep note lengths.",
            L"How far the loudness drops during the breath gap (70 = down to about a third, as in the reference flute).",
            L"How much the note velocities follow the phrase arc: softer at the start and end, strongest in the middle. 0 = keep velocities.",
            L"Target CC: 1 = Expression (CC11), 2 = Breath (CC2), 3 = Expr + Breath (merged), 4 = Brightness (CC74), 5 = Volume (CC7), 6 = Expr + Breath (separate curves).",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation.",
            L"Deepens the expression. 0 = as before. Higher values stretch the loudness curve so that its quietest moments sink further, "
            L"down to the bottom of the controller range at 100, while the loudest stay where they are. Use 40-80 for expressive Indian reed and string styles." } },

        { L"strum", L"Strum / Guitar Accompaniment", 10, 5,
          { L"Spread (ms/note)", L"Direction 1/2/3", L"Chord window (ms)", L"Velocity taper %", L"Random (ms)", L"Seed (0=auto)",
            L"Pattern 0-6", L"Min hold (ms)", L"Upstroke Vel %", L"Gate %" },
          { 16, 3, 35, 14, 3, 0, 0, 420, 78, 85 },
          L"Spreads chord notes like a strummed or arpeggiated guitar/harp/piano, and can also turn held block chords into live rhythmic "
          L"strumming, fills, or arpeggiated accompaniment. Pattern: 0 = single strum per chord, 1 = folk/pop strum, 2 = driving 8ths, "
          L"3 = lyrical arpeggio accompaniment, 4 = syncopated rhythm fill, 5 = waltz 3/4, 6 = tight 16th chug.",
          { L"Delay between neighbouring chord strings in ms. Tight rock 10-16, acoustic strum 16-24, lush spread/harp 24-35, piano 4-8.",
            L"For single-strum mode (Pattern 0): 1 = down-strokes (low to high), 2 = up-strokes (high to low, the lowest strings are left out), 3 = alternate. With a Pattern: 1 = every stroke down (arpeggio: ascending), 2 = every stroke up (descending), 3 = as written.",
            L"Notes starting within this many milliseconds of each other are grouped as one chord (35-45 ms is recommended).",
            L"How much softer the last string of a strum is than the first, in percent.",
            L"How human the playing is. 0 = perfectly even. Higher = the stroke start, the roll speed, the string loudness and which weak hits are only brushed or which strings an up-stroke leaves out vary more (3 = natural). The Seed decides the variation.",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation.",
            L"Rhythmic pattern on held chords: 0 = single strum only, 1 = Folk/Pop, 2 = Rock 8ths, 3 = Lyrical Arp, 4 = Rhythm Fill, 5 = Waltz, 6 = Tight 16ths.",
            L"Minimum chord duration (ms) required to slice a held chord into a rhythmic pattern (shorter chords get a single strum).",
            L"Velocity of upstrokes as a % of downstrokes (70-85% gives authentic wrist alternation).",
            L"Note duration % between rhythmic strokes (90-100 = ringing/lyrical, 50-70 = tight/muted strumming)." } },

        { L"adsr", L"ADSR Envelope", 9, -1,
          { L"Attack (ms)", L"Decay (ms)", L"Sustain %", L"Release (ms)", L"Depth %",
            L"Output 1-5", L"Legato gap (ms)", L"Min note (ms)", L"Hold for release (1/0)" },
          { 60, 200, 80, 150, 70, 1, 40, 150, 0 },
          L"Gives every note the classic envelope of a synthesizer: Attack, Decay, Sustain, and Release. The envelope is written "
          L"to Expression (CC11), Breath (CC2), Brightness (CC74), or Volume (CC7) and is MULTIPLIED with whatever the effects above it already wrote, "
          L"so it can be added after any other effect, or used alone. Notes that follow closely (Legato gap) are slurred without a new attack.",
          { L"Time for the loudness to rise from silence to full at the start of a note. 5-20 = plucked / struck, 40-100 = wind, 150+ = bowed swell.",
            L"Time for the loudness to fall from full to the Sustain level. 0 = no decay: the attack rises straight to the Sustain level.",
            L"Level that is held while the note lasts, in percent of full. 100 = no decay, 30 = a plucked sound that dies away.",
            L"Time for the loudness to fade out after the note ends. 0 = none.",
            L"How far the loudness moves, in percent of the controller range. 0 = the effect does nothing.",
            L"Target CC: 1 = Expression (CC11), 2 = Breath (CC2), 3 = Expr + Breath (merged), 4 = Brightness (CC74), 5 = Volume (CC7), 6 = Expr + Breath (separate curves).",
            L"A note that starts less than this many milliseconds after the previous one has ended is slurred: no attack, only the decay.",
            L"Notes shorter than this (milliseconds) are not shaped: fast runs and grace notes keep their full loudness.",
            L"1 = the note is held for the Release time, so that the release is really heard (it never runs into the next note). 0 = only the controller fades." } },

        { L"rubato", L"Phrase Tempo / Rubato", 7, 6,
          { L"Open tempo %", L"Mid tempo %", L"Close tempo %", L"Depth %", L"Random +/- %", L"Step (ms)", L"Seed (0=auto)" },
          { 104, 100, 90, 60, 4, 40, 0 },
          L"Applies true musical rubato: a 3-segment sinusoidal tempo curve across every phrase found by the Phrase Finder above it "
          L"(opening push/pull, middle sustain, closing ritardando). Emits smooth MIDI Tempo (0xFF 0x51) events clamped to 10-250 BPM "
          L"and restores the base tempo when the passage ends.",
          { L"Target tempo % during the opening third of each phrase (104 = slight push forward, 96 = gentle hold-back).",
            L"Target tempo % during the middle third of each phrase (100 = base tempo).",
            L"Target tempo % at the end of each phrase (90 = natural ritardando / breath deceleration).",
            L"Overall strength of the tempo curve around 100% (0 = off, 100 = full target curve).",
            L"Random per-phrase variation in % so consecutive phrases do not sound identical.",
            L"Spacing between generated tempo events in milliseconds (30-60 ms is smooth without flooding MIDI).",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation." } },

        { L"melodicrun", L"Melodic Run Shaper", 9, 8,
          { L"Min run notes", L"Max step (semi)", L"Max gap (ms)", L"Direction 0/1/2", L"Odd/Even Vel +/-",
            L"Odd/Even Dur %", L"Run Swell Vel %", L"Run Pitch (cents)", L"Seed (0=auto)" },
          { 3, 4, 80, 0, 8, 10, 15, 0, 0 },
          L"Automatically detects consecutive monophonic melodic runs (scalar passages / taans) by pitch direction, step size, and gap, "
          L"then applies a 2-pass shaper: Pass 1 alternates odd/even note velocity and duration (subtle agogic accenting / notes inegales); "
          L"Pass 2 overlays a smooth sinusoidal velocity swell (and optional micro-pitch arch) across each run.",
          { L"Minimum number of consecutive notes required to qualify as a melodic run (3-5 typical).",
            L"Maximum semitone step between adjacent notes in a run (4 = up to a major third).",
            L"Maximum silent gap between notes in milliseconds before a run is broken.",
            L"0 = any direction, 1 = ascending runs only, 2 = descending runs only.",
            L"Alternating velocity accent (+/-) applied to odd vs. even notes inside each run.",
            L"Alternating duration stretch/shorten (%) applied to odd vs. even notes (notes inegales feel).",
            L"Sinusoidal velocity swell (%) peaking in the middle of each run. 0 = off.",
            L"Optional sinusoidal pitch-bend arch across the run in cents (-100 to +100). 0 = off.",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation." } },

        { L"ornament", L"Ornament / Grace Notes", 8, 7,
          { L"Style 1/2/3", L"On 1/2/3", L"Interval (semi)", L"Grace len (ms)", L"Min note (ms)",
            L"Vel scale %", L"Chance %", L"Seed (0=auto)" },
          { 1, 1, -2, 45, 350, 75, 70, 0 },
          L"Generates scale-aware musical ornaments - grace notes (kan-swar / acciaccaturas) or mordents - snapped to the track's active raga/scale on phrase starts and/or long monophonic notes. "
          L"Pairs directly with Indian classical (Bansuri, Shehnai, Sitar) and folk/baroque presets. Overlaps are resolved automatically.",
          { L"1 = single grace note (kan-swar) into the note, 2 = upper mordent, 3 = lower mordent.",
            L"Which notes receive ornaments: 1 = phrase starts, 2 = long notes (>= Min note), 3 = both.",
            L"Semitone offset for grace notes / mordents (e.g. -2 = whole step below, +2 = whole step above).",
            L"Duration of each grace note in milliseconds (30-60 ms is crisp and natural).",
            L"Minimum target note length in milliseconds required to add an ornament.",
            L"Velocity of the grace note as a percentage of the target note's velocity.",
            L"Probability (%) that an eligible note receives an ornament.",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation." } },

        { L"optimize", L"Controller Auto-Optimizer", 6, -1,
          { L"Pitch Bend min", L"Expr (11) min", L"Breath (2) min", L"Mod (1) min", L"Other CC min", L"Min spacing (ms)" },
          { 32, 2, 2, 2, 2, 15 },
          L"Thins redundant MIDI controller and pitch-bend events to prevent MIDI buffer congestion on hardware keyboards and synths, "
          L"while always preserving the start, end, and neutral reset of every curve. Place it at the bottom of your chain.",
          { L"Minimum 14-bit Pitch Bend change required to keep an event (32-64 is transparent; 0 = keep all).",
            L"Minimum Expression (CC11) value delta required to keep an event (0 = keep all).",
            L"Minimum Breath (CC2) value delta required to keep an event (0 = keep all).",
            L"Minimum Modulation (CC1) value delta required to keep an event (0 = keep all).",
            L"Minimum delta for Volume (CC7), Pan (CC10), and Brightness (CC74) (0 = keep all).",
            L"Minimum time spacing in milliseconds between consecutive events of the same controller (0 = no time thinning)." } },

        { L"drumgroove", L"Drum & Percussion Groove", 10, 8,
          { L"Pattern 0-11", L"Mode 0/1/2", L"Swing %", L"Snare/Back (ms)", L"HiHat/Top (ms)",
            L"Accent Vel +/-", L"Ghost / Fill %", L"Humanize (ms)", L"Seed (0=auto)", L"Perc only (1/0)" },
          { 1, 1, 0, 6, -3, 12, 25, 4, 0, 1 },
          L"Generates or enhances live drum & Indian percussion patterns exclusively on Channel 10 or percussion tracks (GM Percussive patches 113-120, Timpani, or tracks named Drum/Perc/Tabla/Dholak/Mridangam). "
          L"Melodic tracks are safely ignored when Perc only = 1. Pattern: 0=None (groove only), 1=Pop, 2=Rock, 3=Jazz, 4=Blues, 5=Ballad, 6=Dadra (6), 7=Rupak (7), 8=Keherwa (8), 9=Jhaptal (10), 10=Ektaal (12), 11=Teentaal (16).",
          { L"Pattern: 0=None, 1=Pop, 2=Rock, 3=Jazz, 4=Blues, 5=Ballad, 6=Dadra(6), 7=Rupak(7), 8=Keherwa(8), 9=Jhaptal(10), 10=Ektaal(12), 11=Teentaal(16).",
            L"0 = Groove Only (keep original hits, apply feel), 1 = Replace Pattern (generate new pattern), 2 = Layer Pattern (keep original + add pattern).",
            L"Delays off-beat eighth hits for swing/shuffle feel (0 = straight, 35-45 = jazz/blues shuffle).",
            L"Timing offset in ms for snares/backbeats (positive = laid-back pocket, negative = pushed).",
            L"Timing offset in ms for hi-hats, rides, and shakers (negative = tight forward drive).",
            L"Velocity boost on Beat 1 / Sam / Tali and softening on Khali / weak beats.",
            L"Probability (%) of adding ghost snare hits and end-of-phrase fills / tabla tirkitas.",
            L"Subtle bell-curve random timing jitter in ms per hit.",
            L"0 = automatic (stable for this effect). Any other number gives its own repeatable variation.",
            L"1 = only process Channel 10 or detected percussion tracks (safely skips melodic tracks); 0 = process any channel." } },

        { L"legatopedal", L"Legato & Sustain Pedal", 6, -1,
          { L"Overlap (+/- ms)", L"Max gap (ms)", L"Auto Pedal (1/0)", L"Pedal lift (ms)", L"Min chord gap", L"Skip drums (1/0)" },
          { 20, 120, 0, 35, 250, 1 },
          L"Shapes monophonic legato overlaps for modern synth/sampler voices (SWAM, Kontakt, Korg DNC) and/or generates automatic "
          L"Sustain Pedal (CC64) re-pedaling on chord changes for Piano, Harp, and Guitar.",
          { L"Positive = extend connected monophonic notes to overlap the next note by N ms; negative = detach by N ms; 0 = leave note lengths alone.",
            L"Only connects notes whose original gap is at most this many milliseconds (preserves real rests).",
            L"1 = generate Sustain Pedal (CC64) down/up events on chord/harmony changes, 0 = off.",
            L"Brief pedal-up gap (ms) before re-pressing CC64 on a new chord so harmonies never blur together.",
            L"Minimum time (ms) between consecutive pedal lifts so fast arpeggios stay smooth.",
            L"1 = leave drum channel (10) untouched, 0 = process it as well." } },

        { L"shruti", L"Raga / Shruti Micro-Tuner", 5, -1,
          { L"Tonic (-1=auto)", L"Style 0-4", L"Strength %", L"Min note (ms)", L"Blend PB (1/0)" },
          { -1, 1, 100, 40, 1 },
          L"Applies microtonal pitch-bend offsets (shruti / just intonation / maqam / blue notes) to each scale degree relative to the tonic (Sa). "
          L"Styles: 0 = Just Intonation, 1 = Hindustani (ati-komal flat 2/3/6/7, bright tivra 4), 2 = Carnatic (bright Ga2/Ma2/Ni3), 3 = Arabic Maqam (quarter-tones), 4 = Blues / Blue Notes. "
          L"Place BELOW Human Pitch / Mod / Expr with Blend PB = 1 so it layers cleanly over scoops and meends.",
          { L"Tonic / Sa pitch class: -1 = auto-detect from track, 0 = C, 1 = C#, 2 = D, ..., 11 = B.",
            L"0 = Just Intonation, 1 = Hindustani Shruti, 2 = Carnatic Melakarta, 3 = Arabic Maqam (quarter-tones), 4 = Blues / Blue Notes.",
            L"Scales the microtonal offsets in percent (100 = authentic tuning, 150 = pronounced, 50 = subtle).",
            L"Notes shorter than this (ms) keep standard equal temperament (40 ms default covers most melodies).",
            L"1 = add micro-tuning on top of existing Pitch Bend curves, 0 = replace Pitch Bend." } },
        { L"gesture", L"Learned Gestures", 2, 1,
          { L"Strength %", L"Seed (0=auto)" }, { 100, 0 },
          L"Replays what a player did (pitch bend, breath, expression, modulation, sustain pedal, velocity, or drum feel), stored by \"Learn preset from human MIDI\". "
          L"Each note gets the recorded gesture whose length, interval, swara and phrase position fit best. Useful only in user presets created with the automatic learning mode (and the factory presets learned from human playing): "
          L"it is added by learning, not from the Insert menu.",
          { L"100 = as played, 50 = half as deep.", L"0 = automatic. Any other number gives its own repeatable choice of gestures." } },

        { L"ccremap", L"CC Remapper & Range Scaler", 10, -1,
          { L"Source", L"Destination", L"In min", L"In max", L"Out min", L"Out max",
            L"Curve (+/-)", L"Invert (1/0)", L"Keep source (1/0)", L"Skip drums (1/0)" },
          { 11, 1, 0, 127, 0, 127, 0, 0, 0, 1 },
          L"A small utility effect for synth and arranger compatibility. Different sound engines listen to different controllers: "
          L"some want CC1 for dynamics, others CC11, CC2 (breath), CC74 (brightness) or channel aftertouch. It reads one controller, "
          L"squeezes the part of its range 'In min..In max' into 'Out min..Out max' (with an optional curve, or inverted) and writes the "
          L"result to another controller - or back to the same one to compress or clamp it. Place it at the bottom of the chain, after "
          L"the effects that write the controller (and before the Controller Auto-Optimizer if you want the result thinned).",
          { L"The controller that is read, chosen by name: Expression, Breath, Modulation, Volume, Brightness, Channel Aftertouch or another continuous controller.",
            L"Where the result goes, chosen by name. The same as the Source = rescale in place. "
            L"Existing events of the destination on that channel are replaced. Pitch bend is not part of the list: it is not a controller that synths and arrangers expect to be moved.",
            L"Source values at or below this become 'Out min' (use it to ignore the quietest values).",
            L"Source values at or above this become 'Out max'.",
            L"Output value for 'In min'. Raise it to stop a controller from dropping to silence (e.g. 40).",
            L"Output value for 'In max'. Lower it to cap the loudest value (e.g. 110).",
            L"0 = straight line. Negative lifts the soft values (gentler dynamics), positive pushes them down (more contrast). -100 .. +100.",
            L"1 = flip the direction (high becomes low).",
            L"1 = also keep the original controller (a copy is written to the destination). 0 = move it.",
            L"1 = leave the drum channel (10) untouched, 0 = process it as well." } },
    };
    return d[t];
}

// Allowed range and spinner step of every effect parameter (the edit boxes of the chain dialog, preset files, project
// files and the effects themselves all use these limits, so a value can never leave its range).
struct FxLimit { double lo, hi, step; };

inline FxLimit GetFxLimit(int type, int k) {
    static const FxLimit L[FX_COUNT][FX_MAXP] = {
        /* transpose  */ { {-48, 48, 1}, {0, 1, 1} },
        /* quantize   */ { {1, 128, 1}, {0, 100, 1}, {-480, 480, 1}, {0, 100, 1}, {0, 128, 1}, {0, 480, 1} },
        /* humanize   */ { {0, 250, 1}, {0, 127, 1}, {0, 100, 1}, {0, 999999, 1} },
        /* velocity   */ { {0, 400, 1}, {-127, 127, 1} },
        /* autophrase */ { {1, 128, 1}, {1, 256, 1}, {0.5, 64, 0.5}, {0, 100, 1}, {1, 3, 1} },
        /* humancc    */ { {0, 100, 1}, {0, 100, 1}, {0, 300, 1}, {0, 3, 1}, {0, 150, 1}, {0, 300, 1}, {0, 127, 1}, {50, 5000, 10}, {0, 100, 1}, {0, 999999, 1} },
        /* breath     */ { {0, 100, 1}, {0, 100, 1}, {0, 100, 1}, {0, 100, 1}, {0, 1000, 5}, {0, 100, 1}, {0, 127, 1}, {1, 6, 1}, {0, 999999, 1}, {0, 100, 1} },
        /* strum      */ { {0, 200, 1}, {1, 3, 1}, {1, 500, 1}, {0, 100, 1}, {0, 200, 1}, {0, 999999, 1}, {0, 6, 1}, {100, 4000, 20}, {30, 120, 2}, {25, 100, 5} },
        /* adsr       */ { {0, 2000, 5}, {0, 5000, 10}, {0, 100, 1}, {0, 3000, 10}, {0, 100, 1}, {1, 5, 1}, {0, 500, 5}, {0, 2000, 10}, {0, 1, 1} },
        /* rubato     */ { {50, 150, 1}, {50, 150, 1}, {50, 150, 1}, {0, 100, 1}, {0, 30, 1}, {10, 250, 5}, {0, 999999, 1} },
        /* melodicrun */ { {2, 32, 1}, {1, 12, 1}, {0, 500, 5}, {0, 2, 1}, {-40, 40, 1}, {-40, 40, 1}, {0, 100, 1}, {-100, 100, 1}, {0, 999999, 1} },
        /* ornament   */ { {1, 3, 1}, {1, 3, 1}, {-12, 12, 1}, {15, 150, 5}, {100, 2000, 10}, {20, 120, 5}, {0, 100, 5}, {0, 999999, 1} },
        /* optimize   */ { {0, 2000, 8}, {0, 32, 1}, {0, 32, 1}, {0, 32, 1}, {0, 32, 1}, {0, 200, 5} },
        /* drumgroove */ { {0, 11, 1}, {0, 2, 1}, {0, 100, 1}, {-40, 40, 1}, {-40, 40, 1}, {0, 40, 1}, {0, 100, 5}, {0, 30, 1}, {0, 999999, 1}, {0, 1, 1} },
        /* legatopedal*/ { {-50, 100, 2}, {0, 500, 10}, {0, 1, 1}, {10, 150, 5}, {50, 2000, 25}, {0, 1, 1} },
        /* shruti     */ { {-1, 11, 1}, {0, 4, 1}, {0, 200, 5}, {0, 1000, 10}, {0, 1, 1} },
        /* gesture    */ { {0, 150, 5}, {0, 999999, 1} },
        /* ccremap    */ { {0, 128, 1}, {0, 128, 1}, {0, 127, 1}, {0, 127, 1}, {0, 127, 1}, {0, 127, 1}, {-100, 100, 5}, {0, 1, 1}, {0, 1, 1}, {0, 1, 1} },
    };
    if (type < 0 || type >= FX_COUNT || k < 0 || k >= FX_MAXP) return FxLimit{ -1e9, 1e9, 1 };
    const FxLimit l = L[type][k];
    if (l.hi == 0 && l.lo == 0 && l.step == 0) return FxLimit{ -1e9, 1e9, 1 };   // unused slot
    return l;
}

inline double ClampParam(int type, int k, double v) {
    const FxLimit l = GetFxLimit(type, k);
    if (!(v == v)) v = l.lo;                       // NaN
    return v < l.lo ? l.lo : (v > l.hi ? l.hi : v);
}

struct IEffect {
    virtual ~IEffect() {}
    virtual void Process(Track& t, const Song& s) = 0;
};

inline int RoundI(double v) { return (int)std::floor(v + 0.5); }
inline int Clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double C01(double v) { return v < 0 ? 0.0 : (v > 1 ? 1.0 : v); }
inline double Ease(double x) { x = C01(x); return (1.0 - std::cos(x * 3.14159265358979323846)) * 0.5; }
const double PI_ = 3.14159265358979323846;

inline void SeedRng(std::mt19937& r, unsigned seed) {
    if (seed == 0) { std::random_device rd; r.seed(rd()); } else r.seed(seed);
}

// Active microseconds-per-quarter-note at a given tick.
inline double UspqAt(const std::vector<TempoSeg>& tm, uint32_t tick) {
    if (tm.empty()) return 500000.0;
    auto it = std::upper_bound(tm.begin(), tm.end(), tick,
        [](uint32_t v, const TempoSeg& seg) { return v < seg.tick; });
    if (it == tm.begin()) return (double)tm[0].uspq;
    return (double)(it - 1)->uspq;
}

// Controller resolution: about 8 ms at the opening tempo (kept for compatibility).
inline uint32_t StepTicks(const std::vector<TempoSeg>& tm, int ppq) {
    double uspq = tm.empty() ? 500000.0 : (double)tm[0].uspq;
    return (uint32_t)std::max(1, RoundI(8.0 * ppq * 1000.0 / uspq));
}

// Tempo-aware controller resolution: about stepMs milliseconds at the active tempo for `tick`.
inline uint32_t StepTicksAt(const std::vector<TempoSeg>& tm, int ppq, uint32_t tick, double stepMs = 8.0) {
    double uspq = UspqAt(tm, tick);
    return (uint32_t)std::max(1, RoundI(stepMs * ppq * 1000.0 / uspq));
}

// Output mode helper shared by BreathFx and AdsrFx (1=CC11, 2=CC2, 3=CC11+CC2 merged, 4=CC74, 5=CC7, 6=CC11+CC2 separate).
inline void ResolveOutputCCs(int output, int ccs[2], int& ncc) {
    ncc = 0;
    switch (output) {
    case 1: ccs[ncc++] = 11; break;
    case 2: ccs[ncc++] = 2;  break;
    case 3: ccs[ncc++] = 11; ccs[ncc++] = 2; break;
    case 4: ccs[ncc++] = 74; break;
    case 5: ccs[ncc++] = 7;  break;
    case 6: ccs[ncc++] = 11; ccs[ncc++] = 2; break;
    default: ccs[ncc++] = 11; break;
    }
}

// --------------------------------------------------------- phrase detection
struct Phrase { size_t first, last; uint32_t t0, t1; };

// notes: one channel, sorted by start.  A phrase is between cfg.minE and cfg.maxE sixteenth notes long.
// Rests of at least cfg.pauseE always end a phrase.  Inside a continuous line the break points are chosen
// together (dynamic programming) so that the whole line is cut at the best places - long notes, rests,
// pitch jumps and velocity drops - while keeping the phrase lengths close to the allowed range.
inline void DetectPhrases(const std::vector<Note>& n, int ppq, const PhraseCfg& cfg, std::vector<Phrase>& out) {
    out.clear();
    if (n.empty()) return;
    const double E = ppq / 2.0;                       // one eighth note in ticks (unit of the break scoring below)
    const double U = ppq / 4.0;                       // one sixteenth note in ticks (unit of the user's settings)
    const double minT = std::max(0.5, cfg.minE) * U;
    const double maxT = std::max(std::max(0.5, cfg.minE), cfg.maxE) * U;
    const long pauseT = (long)(std::max(0.25, cfg.pauseE) * U);
    const double sens = std::min(100.0, std::max(0.0, cfg.sens)) / 100.0;

    std::vector<uint32_t> d;
    for (const Note& x : n) d.push_back(x.end - x.start);
    std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end());
    const double med = std::max(1.0, (double)d[d.size() / 2]);
    const size_t N = n.size();

    // quality of a phrase break after note i (i+1 exists)
    auto boundary = [&](size_t i) {
        double gap = std::max(0.0, (double)((long)n[i + 1].start - (long)n[i].end));
        double sc = gap / E * 2.0 + (double)(n[i].end - n[i].start) / med;
        if (cfg.prefer & 2) sc += sens * std::abs((int)n[i + 1].key - (int)n[i].key) / 4.0;
        if (cfg.prefer & 1) sc += sens * std::max(0, (int)n[i].vel - (int)n[i + 1].vel) / 16.0;
        return sc;
    };

    size_t segA = 0;
    for (size_t i = 0; i < N; i++) {
        const bool segEnd = (i + 1 == N) || ((long)n[i + 1].start - (long)n[i].end >= pauseT);
        if (!segEnd) continue;
        const size_t a = segA, b = i;                 // one run of notes without a rest: cut it by dynamic programming
        segA = i + 1;
        const size_t m = b - a + 1;
        std::vector<double> dp(m, -1e18);
        std::vector<size_t> from(m, 0);
        for (size_t k = 0; k < m; k++) {
            const size_t ie = a + k;
            const double sc = (ie == b) ? 3.0 : boundary(ie);
            for (size_t kj = k + 1; kj-- > 0; ) {                         // phrase = notes a+kj .. a+k
                const double len = (double)n[ie].end - (double)n[a + kj].start;
                if (len > maxT * 1.7 && kj < k) break;
                const double prevDp = kj == 0 ? 0.0 : dp[kj - 1];
                if (prevDp < -1e17) continue;
                double pen = len < minT ? (minT - len) / E : (len > maxT ? (len - maxT) / E : 0.0);
                if (ie == b && len < minT) pen *= 0.25;                  // a short last phrase is natural
                const double val = prevDp + sc - pen * 1.2 - 0.5;
                if (val > dp[k]) { dp[k] = val; from[k] = kj; }
            }
        }
        std::vector<Phrase> seg;
        for (size_t k = m; k-- > 0; ) {
            const size_t kj = from[k];
            seg.push_back({ a + kj, a + k, n[a + kj].start, std::max(n[a + k].end, n[a + kj].start + 1) });
            if (kj == 0) break;
            k = kj;                                                       // loop's k-- continues with kj-1
        }
        std::reverse(seg.begin(), seg.end());
        out.insert(out.end(), seg.begin(), seg.end());
    }
}

// smooth random curve in [-1,1] (cosine-interpolated value noise)
struct Noise {
    std::vector<double> k; uint32_t base = 0, step = 1;
    void Init(std::mt19937& r, uint32_t b, uint32_t e, uint32_t st) {
        base = b; step = std::max<uint32_t>(1, st);
        std::uniform_real_distribution<double> d(-1.0, 1.0);
        k.resize((size_t)((e > b ? e - b : 0) / step) + 3);
        for (double& x : k) x = d(r);
    }
    double At(uint32_t t) const {
        if (k.empty()) return 0.0;
        if (t <= base) return k[0];
        double p = (double)(t - base) / step;
        size_t i = (size_t)p; double f = Ease(p - (double)i);
        size_t j = std::min(i + 1, k.size() - 1); i = std::min(i, k.size() - 1);
        return k[i] * (1.0 - f) + k[j] * f;
    }
};

// Shared helper: per channel list of note indices sorted by start.
inline void ChannelNotes(const std::vector<Note>& all, int ch, std::vector<size_t>& idx) {
    idx.clear();
    for (size_t i = 0; i < all.size(); i++) if (all[i].ch == ch) idx.push_back(i);
    std::stable_sort(idx.begin(), idx.end(), [&](size_t a, size_t b) { return all[a].start < all[b].start; });
}

// Marks notes that start within `chordWinMs` of another note on the same channel (simultaneous chord tones).
inline void DetectChordNotes(const std::vector<Note>& cn, const std::vector<TempoSeg>& tempo, int ppq,
                             std::vector<char>& isChord, double chordWinMs = 25.0) {
    const size_t N = cn.size();
    isChord.assign(N, 0);
    if (N < 2) return;
    std::vector<double> ms(N);
    for (size_t i = 0; i < N; i++) ms[i] = TickToMs(tempo, ppq, cn[i].start);
    for (size_t i = 1; i < N; i++) {
        if (ms[i] - ms[i - 1] <= chordWinMs) { isChord[i - 1] = 1; isChord[i] = 1; }
    }
}

// ----------------------------------------------------------------- Transpose
class TransposeFx : public IEffect {
public:
    TransposeFx(int semi, bool skipDrums) : semi_(semi), skip_(skipDrums) {}
    void Process(Track& t, const Song&) override {
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<Note> out;
        for (Note n : notes) {
            if (!(skip_ && n.ch == 9)) {
                int k = n.key + semi_;
                if (k < 0 || k > 127) continue;       // out of range -> note removed
                n.key = (uint8_t)k;
            }
            out.push_back(n);
        }
        RebuildTrack(t, out, others);
    }
private:
    int semi_; bool skip_;
};

// ----------------------------------------------------------------- Quantizer
class QuantizeFx : public IEffect {
public:
    QuantizeFx(int division, double strengthPct, double offsetTicks, double swingPct, int durDiv, double reduceTicks)
        : div_(division < 1 ? 1 : division), str_(std::min(100.0, std::max(0.0, strengthPct)) / 100.0),
          off_(offsetTicks), swing_(std::min(100.0, std::max(0.0, swingPct)) / 100.0),
          durDiv_(durDiv < 0 ? 0 : durDiv), red_(std::max(0.0, reduceTicks)) {}
    void Process(Track& t, const Song& s) override {
        const double grid = std::max(1.0, std::floor(s.ppq * 4.0 / div_ + 0.5));
        const double dgrid = durDiv_ > 0 ? std::max(1.0, std::floor(s.ppq * 4.0 / durDiv_ + 0.5)) : 0.0;
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        for (Note& n : notes) {
            double len = (double)(n.end - n.start);
            double slot = std::floor(n.start / grid + 0.5);
            double q = slot * grid;
            if (swing_ > 0 && ((long long)slot & 1)) q += grid * swing_;     // "shift onward"
            q += off_;
            double ns = n.start + (q - n.start) * str_;
            double nl = len;
            if (dgrid > 0) {
                double ql = std::max(dgrid, std::floor(len / dgrid + 0.5) * dgrid);
                nl = len + (ql - len) * str_;
            }
            nl -= red_;
            uint32_t st = (uint32_t)std::max(0.0, std::floor(ns + 0.5));
            uint32_t ln = (uint32_t)std::max(1.0, std::floor(nl + 0.5));
            n.start = st; n.end = st + ln;
        }
        RebuildTrack(t, notes, others);
    }
private:
    int div_; double str_, off_, swing_; int durDiv_; double red_;
};

// ------------------------------------------------------------------ Humanize
class HumanizeFx : public IEffect {
public:
    HumanizeFx(double timeMs, int velRange, double lenPct, unsigned seed)
        : tt_(std::fabs(timeMs)), vv_(std::abs(velRange)), lp_(std::fabs(lenPct)) { SeedRng(rng_, seed); }
    void Process(Track& t, const Song& s) override {
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<TempoSeg> tm = BuildTempoMap(s);
        std::normal_distribution<double> nd(0.0, 1.0);
        auto bell = [&](double range) { double v = nd(rng_) * range * 0.5; return std::max(-range, std::min(range, v)); };
        for (Note& n : notes) {
            double len = (double)(n.end - n.start) * (1.0 + bell(lp_) / 100.0);
            uint32_t ln = (uint32_t)std::max(1.0, std::floor(len + 0.5));
            double ms = TickToMs(tm, s.ppq, n.start) + bell(tt_);
            n.start = MsToTick(tm, s.ppq, std::max(0.0, ms));
            n.end = n.start + ln;
            n.vel = (uint8_t)Clamp(n.vel + RoundI(bell(vv_)), 1, 127);
        }
        RebuildTrack(t, notes, others);
    }
private:
    double tt_; int vv_; double lp_; std::mt19937 rng_;
};

// ------------------------------------------------------------------ Velocity
class VelocityFx : public IEffect {
public:
    VelocityFx(double scalePct, int offset) : sc_(scalePct / 100.0), off_(offset) {}
    void Process(Track& t, const Song&) override {
        for (Event& e : t.events)
            if (e.IsNoteOn())
                e.d2 = (uint8_t)Clamp(RoundI(e.d2 * sc_) + off_, 1, 127);
    }
private:
    double sc_; int off_;
};

// ----------------------------------------------------------------- Phrase Finder
// Does not change the track: it sets the phrase recognition settings for the effects below it.
class PhraseFinderFx : public IEffect {
public:
    PhraseFinderFx(double minE, double maxE, double pauseE, double sens, int prefer) {
        cfg_.minE = std::max(1.0, minE); cfg_.maxE = std::max(cfg_.minE, maxE);
        cfg_.pauseE = std::max(0.5, pauseE); cfg_.sens = std::min(100.0, std::max(0.0, sens));
        cfg_.prefer = Clamp(prefer, 1, 3);
    }
    void Process(Track&, const Song& s) override { s.phrase = cfg_; }
private:
    PhraseCfg cfg_;
};

inline PhraseCfg PhraseCfgFromParams(const double* p) {
    PhraseCfg c;
    c.minE = std::max(1.0, p[0]); c.maxE = std::max(c.minE, p[1]); c.pauseE = std::max(0.5, p[2]);
    c.sens = std::min(100.0, std::max(0.0, p[3])); c.prefer = Clamp(RoundI(p[4]), 1, 3);
    return c;
}

// ------------------------------------------------------- Learned gestures
// Library text, records separated by '|':
//   "@R lo,hi"                      melody register kept around the median key (mono-line instruments)
//   "@D"                            drum library; records are "key,step,velocity,offsetMs"
//   "ms,interval,swara,phraseStart,pitch[:E..][:B..][:M..][:S..][:V.]"   one record per played note / chord
// pitch: one character per 20 ms, 'A' + 24 + cents/10.  E/B/M/S: CC11 / CC2 / CC1 / CC64 every 20 ms.
// V: velocity offset from the player's median.
struct GCtx { double ms; int interval, swara; bool start; };
const int GLANES = 4;
static const int GCC[GLANES] = { 11, 2, 1, 64 };
static const char GTAG[GLANES + 1] = "EBMS";
static const char G64[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz+-";
inline int G64Val(char c) { const char* p = c ? std::strchr(G64, c) : nullptr; return p ? (int)(p - G64) : 0; }

inline void KeepRegister(std::vector<Note>& cn, int lo, int hi) {
    if (cn.empty()) return;
    std::vector<int> k;
    for (const Note& n : cn) k.push_back(n.key);
    std::sort(k.begin(), k.end());
    const int med = k[k.size() / 2];
    cn.erase(std::remove_if(cn.begin(), cn.end(),
        [=](const Note& n) { return n.key < med - lo || n.key > med + hi; }), cn.end());
}

// Groups notes (sorted by start) that sound together; rep receives the top note of every group.
inline void GroupChords(const std::vector<Note>& cn, const std::vector<TempoSeg>& tm, int ppq,
                        std::vector<Note>& rep, std::vector<std::vector<size_t> >& members) {
    rep.clear(); members.clear();
    double s0 = -1e12;
    for (size_t i = 0; i < cn.size(); i++) {
        const double s = TickToMs(tm, ppq, cn[i].start);
        if (s - s0 > 30.0) { s0 = s; rep.push_back(cn[i]); members.push_back({ i }); }
        else {
            members.back().push_back(i);
            if (cn[i].key > rep.back().key) { const uint32_t st = rep.back().start; rep.back() = cn[i]; rep.back().start = st; }
        }
    }
}

// Context of every melody note; used identically for learning and for replay.
inline std::vector<GCtx> GestureContext(const std::vector<Note>& cn, const std::vector<TempoSeg>& tm, int ppq) {
    double pc[12] = {};
    for (const Note& n : cn) pc[n.key % 12] += n.end - n.start;
    const int sa = (int)(std::max_element(pc, pc + 12) - pc);
    std::vector<GCtx> out;
    for (size_t i = 0; i < cn.size(); i++) {
        uint32_t e = cn[i].end;
        if (i + 1 < cn.size()) e = std::max(cn[i].start, std::min(e, cn[i + 1].start));
        const double s = TickToMs(tm, ppq, cn[i].start);
        const bool start = i == 0 || s - TickToMs(tm, ppq, cn[i - 1].end) > 250.0;
        out.push_back({ TickToMs(tm, ppq, e) - s, start ? 0 : Clamp(cn[i].key - cn[i - 1].key, -12, 12),
                        (cn[i].key - sa + 120) % 12, start });
    }
    return out;
}

// 16th-note position in the bar, and the distance of a hit from that grid line in ms.
inline int DrumStep(const Song& s, const std::vector<TempoSeg>& tm, uint32_t tick, double& offMs) {
    int num = 4, den = 4; GetTimeSig(s, num, den);
    const double step = s.ppq / 4.0;
    const long long grid = (long long)std::floor(tick / step + 0.5);
    offMs = TickToMs(tm, s.ppq, tick) - TickToMs(tm, s.ppq, (uint32_t)(grid * step + 0.5));
    return (int)(grid % std::max(1, num * 16 / std::max(1, den)));
}

class GestureFx : public IEffect {
public:
    GestureFx(double strengthPct, unsigned seed, const std::string& data) : k_(strengthPct / 100.0) {
        SeedRng(rng_, seed);
        for (size_t a = 0; a < data.size(); ) {
            size_t b = data.find('|', a); if (b == std::string::npos) b = data.size();
            const std::string r = data.substr(a, b - a); a = b + 1;
            if (r == "@D") { drum_ = true; continue; }
            if (r.compare(0, 2, "@R") == 0) { std::sscanf(r.c_str() + 2, "%d,%d", &lo_, &hi_); continue; }
            if (drum_) {
                Hit h;
                if (std::sscanf(r.c_str(), "%d,%d,%d,%lf", &h.key, &h.step, &h.vel, &h.off) == 4) hits_.push_back(h);
                continue;
            }
            G g; int st = 0, used = 0;
            if (std::sscanf(r.c_str(), "%lf,%d,%d,%d,%n", &g.c.ms, &g.c.interval, &g.c.swara, &st, &used) < 4 || !used) continue;
            g.c.start = st != 0;
            size_t i = (size_t)used;
            for (; i < r.size() && r[i] != ':'; i++) g.cents.push_back((r[i] - 'A' - 24) * 10);
            while (i + 1 < r.size()) {                              // ":<tag><values>"
                const char tag = r[i + 1]; i += 2;
                std::vector<int> v;
                for (; i < r.size() && r[i] != ':'; i++) v.push_back(G64Val(r[i]));
                if (tag == 'V' && !v.empty()) { g.vel = (v[0] - 32) * 2; hasVel_ = true; }
                for (int l = 0; l < GLANES; l++)
                    if (tag == GTAG[l]) { for (int x : v) g.cc[l].push_back((x * 127 + 31) / 63); hasCC_[l] = true; }
            }
            if (!g.cents.empty()) hasBend_ = true;
            lib_.push_back(std::move(g));
        }
    }
    void Process(Track& t, const Song& s) override {
        if (k_ <= 0 || (lib_.empty() && hits_.empty())) return;
        std::vector<Note> notes; std::vector<Event> others, gen;
        ExtractNotes(t, notes, others);
        const std::vector<TempoSeg> tm = BuildTempoMap(s);
        if (drum_) { Drums(notes, s, tm); RebuildTrack(t, notes, others); return; }
        const double range = std::min(24.0, std::max(0.5, s.bendRange));
        std::vector<int> used(lib_.size(), 0);
        std::vector<size_t> idx;
        for (int ch = 0; ch < 16; ch++) {
            if (ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            std::vector<Note> cn, rep;
            for (size_t i : idx) cn.push_back(notes[i]);
            KeepRegister(cn, lo_, hi_);
            if (cn.empty()) continue;
            std::vector<std::vector<size_t> > members;
            GroupChords(cn, tm, s.ppq, rep, members);
            const std::vector<GCtx> ctx = GestureContext(rep, tm, s.ppq);
            bool scale[12] = {};
            for (const Note& n : cn) scale[n.key % 12] = true;
            uint32_t last = 0;
            for (const Note& n : cn) last = std::max(last, n.end);
            auto emit = [&](uint32_t tk, int hi, int d1, int d2) {
                Event e; e.tick = tk; e.status = (uint8_t)(hi | ch); e.d1 = (uint8_t)d1; e.d2 = (uint8_t)d2;
                gen.push_back(e);
            };
            int lastV = -1, lastCC[GLANES] = { -1, -1, -1, -1 };
            for (size_t i = 0; i < rep.size(); i++) {
                const GCtx& c = ctx[i];
                std::vector<std::pair<double, size_t> > best;
                for (size_t j = 0; j < lib_.size(); j++) {
                    const G& g = lib_[j];
                    double cost = 3.0 * std::fabs(std::log((g.c.ms + 40.0) / (c.ms + 40.0)))
                                + 0.25 * std::min(6, std::abs(g.c.interval - c.interval))
                                + (g.c.swara != c.swara ? 1.2 : 0.0) + (g.c.start != c.start ? 0.8 : 0.0) + 0.6 * used[j];
                    if (!g.cents.empty()) {
                        const auto mm = std::minmax_element(g.cents.begin(), g.cents.end());
                        for (int c10 : { *mm.first, *mm.second }) {
                            const int semi = RoundI(c10 * k_ / 100.0);
                            if (semi && !scale[(rep[i].key + semi + 120) % 12]) cost += 3.0;
                        }
                        // the note should settle on its written pitch: judge the value actually reached when it ends
                        const double r = std::max(0.8, std::min(1.25, g.c.ms / std::max(1.0, c.ms)));
                        const size_t at = std::min(g.cents.size() - 1, (size_t)(c.ms * r / 20.0));
                        if (std::abs(g.cents[at]) * k_ > 50.0) cost += 2.5;
                    } else if (hasBend_) cost += 3.0;
                    for (int l = 0; l < GLANES; l++) {
                        if (!hasCC_[l]) continue;
                        if (g.cc[l].empty()) cost += 3.0;
                        else if (l < 2 && !c.start && lastCC[l] >= 0) cost += std::abs(g.cc[l][0] - lastCC[l]) / 40.0;
                    }
                    best.push_back({ cost, j });
                }
                const size_t n = std::min<size_t>(6, best.size());
                std::partial_sort(best.begin(), best.begin() + n, best.end());
                const size_t pick = best[std::uniform_int_distribution<size_t>(0, n - 1)(rng_)].second;
                used[pick]++;
                const G& g = lib_[pick];
                if (hasVel_)
                    for (size_t m : members[i])
                        for (size_t q : idx)
                            if (notes[q].start == cn[m].start && notes[q].key == cn[m].key) {
                                notes[q].vel = (uint8_t)Clamp(RoundI(cn[m].vel + g.vel * k_), 1, 127); break;
                            }
                const double s0 = TickToMs(tm, s.ppq, rep[i].start);
                const double ratio = g.c.ms / std::max(1.0, c.ms);
                const double rate = std::max(0.8, std::min(1.25, ratio));       // never warp the pulls much
                const double ccRate = std::max(0.5, std::min(2.0, ratio));      // loudness shapes follow the note length
                const int from[GLANES] = { lastCC[0], lastCC[1], lastCC[2], lastCC[3] };
                auto sample = [](const std::vector<int>& v, double pos) {
                    const double x = std::min(pos, (double)v.size() - 1);
                    const size_t a = (size_t)x, b = std::min(a + 1, v.size() - 1);
                    return v[a] + (v[b] - v[a]) * (x - a);
                };
                for (double el = 0; el == 0 || el < c.ms; el += 10.0) {
                    const uint32_t tk = el == 0 ? rep[i].start : MsToTick(tm, s.ppq, s0 + el);
                    if (!g.cents.empty()) {
                        const double cents = k_ * sample(g.cents, el * rate / 20.0);
                        const int v = Clamp(RoundI(8192.0 + cents * 8192.0 / (range * 100.0)), 0, 16383);
                        if (v != lastV) { emit(tk, 0xE0, v & 0x7F, v >> 7); lastV = v; }
                    }
                    for (int l = 0; l < GLANES; l++) {
                        if (g.cc[l].empty()) continue;
                        double val = sample(g.cc[l], el * ccRate / 20.0);
                        if (l < 2) val = 127.0 - (127.0 - val) * k_;
                        else if (l == 2) val *= k_;
                        if (l < 3 && !c.start && from[l] >= 0 && el < 60.0) val = from[l] + (val - from[l]) * el / 60.0;
                        const int v = Clamp(RoundI(val), 0, 127);
                        if (v != lastCC[l]) { emit(tk, 0xB0, GCC[l], v); lastCC[l] = v; }
                    }
                }
            }
            if (lastV >= 0 && lastV != 8192) emit(last, 0xE0, 0, 64);
            for (int l = 0; l < GLANES; l++) {
                const int neutral = l < 2 ? 127 : 0;
                if (lastCC[l] >= 0 && lastCC[l] != neutral) emit(last, 0xB0, GCC[l], neutral);
            }
            // replace only the controllers this library actually plays
            others.erase(std::remove_if(others.begin(), others.end(), [&](const Event& e) {
                if (!e.IsChannel() || e.Channel() != ch || e.tick < cn.front().start || e.tick > last) return false;
                const int hi = e.status & 0xF0;
                if (hi == 0xE0) return hasBend_;
                for (int l = 0; l < GLANES; l++) if (hi == 0xB0 && e.d1 == GCC[l]) return hasCC_[l];
                return false; }), others.end());
        }
        others.insert(others.end(), gen.begin(), gen.end());
        RebuildTrack(t, notes, others);
    }
private:
    struct G { GCtx c{}; std::vector<int> cents, cc[GLANES]; int vel = 0; };
    struct Hit { int key = 0, step = 0, vel = 0; double off = 0; };
    // drum feel: velocity and micro-timing of the same instrument at the same position of the bar (channel 10)
    void Drums(std::vector<Note>& notes, const Song& s, const std::vector<TempoSeg>& tm) {
        for (Note& n : notes) {
            if (n.ch != 9) continue;
            double off = 0;
            const int step = DrumStep(s, tm, n.start, off);
            std::vector<const Hit*> m;
            for (int pass = 0; pass < 3 && m.empty(); pass++)
                for (const Hit& h : hits_)
                    if (h.key == n.key && (pass == 2 || (pass == 1 ? h.step % 4 == step % 4 : h.step == step))) m.push_back(&h);
            if (m.empty()) continue;
            const Hit& h = *m[std::uniform_int_distribution<size_t>(0, m.size() - 1)(rng_)];
            const uint32_t len = n.end - n.start;
            const double at = TickToMs(tm, s.ppq, n.start) - off;                 // grid line
            n.start = MsToTick(tm, s.ppq, std::max(0.0, at + off + (h.off - off) * k_));
            n.end = n.start + len;
            n.vel = (uint8_t)Clamp(RoundI(n.vel + (h.vel - n.vel) * k_), 1, 127);
        }
    }
    std::vector<G> lib_;
    std::vector<Hit> hits_;
    double k_;
    int lo_ = 20, hi_ = 28;              // libraries saved without "@R" are sitar libraries
    bool drum_ = false, hasBend_ = false, hasVel_ = false, hasCC_[GLANES] = {};
    std::mt19937 rng_;
};

// ------------------------------------------------------- Human Pitch / Mod / Expr
class HumanControllersFx : public IEffect {
public:
    HumanControllersFx(double drift, double vib, double scoop, int scoopMode, double glide, double fall,
                       int modMax, double longMs, double exprPct, unsigned seed)
        : drift_(std::max(0.0, drift)), vib_(std::max(0.0, vib)), scoop_(std::max(0.0, scoop)),
          mode_(Clamp(scoopMode, 0, 3)), glide_(std::max(0.0, glide)), fall_(std::max(0.0, fall)),
          mod_(Clamp(modMax, 0, 127)), longMs_(std::max(50.0, longMs)),
          expr_(std::min(100.0, std::max(0.0, exprPct)) / 100.0) { SeedRng(rng_, seed); }

    void Process(Track& t, const Song& s) override {
        range_ = std::min(24.0, std::max(0.5, s.bendRange));
        cfg_ = s.phrase;
        doBend_ = drift_ > 0 || vib_ > 0 || (scoop_ > 0 && mode_ > 0) || glide_ > 0 || fall_ > 0;
        doExpr_ = expr_ > 0; doMod_ = mod_ > 0;
        if (!doBend_ && !doExpr_ && !doMod_) return;

        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<TempoSeg> tempo = BuildTempoMap(s);
        std::vector<Event> gen;
        bool handled[16] = {};
        uint32_t rangeA[16] = {}, rangeB[16] = {};
        std::vector<size_t> idx;
        for (int ch = 0; ch < 16; ch++) {
            if (ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            if (idx.empty()) continue;
            std::vector<Note> cn;
            for (size_t i : idx) cn.push_back(notes[i]);
            // Plucked fretless strings: chikari / drone trigger notes far outside the melody register must not
            // break a meend or cut off the bend of the melody note they sound over.
            if (glide_ >= 45.0 && fall_ == 0.0 && (mode_ == 1 || mode_ == 2)) DropDroneNotes(cn);
            handled[ch] = true;
            GenChannel(ch, cn, s.ppq, tempo, gen, rangeA[ch], rangeB[ch]);
        }
        std::vector<Event> kept;
        for (const Event& e : others) {
            if (e.IsChannel() && handled[e.status & 0x0F]) {
                const int ch = e.status & 0x0F;
                if (e.tick >= rangeA[ch] && e.tick <= rangeB[ch]) {
                    int hi = e.status & 0xF0;
                    if (doBend_ && hi == 0xE0) continue;
                    if (hi == 0xB0 && ((doExpr_ && e.d1 == 11) || (doMod_ && e.d1 == 1))) continue;
                }
            }
            kept.push_back(e);
        }
        kept.insert(kept.end(), gen.begin(), gen.end());
        RebuildTrack(t, notes, kept);
    }

private:
    // Removes notes more than 28 semitones from the median key (same register rule as the preset learner).
    static void DropDroneNotes(std::vector<Note>& cn) {
        std::vector<int> keys;
        for (const Note& n : cn) keys.push_back(n.key);
        std::sort(keys.begin(), keys.end());
        const int med = keys[keys.size() / 2];
        cn.erase(std::remove_if(cn.begin(), cn.end(),
            [med](const Note& n) { return std::abs((int)n.key - med) > 28; }), cn.end());
    }

    struct PerNote {
        double msS, msE, level, phase, delay, dipC, dipMs, exitC, exitMs, exitEnd, archC, archS, archDur, fall, modStart, modPeak;
        double vibRateMult, vibDepthMult, vibAtkMs, vibRelMs, pitchLift;
    };

    void GenChannel(int ch, const std::vector<Note>& cn, int ppq, const std::vector<TempoSeg>& tempo,
                    std::vector<Event>& out, uint32_t& ra, uint32_t& rb) {
        const uint32_t first = cn.front().start;
        uint32_t last = 0;
        for (const Note& n : cn) last = std::max(last, n.end);
        ra = first; rb = last;
        if (last <= first) return;

        std::uniform_real_distribution<double> u01(0.0, 1.0);
        Noise drift, micro, vibMod, phrase;
        drift.Init(rng_, first, last, (uint32_t)(ppq * 3));
        micro.Init(rng_, first, last, (uint32_t)std::max(1, ppq / 2));       // subtle embouchure/breath micro-drift
        vibMod.Init(rng_, first, last, (uint32_t)std::max(1, ppq));          // slow vibrato rate & depth evolution
        phrase.Init(rng_, first, last, (uint32_t)(ppq * 2));
        const double vibRate = 4.6 + 1.4 * u01(rng_);                        // base Hz (evolves per note & over time)

        const size_t N = cn.size();
        std::vector<PerNote> pn(N);
        std::vector<Phrase> ph;
        DetectPhrases(cn, ppq, cfg_, ph);
        std::vector<char> isFirst(N, 0), isLast(N, 0), isChord;
        for (const Phrase& f : ph) { isFirst[f.first] = 1; isLast[f.last] = 1; }
        DetectChordNotes(cn, tempo, ppq, isChord, 25.0);

        for (size_t i = 0; i < N; i++) {
            pn[i].msS = TickToMs(tempo, ppq, cn[i].start);
            pn[i].msE = TickToMs(tempo, ppq, cn[i].end);
        }

        const bool splitMeend    = (glide_ >= 35.0 && (mode_ == 1 || mode_ == 2));
        const bool pluckedGamaka = (glide_ >= 45.0 && fall_ == 0.0 && (mode_ == 1 || mode_ == 2));
        const double maxBendCents = range_ * 100.0;
        const double maxGlideGap  = (glide_ >= 45.0) ? 240.0 : 120.0;
        const double minGlideLen  = (glide_ >= 45.0) ? 130.0 : 200.0;
        int prevMono = -1;
        for (size_t i = 0; i < N; i++) {
            PerNote& p = pn[i];
            const double len = p.msE - p.msS;
            p.level = u01(rng_);
            p.phase = 2.0 * PI_ * u01(rng_);
            p.delay = 165.0 + 135.0 * u01(rng_);
            p.vibRateMult  = 0.88 + 0.24 * u01(rng_);
            p.vibDepthMult = 0.72 + 0.56 * u01(rng_);
            p.vibAtkMs     = 260.0 + 200.0 * u01(rng_);
            p.vibRelMs     = 110.0 + 90.0 * u01(rng_);
            p.pitchLift    = 0.6 + 0.8 * u01(rng_);                          // slight air-pressure swell lift on long notes
            p.dipC = 0; p.dipMs = 60; p.exitC = 0; p.exitMs = 0; p.exitEnd = 0;
            p.archC = 0; p.archS = 0; p.archDur = 0; p.fall = 0; p.modStart = 0; p.modPeak = 0;

            // Compute melodic interval against the previous non-simultaneous note so chords don't trigger glides/scoops.
            int interval = 0;
            if (prevMono >= 0 && (p.msS - pn[(size_t)prevMono].msS) > 25.0)
                interval = (int)cn[i].key - (int)cn[(size_t)prevMono].key;

            if (!isChord[i]) {
                if (scoop_ > 0) {
                    double rnd = 0.85 + 0.3 * u01(rng_);
                    if (mode_ == 1 && isFirst[i] && len >= 150.0) p.dipC = -scoop_ * rnd;
                    else if (mode_ == 2 && len >= (pluckedGamaka ? 260.0 : 380.0) && (isFirst[i] || interval >= 1)) p.dipC = -scoop_ * rnd;
                    else if (mode_ == 3) { p.dipC = -scoop_ * rnd; p.dipMs = 45; }
                }
                // Bidirectional meend / finger glide across connected transitions.
                const double prevGap = (prevMono >= 0) ? (p.msS - pn[(size_t)prevMono].msE) : 1e9;
                const int absInt = std::abs(interval);
                if (glide_ > 0 && prevGap <= maxGlideGap && absInt >= 1 && absInt <= 12 && len >= minGlideLen) {
                    const double gMag = std::min(maxBendCents, glide_ * (double)absInt);
                    const bool bigMove = (absInt >= 2) || (glide_ >= 35.0 && len >= (pluckedGamaka ? 160.0 : 260.0));
                    if (bigMove && gMag > std::fabs(p.dipC)) {
                        // Split the slide across the actual transition boundary (outgoing note glides into the next NoteOn).
                        if (splitMeend && prevMono >= 0 && !isLast[(size_t)prevMono]) {
                            PerNote& prevP = pn[(size_t)prevMono];
                            const double transMs = std::min(prevP.msE, p.msS);
                            const double prevSpan = transMs - prevP.msS;
                            if (prevSpan >= 130.0 && prevP.fall == 0.0) {
                                const double exitMag  = std::min(maxBendCents * 0.72, gMag * 0.58);
                                const double entryMag = std::min(maxBendCents * 0.62, gMag * 0.48);
                                prevP.exitC   = (interval > 0) ? +exitMag : -exitMag;
                                prevP.exitEnd = transMs;
                                prevP.exitMs  = std::min(prevSpan * 0.36, 95.0 + 14.0 * (double)absInt);
                                p.dipC        = (interval > 0) ? -entryMag : +entryMag;
                                p.dipMs       = std::min(len * 0.32, 60.0 + 12.0 * (double)absInt);
                            } else {
                                p.dipC  = (interval > 0) ? -gMag : +gMag;
                                p.dipMs = std::min(len * 0.35, 65.0 + 15.0 * (double)absInt);
                            }
                        } else {
                            p.dipC  = (interval > 0) ? -gMag : +gMag;
                            p.dipMs = std::min(len * 0.35, 65.0 + 15.0 * (double)absInt);
                        }
                    }
                }
                if (fall_ > 0 && isLast[i] && len >= 300.0) p.fall = fall_ * (0.7 + 0.3 * u01(rng_));
                prevMono = (int)i;
            }
            if (mod_ > 0 && len >= longMs_) {                                  // bell of modulation on long notes
                p.modStart = std::max(150.0, len * (0.36 + 0.1 * u01(rng_)));
                p.modPeak = mod_ * (0.7 + 0.3 * u01(rng_));
            }
        }

        // Plucked fretless string (Sitar / Sarod / Veena) mid-note lateral string-pull arch (andolan / gamaka)
        if (pluckedGamaka) {
            for (size_t i = 0; i < N; i++) {
                if (isChord[i]) continue;
                PerNote& p = pn[i];
                const double len = p.msE - p.msS;
                if (len < 360.0) continue;
                const double bodyStart = (p.dipC != 0.0 ? p.dipMs : 0.0) + 45.0;
                const double bodyEnd   = (p.exitC != 0.0 ? (p.exitEnd - p.exitMs - p.msS) : len) - 45.0;
                const double avail     = bodyEnd - bodyStart;
                if (avail < 180.0) continue;
                const double prob = (len >= 750.0) ? 0.65 : 0.42;
                if (u01(rng_) < prob) {
                    p.archC   = std::min(maxBendCents * 0.78, glide_ * (1.15 + 0.65 * u01(rng_)));
                    p.archDur = std::min(420.0, avail * (0.55 + 0.25 * u01(rng_)));
                    p.archS   = bodyStart + (avail - p.archDur) * (0.25 + 0.45 * u01(rng_));
                }
            }
        }

        int lastBend = -1, lastExpr = -1, lastMod = -1;
        auto emit = [&](uint32_t tick, int hi, int d1, int d2) {
            Event e; e.tick = tick; e.status = (uint8_t)(hi | ch); e.d1 = (uint8_t)d1; e.d2 = (uint8_t)d2;
            out.push_back(e);
        };

        // Build sample ticks: 8 ms grid PLUS every exact note start so pitch scoops/meends fire
        // immediately before NoteOn (Priority 2 < 3) instead of glitching 8-15 ms after NoteOn.
        std::vector<uint32_t> ticks;
        for (uint32_t tk = first; tk < last; tk += StepTicksAt(tempo, ppq, tk, 8.0)) ticks.push_back(tk);
        for (const Note& n : cn) if (n.start >= first && n.start < last) ticks.push_back(n.start);
        std::sort(ticks.begin(), ticks.end());
        ticks.erase(std::unique(ticks.begin(), ticks.end()), ticks.end());

        size_t nxt = 0;
        double vibPhase = 0.0, prevMs = TickToMs(tempo, ppq, first);
        for (uint32_t tk : ticks) {
            while (nxt < N && cn[nxt].start <= tk) nxt++;
            int cur = -1;
            for (size_t j = nxt, c = 0; j > 0 && c < 16; j--, c++)
                if (cn[j - 1].end > tk) { cur = (int)(j - 1); break; }

            const double ms = TickToMs(tempo, ppq, tk);
            const double dtSec = std::max(0.0, (ms - prevMs) / 1000.0);
            prevMs = ms;
            const double vm = vibMod.At(tk);
            double ramp = 0, wave = 0, frac = 0, gesture = 0, modv = 0, swellPitch = 0;
            if (cur >= 0) {
                const PerNote& p = pn[cur];
                const double len = p.msE - p.msS, el = ms - p.msS;
                frac = C01(el / std::max(1.0, len));
                // Evolving vibrato: rate drifts organically with vm and per-note personality; depth breathes asymmetrically.
                const double instRate = vibRate * p.vibRateMult * (1.0 + 0.09 * vm + 0.06 * std::sin(PI_ * frac));
                vibPhase += 2.0 * PI_ * instRate * dtSec;
                if (vib_ > 0 && len >= longMs_) {
                    const double depthBreath = p.vibDepthMult * (1.0 + 0.22 * vm);
                    ramp = Ease(C01((el - p.delay) / p.vibAtkMs)) * C01((p.msE - ms) / p.vibRelMs) * depthBreath;
                }
                const double ph = vibPhase + p.phase;
                wave = std::sin(ph) + 0.10 * std::sin(2.0 * ph + 0.45);      // subtle asymmetric vocal/wind vibrato shape
                // Subtle air-pressure -> pitch coupling on sustained wind notes (lift gently mid-note, settle slightly at tail)
                if (len >= 320.0 && (drift_ > 0 || vib_ > 0)) {
                    const double baseLift = std::min(6.0, 0.35 * drift_ + 0.15 * vib_);
                    swellPitch = baseLift * p.pitchLift * (std::sin(PI_ * std::pow(frac, 0.85)) - 0.55 * frac * frac);
                }
                if (p.dipC != 0.0 && el < p.dipMs) gesture += p.dipC * (1.0 - Ease(el / p.dipMs));
                if (p.archC != 0.0 && p.archDur > 0.0 && el > p.archS && el < p.archS + p.archDur) { double u = C01((el - p.archS) / p.archDur); gesture += p.archC * std::pow(std::sin(PI_ * u), 1.3); }
                if (p.exitC != 0.0 && p.exitMs > 0.0 && ms > p.exitEnd - p.exitMs) { double x = C01((ms - (p.exitEnd - p.exitMs)) / p.exitMs); gesture += p.exitC * Ease(x); }
                if (p.fall > 0 && ms > p.msE - 140.0) { double x = C01((ms - (p.msE - 140.0)) / 140.0); gesture -= p.fall * x * x; }
                if (p.modPeak > 0 && el >= p.modStart) {
                    double u = el - p.modStart;
                    if (u < 90.0) modv = p.modPeak * Ease(u / 90.0);
                    else { double rem = len - p.modStart - 90.0; modv = rem > 1.0 ? p.modPeak * (0.5 + 0.5 * std::cos(PI_ * C01((u - 90.0) / rem))) : 0.0; }
                }
            }
            if (doBend_) {
                const double driftVal = drift_ * (0.72 * drift.At(tk) + 0.28 * micro.At(tk));
                double cents = driftVal + swellPitch + vib_ * ramp * wave + gesture;
                int v = Clamp(RoundI(8192.0 + cents * 8192.0 / (range_ * 100.0)), 0, 16383);
                const bool moving = std::fabs(gesture) > 0.5 || std::fabs(cents) > 40.0;
                const int thresh = moving ? 1 : (cur >= 0 ? 4 : 14);         // preserve subtle wind fluctuations while playing
                if (lastBend < 0 || std::abs(v - lastBend) >= thresh) { emit(tk, 0xE0, v & 0x7F, v >> 7); lastBend = v; }
            }
            if (doExpr_ && (cur >= 0 || lastExpr < 0)) {
                double level = 0.55 * 0.5 * (1.0 + phrase.At(tk)) + 0.45 * (cur >= 0 ? pn[cur].level : 0.5);
                double drop = 127.0 * expr_ * level * (1.0 - 0.35 * std::sin(PI_ * frac));
                int v = Clamp(RoundI(127.0 - drop), 1, 127);
                if (v != lastExpr) { emit(tk, 0xB0, 11, v); lastExpr = v; }
            }
            if (doMod_) {
                int v = Clamp(RoundI(modv), 0, 127);
                if (v != lastMod) { emit(tk, 0xB0, 1, v); lastMod = v; }
            }
        }
        if (doBend_ && lastBend != 8192) emit(last, 0xE0, 0, 64);        // leave the channel neutral
        if (doMod_  && lastMod != 0)     emit(last, 0xB0, 1, 0);
        if (doExpr_ && lastExpr != 127)  emit(last, 0xB0, 11, 127);
    }

    double drift_, vib_, scoop_; int mode_; double glide_, fall_; int mod_; double longMs_, expr_;
    double range_ = 2.0; PhraseCfg cfg_;
    bool doBend_ = false, doExpr_ = false, doMod_ = false;
    std::mt19937 rng_;
};

// ------------------------------------------------- Breath & Phrase Dynamics
class BreathFx : public IEffect {
public:
    BreathFx(double depthPct, double arcPct, double pulsePct, double turbPct, double gapMs, double gapDipPct,
             double velArc, int output, unsigned seed, double floorPct = 0.0)
        : depth_(std::min(100.0, std::max(0.0, depthPct)) / 100.0),
          arc_(std::min(100.0, std::max(0.0, arcPct)) / 100.0),
          pulse_(std::min(100.0, std::max(0.0, pulsePct)) / 100.0),
          turb_(std::min(100.0, std::max(0.0, turbPct)) / 100.0),
          gap_(std::max(0.0, gapMs)), gapDip_(std::min(100.0, std::max(0.0, gapDipPct)) / 100.0),
          floor_(std::min(100.0, std::max(0.0, floorPct)) / 100.0),
          velArc_(std::max(0.0, velArc)), output_(Clamp(output, 1, 6)) { SeedRng(rng_, seed); }

    void Process(Track& t, const Song& s) override {
        int ccs[2] = {}, ncc = 0;
        ResolveOutputCCs(output_, ccs, ncc);
        const bool doCC = depth_ > 0 && ncc > 0;
        if (!doCC && gap_ <= 0 && velArc_ <= 0) return;
        cfg_ = s.phrase;

        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<TempoSeg> tempo = BuildTempoMap(s);
        std::vector<Event> gen;
        bool handled[16] = {};
        uint32_t rangeA[16] = {}, rangeB[16] = {};
        std::vector<size_t> idx;
        std::uniform_real_distribution<double> u01(0.0, 1.0);
        for (int ch = 0; ch < 16; ch++) {
            if (ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            if (idx.empty()) continue;
            std::vector<Note> cn;
            for (size_t i : idx) cn.push_back(notes[i]);
            std::vector<Phrase> ph;
            DetectPhrases(cn, s.ppq, cfg_, ph);

            if (velArc_ > 0) {                                                // phrase-shaped velocities
                for (const Phrase& f : ph)
                    for (size_t i = f.first; i <= f.last; i++) {
                        double x = C01((double)(cn[i].start - f.t0) / (double)std::max<uint32_t>(1, f.t1 - f.t0));
                        double a = std::sin(PI_ * std::pow(x, 1.2)) - 0.7 * x * x * x - 0.45;   // zero-mean: start low, peak mid, end lowest
                        double v = notes[idx[i]].vel + velArc_ * a + (u01(rng_) - 0.5) * velArc_ * 0.4;
                        notes[idx[i]].vel = (uint8_t)Clamp(RoundI(v), 1, 127);
                    }
            }
            if (gap_ > 0) TrimForBreaths(notes, idx, cn, ph, s.ppq, tempo);   // modifies note ends and updates ph[p].t1
            if (doCC) {
                cn.clear();
                for (size_t i : idx) cn.push_back(notes[i]);
                handled[ch] = true;
                GenChannel(ch, cn, ph, s.ppq, tempo, ccs, ncc, gen, rangeA[ch], rangeB[ch]);
            }
        }
        std::vector<Event> kept;
        for (const Event& e : others) {
            if (e.IsChannel() && handled[e.status & 0x0F] && (e.status & 0xF0) == 0xB0) {
                const int ch = e.status & 0x0F;
                if (e.tick >= rangeA[ch] && e.tick <= rangeB[ch]) {
                    bool match = false;
                    for (int k = 0; k < ncc; k++) if (e.d1 == ccs[k]) match = true;
                    if (match) continue;
                }
            }
            kept.push_back(e);
        }
        kept.insert(kept.end(), gen.begin(), gen.end());
        RebuildTrack(t, notes, kept);
    }

private:
    void TrimForBreaths(std::vector<Note>& notes, const std::vector<size_t>& idx, const std::vector<Note>& cn,
                        std::vector<Phrase>& ph, int ppq, const std::vector<TempoSeg>& tempo) {
        for (size_t p = 0; p + 1 < ph.size(); p++) {
            Note& n = notes[idx[ph[p].last]];
            const uint32_t nextStart = cn[ph[p + 1].first].start;
            const double msS = TickToMs(tempo, ppq, n.start), msE = TickToMs(tempo, ppq, n.end);
            const double msNext = TickToMs(tempo, ppq, nextStart);
            if (msNext - msE >= gap_) continue;                   // there is already a breath
            double newEnd = msNext - gap_;
            double minEnd = msS + std::max(60.0, 0.55 * (msE - msS));
            newEnd = std::max(newEnd, minEnd);
            if (newEnd < msE) {
                n.end = std::max(n.start + 1, MsToTick(tempo, ppq, newEnd));
                ph[p].t1 = std::max(ph[p].t0 + 1, n.end);         // keep phrase end tick in sync with trimmed note
            }
        }
    }

    // Wind-controller per-note loudness envelope (0..1):
    // Connected short/medium legato notes flow continuously along the phrase arc without pumping;
    // long sustained notes (>= 400 ms) get a natural mid-note bell swell and end-of-note breath taper.
    double Pulse(double el, double len, bool slurred, bool nextSlurred,
                 double atkScale = 1.0, double swellExp = 0.92, double atkFloorBias = 0.0) const {
        const double p = pulse_;
        if (p <= 0.0) return 1.0;
        const double x = C01(el / std::max(1.0, len));
        // Duration weight: 0 for short notes (<= 260 ms), smoothly ramps to 1 by 680 ms.
        const double durW = C01((len - 260.0) / 420.0);
        if (len < 160.0) {
            const double arch = 0.94 + 0.06 * std::sin(PI_ * x);
            return 1.0 - p * (1.0 - arch);
        }
        const double baseAtk = slurred ? std::min(22.0, len * 0.08) : std::min(50.0 * p, len * 0.15);
        const double atkMs = std::min(len * 0.28, baseAtk * atkScale);
        const double atkFloor = C01((slurred ? (1.0 - 0.04 * p) : (1.0 - 0.14 * p)) + atkFloorBias);
        double env = 1.0;
        if (atkMs > 1.0 && el < atkMs) {
            env = atkFloor + (1.0 - atkFloor) * Ease(el / atkMs);
        } else {
            const double swellAmt = (0.06 + 0.14 * durW);
            const double swell = std::sin(PI_ * std::pow(x, swellExp));
            const double body  = (1.0 - swellAmt) + swellAmt * swell;
            // Suppress end-of-note volume drop when slurring straight into the next note on short/medium notes
            const double tailDepth = nextSlurred ? (0.16 * durW) : (0.10 + 0.14 * durW);
            const double tail  = (x > 0.74) ? (1.0 - tailDepth * Ease((x - 0.74) / 0.26)) : 1.0;
            env = (1.0 - p) + p * (body * tail);
        }
        return C01(env);
    }

    void GenChannel(int ch, const std::vector<Note>& cn, const std::vector<Phrase>& ph, int ppq,
                    const std::vector<TempoSeg>& tempo, const int ccs[2], int ncc,
                    std::vector<Event>& out, uint32_t& ra, uint32_t& rb) {
        const uint32_t first = cn.front().start;
        uint32_t last = 0;
        int lo = 127, hi = 0;
        for (const Note& n : cn) { last = std::max(last, n.end); lo = std::min<int>(lo, n.key); hi = std::max<int>(hi, n.key); }
        ra = first; rb = last;
        if (last <= first) return;

        Noise fast; fast.Init(rng_, first, last, (uint32_t)std::max(1, ppq / 8));
        Noise mid;  mid.Init(rng_, first, last, (uint32_t)std::max(1, ppq / 4));   // diaphragm breath ripple
        Noise wave; wave.Init(rng_, first, last, (uint32_t)std::max(1, ppq / 2));  // organic air-pressure drift
        // Independent noise layers for CC2 when Output == 6 (separate CC11 & CC2 curves)
        const bool separateCC2 = (output_ == 6);
        std::mt19937 brRng(rng_() ^ 0x9E3779B9u);
        Noise brFast, brMid, brWave;
        if (separateCC2) {
            brFast.Init(brRng, first, last, (uint32_t)std::max(1, ppq / 8));
            brMid.Init(brRng, first, last, (uint32_t)std::max(1, ppq / 4));
            brWave.Init(brRng, first, last, (uint32_t)std::max(1, ppq / 2));
        }
        std::uniform_real_distribution<double> u01(0.0, 1.0);

        const size_t N = cn.size();
        std::vector<int> phraseOf(N, 0);
        std::vector<double> pMs0(ph.size()), pMs1(ph.size());
        for (size_t p = 0; p < ph.size(); p++) {
            for (size_t i = ph[p].first; i <= ph[p].last; i++) phraseOf[i] = (int)p;
            pMs0[p] = TickToMs(tempo, ppq, ph[p].t0);
            pMs1[p] = TickToMs(tempo, ppq, ph[p].t1);
        }
        std::vector<double> msS(N), msE(N), pitchN(N);
        std::vector<double> atkScale(N), swellExp(N), atkBias(N), noteGain(N), tremPhase(N);
        std::vector<char> slurred(N, 0), nextSlurred(N, 0);
        double runEnd = -1e18;
        for (size_t i = 0; i < N; i++) {
            msS[i] = TickToMs(tempo, ppq, cn[i].start);
            msE[i] = TickToMs(tempo, ppq, cn[i].end);
            pitchN[i] = hi > lo ? (double)(cn[i].key - lo) / (double)(hi - lo) : 0.5;
            slurred[i] = (i > 0 && (msS[i] - runEnd) <= 55.0) ? 1 : 0;
            runEnd = std::max(runEnd, msE[i]);
            // Per-note articulation & chiff personality so repeated notes never share an identical curve
            atkScale[i]  = 0.72 + 0.60 * u01(rng_);
            swellExp[i]  = 0.78 + 0.32 * u01(rng_);
            atkBias[i]   = (u01(rng_) - 0.5) * 0.08 * pulse_;
            noteGain[i]  = 1.0 + (u01(rng_) - 0.5) * 0.10 * std::max(0.25, turb_);
            tremPhase[i] = 2.0 * PI_ * u01(rng_);
        }
        for (size_t i = 0; i + 1 < N; i++) {
            nextSlurred[i] = ((msS[i + 1] - msE[i]) <= 55.0 && phraseOf[i + 1] == phraseOf[i]) ? 1 : 0;
        }

        auto emit = [&](uint32_t tick, int d1, int d2) {
            Event e; e.tick = tick; e.status = (uint8_t)(0xB0 | ch); e.d1 = (uint8_t)d1; e.d2 = (uint8_t)d2;
            out.push_back(e);
        };
        // Realistic wind-controller headroom: when Depth floor % is raised, top peaks ease down
        // from 127 toward ~105 (matching real wind controllers) and deep breath gaps can reach 0.
        const double ceiling = 127.0 - 22.0 * floor_;
        const int minCC = (floor_ >= 0.5 && gapDip_ >= 0.6) ? 0 : 1;
        auto toCC = [&](double level, bool isRest) {
            const double scaled = ceiling * (1.0 - depth_ * (1.0 - C01(level)));
            return Clamp(RoundI(scaled), isRest ? minCC : 1, 127);
        };

        double lastLvl = 0.75;
        auto startLevel = [&](size_t i) {
            const size_t pi = (size_t)phraseOf[i];
            const double x = C01((msS[i] - pMs0[pi]) / std::max(1.0, pMs1[pi] - pMs0[pi]));
            const double arc = std::sin(PI_ * std::pow(x, 1.25));
            const double lp = C01(0.55 + 0.45 * arc + 0.18 * (pitchN[i] - 0.5));
            return (1.0 - arc_ * 0.55 * (1.0 - lp)) * Pulse(0.0, msE[i] - msS[i], slurred[i] != 0, nextSlurred[i] != 0,
                                                             atkScale[i], swellExp[i], atkBias[i]) * noteGain[i];
        };
        struct Samp { uint32_t tk; double level, air, exprWave; bool played; };
        std::vector<Samp> smp;
        bool any = false;
        size_t nxt = 0;
        for (uint32_t tk = first; tk < last; tk += StepTicksAt(tempo, ppq, tk, 8.0)) {
            while (nxt < N && cn[nxt].start <= tk) nxt++;
            int cur = -1;
            for (size_t j = nxt, c = 0; j > 0 && c < 16; j--, c++)
                if (cn[j - 1].end > tk) { cur = (int)(j - 1); break; }
            const double ms = TickToMs(tempo, ppq, tk);

            double level = 0.85, el = 0;
            const bool played = cur >= 0;
            if (cur < 0) {
                if (nxt == 0) { cur = 0; }
                else if (nxt >= N) continue;
                else {
                    double restStart = 0;
                    for (size_t j = nxt, c = 0; j > 0 && c < 16; j--, c++) restStart = std::max(restStart, msE[j - 1]);
                    const double rest = msS[nxt] - restStart;
                    const bool pb = phraseOf[nxt] != phraseOf[nxt - 1];
                    const double dip = gapDip_ * (pb ? 1.0 : 0.6);
                    if (rest < 60.0 || dip <= 0) {
                        if (any) continue;
                    } else {
                        const double fall = std::min(280.0, 0.5 * rest);
                        const double lead = std::min(180.0, 0.35 * rest);
                        const double sink = Ease(C01((ms - restStart) / std::max(20.0, fall)));
                        const double low  = lastLvl + ((1.0 - dip) - lastLvl) * sink;
                        const double r    = C01((msS[nxt] - ms) / std::max(20.0, lead));
                        level = low * r + startLevel(nxt) * (1.0 - r);
                    }
                }
            }
            if (cur >= 0) {
                const size_t pi = (size_t)phraseOf[cur];
                double x = C01((ms - pMs0[pi]) / std::max(1.0, pMs1[pi] - pMs0[pi]));
                double arc = std::sin(PI_ * std::pow(x, 1.25));
                double lp = C01(0.55 + 0.45 * arc + 0.18 * (pitchN[cur] - 0.5));
                double lPhrase = 1.0 - arc_ * 0.55 * (1.0 - lp);
                el = ms - msS[cur];
                const double noteLen = msE[cur] - msS[cur];
                level = lPhrase * Pulse(el, noteLen, slurred[cur] != 0, nextSlurred[cur] != 0,
                                        atkScale[cur], swellExp[cur], atkBias[cur]) * noteGain[cur];
                lastLvl = level;
            }
            // Multi-rate organic air-pressure fluctuation: slow drift + diaphragm ripple + fast breath turbulence + chiff
            const double sustW = (cur >= 0) ? C01((msE[cur] - msS[cur] - 350.0) / 350.0) : 0.0;
            const double breathTrem = (cur >= 0 && sustW > 0.0) ? 0.035 * sustW * std::sin(2.0 * PI_ * 4.7 * ms / 1000.0 + tremPhase[cur]) : 0.0;
            double exprWave = 0.0, air = 0.0;
            if (cur >= 0) {
                if (separateCC2) {
                    const double nLen = std::max(1.0, msE[cur] - msS[cur]);
                    const double nx = C01(el / nLen);
                    // Smooth macro Expression contour (CC11)
                    exprWave = turb_ * (0.08 * wave.At(tk));
                    // Distinct Breath contour (CC2): sharper chiff attack, stronger air swell & independent turbulence
                    const double chiffAtk = 0.22 * std::exp(-std::max(0.0, el) / 32.0);
                    const double airSwell = 0.14 * std::sin(PI_ * std::pow(nx, 0.85)) - 0.07;
                    air = turb_ * (0.16 * brWave.At(tk) + 0.14 * brMid.At(tk) + 0.10 * brFast.At(tk) + breathTrem) + pulse_ * (chiffAtk + airSwell);
                } else {
                    exprWave = turb_ * (0.14 * wave.At(tk) + 0.08 * mid.At(tk) + 0.04 * fast.At(tk) + breathTrem);
                    const double chiffEnv = (0.08 + 0.06 * noteGain[cur]) * std::exp(-std::max(0.0, el) / (38.0 + 18.0 * atkScale[cur]));
                    air = turb_ * (0.11 * wave.At(tk) + 0.07 * mid.At(tk) + 0.05 * fast.At(tk) + chiffEnv + breathTrem);
                }
            }
            smp.push_back(Samp{ tk, level, air, exprWave, played });
            any = true;
        }

        std::vector<double> lv; lv.reserve(smp.size());
        double hiL = 0;
        if (floor_ > 0) for (const Samp& q : smp) if (q.played) { lv.push_back(q.level); hiL = std::max(hiL, q.level); }
        if (floor_ > 0 && lv.size() > 8) {
            std::sort(lv.begin(), lv.end());
            const double loL = lv[(size_t)((double)lv.size() * 0.03)];
            if (hiL - loL > 1e-3)
                for (Samp& q : smp) {
                    // Wind-controller response curve: centers median around ~45-52 while keeping phrase & reed dynamics balanced
                    const double norm = C01((q.level - loL) / (hiL - loL));
                    const double st = 0.16 + 0.68 * std::pow(norm, 1.35);
                    q.level = (1.0 - floor_) * q.level + floor_ * st;
                }
        }
        int lastV[2] = { -1, -1 };
        for (const Samp& q : smp) {
            for (int k = 0; k < ncc; k++) {
                const int cc = ccs[k];
                const double valLvl = (cc == 2)
                    ? (q.level * (1.0 - 0.15 * turb_) + q.air)
                    : (q.level + q.exprWave);
                const int v = toCC(valLvl, !q.played);
                if (v != lastV[k]) { emit(q.tk, cc, v); lastV[k] = v; }
            }
        }
        const uint32_t resetTick = last + (uint32_t)std::max(1, ppq / 4);
        for (int k = 0; k < ncc; k++) {
            const int neutral = (ccs[k] == 74) ? 64 : ((ccs[k] == 7) ? 100 : 127);
            if (lastV[k] != neutral) emit(resetTick, ccs[k], neutral);
        }
    }

    double depth_, arc_, pulse_, turb_, gap_, gapDip_, floor_, velArc_;
    int output_;
    PhraseCfg cfg_;
    std::mt19937 rng_;
};

// ----------------------------------------------------------------- Strum / Guitar Accompaniment
class StrumFx : public IEffect {
public:
    StrumFx(double spreadMs, int dir, double windowMs, double taperPct, double randMs, unsigned seed,
            int pattern = 0, double minHoldMs = 420.0, double upVelPct = 78.0, double gatePct = 85.0)
        : spread_(std::max(0.0, spreadMs)), dir_(Clamp(dir, 1, 3)), win_(std::max(1.0, windowMs)),
          taper_(std::min(100.0, std::max(0.0, taperPct)) / 100.0), rand_(std::max(0.0, randMs)),
          pattern_(Clamp(pattern, 0, 6)), minHoldMs_(std::max(100.0, minHoldMs)),
          upVel_(std::max(0.30, std::min(1.20, upVelPct / 100.0))),
          gate_(std::max(0.25, std::min(1.00, gatePct / 100.0))) { SeedRng(rng_, seed); }

    void Process(Track& t, const Song& s) override {
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        if (notes.empty()) return;
        std::vector<TempoSeg> tm = BuildTempoMap(s);
        std::uniform_real_distribution<double> u01(0.0, 1.0);
        bool flip = false;
        // Human feel. "Random (ms)" sets how much; 0 = perfectly even. The seed decides every random choice below.
        const double rs = rand_ / 3.0, rv = std::min(1.5, rs);
        auto jit = [&]() { return rs > 0 ? (u01(rng_) - 0.5) * 3.0 * rand_ : 0.0; };            // stroke onset +/- 1.5 x Random ms
        auto vj = [&]() { return rs > 0 ? 1.0 + (u01(rng_) - 0.5) * 0.24 * rv : 1.0; };         // string loudness +/- 12 %
        auto spreadK = [&]() { return rs > 0 ? 1.0 + (u01(rng_) - 0.5) * 0.5 * rv : 1.0; };    // each stroke rolls faster / slower (+/- 25 %)
        // An up-stroke (order is high -> low) hits the top strings: the lowest one or two are left out, sometimes one more.
        auto thinUp = [&](std::vector<Note>& o) {
            size_t drop = o.size() >= 6 ? 2 : (o.size() >= 5 ? 1 : 0);
            if (rs > 0 && o.size() - drop >= 4 && u01(rng_) < 0.35 * rv) drop++;
            o.resize(o.size() - drop);
        };

        struct Step { int kind; double accent; double gateMul; };
        // kind: 0 = rest, 1 = Downstroke, 2 = Upstroke, 3 = Bass/Low-half Down, 4 = Arpeggio pick
        static const Step patFolk[16] = {
            {1, 1.00, 1.0}, {0,0,0}, {0,0,0}, {0,0,0}, {1, 0.88, 1.0}, {0,0,0}, {2, 0.82, 1.0}, {0,0,0},
            {0,0,0}, {0,0,0}, {2, 0.84, 1.0}, {0,0,0}, {1, 0.92, 1.0}, {0,0,0}, {2, 0.78, 1.0}, {0,0,0}
        };
        static const Step patRock[16] = {
            {1, 1.00, 0.95}, {0,0,0}, {2, 0.72, 0.80}, {0,0,0}, {1, 0.94, 0.95}, {0,0,0}, {2, 0.76, 0.80}, {0,0,0},
            {1, 0.90, 0.95}, {0,0,0}, {2, 0.72, 0.80}, {0,0,0}, {1, 0.96, 0.95}, {0,0,0}, {2, 0.78, 0.85}, {0,0,0}
        };
        static const Step patArp[16] = {
            {4, 1.00, 1.0}, {0,0,0}, {4, 0.84, 1.0}, {0,0,0}, {4, 0.90, 1.0}, {0,0,0}, {4, 0.82, 1.0}, {0,0,0},
            {4, 0.94, 1.0}, {0,0,0}, {4, 0.84, 1.0}, {0,0,0}, {4, 0.88, 1.0}, {0,0,0}, {4, 0.80, 1.0}, {0,0,0}
        };
        static const Step patFill[16] = {
            {1, 1.00, 1.0}, {0,0,0}, {0,0,0}, {2, 0.74, 0.85}, {0,0,0}, {0,0,0}, {1, 0.92, 0.95}, {0,0,0},
            {2, 0.78, 0.85}, {0,0,0}, {1, 0.86, 0.85}, {2, 0.72, 0.80}, {0,0,0}, {0,0,0}, {1, 0.94, 1.0}, {0,0,0}
        };
        static const Step patWaltz[12] = {
            {3, 1.00, 1.0}, {0,0,0}, {0,0,0}, {0,0,0}, {1, 0.86, 0.95}, {0,0,0}, {2, 0.74, 0.90}, {0,0,0},
            {1, 0.82, 0.95}, {0,0,0}, {2, 0.72, 0.90}, {0,0,0}
        };
        static const Step patTight[16] = {
            {1, 1.00, 0.75}, {0,0,0}, {2, 0.68, 0.55}, {0,0,0}, {1, 0.95, 0.75}, {0,0,0}, {2, 0.72, 0.55}, {1, 0.56, 0.45},
            {1, 0.90, 0.75}, {0,0,0}, {2, 0.68, 0.55}, {0,0,0}, {1, 0.98, 0.75}, {0,0,0}, {2, 0.72, 0.55}, {2, 0.56, 0.45}
        };

        std::vector<Note> outNotes;
        outNotes.reserve(notes.size() * 2);
        std::vector<size_t> idx;

        for (int ch = 0; ch < 16; ch++) {
            ChannelNotes(notes, ch, idx);
            if (idx.empty()) continue;
            if (ch == 9) {
                for (size_t id : idx) outNotes.push_back(notes[id]);
                continue;
            }

            size_t i = 0;
            while (i < idx.size()) {
                const uint32_t tk0 = notes[idx[i]].start;
                const double s0 = TickToMs(tm, s.ppq, tk0);
                size_t j = i + 1;
                while (j < idx.size() && TickToMs(tm, s.ppq, notes[idx[j]].start) - s0 <= win_) j++;
                const size_t m = j - i;
                if (m < 2) {
                    outNotes.push_back(notes[idx[i]]);
                    i = j;
                    continue;
                }

                // Sort chord notes low -> high by pitch
                std::vector<Note> chord;
                chord.reserve(m);
                uint32_t maxEndTk = 0;
                for (size_t k = i; k < j; k++) {
                    chord.push_back(notes[idx[k]]);
                    maxEndTk = std::max(maxEndTk, notes[idx[k]].end);
                }
                std::sort(chord.begin(), chord.end(), [](const Note& a, const Note& b) { return a.key < b.key; });

                // Cap chord span at the start of the next chord/note so rhythmic strums never bleed into the next harmony
                uint32_t chordEndTk = maxEndTk;
                if (j < idx.size() && notes[idx[j]].start > tk0) chordEndTk = std::min(chordEndTk, notes[idx[j]].start);
                const double chordDurMs = TickToMs(tm, s.ppq, chordEndTk) - s0;

                auto emitStrum = [&](uint32_t strokeTk, uint32_t strokeEndTk, bool down, bool lowHalf, double accent, double gateMul) {
                    const double baseMs = std::max(0.0, TickToMs(tm, s.ppq, strokeTk) + jit());
                    const double endMs  = TickToMs(tm, s.ppq, strokeEndTk);
                    const double spanMs = std::max(25.0, endMs - baseMs);
                    const double effGate = std::max(0.25, std::min(1.0, gate_ * gateMul));
                    const double noteEndMs = baseMs + std::max(30.0, spanMs * effGate);
                    const uint32_t noteEndTk = std::max(strokeTk + 2, std::min(strokeEndTk, MsToTick(tm, s.ppq, noteEndMs)));

                    std::vector<Note> order = chord;
                    if (lowHalf && order.size() > 2) order.resize(std::max<size_t>(2, (order.size() + 1) / 2));
                    if (!down) { std::reverse(order.begin(), order.end()); thinUp(order); }
                    const double strSpread = (down ? spread_ : (spread_ * 0.82)) * spreadK();
                    const double dirVel = down ? 1.0 : upVel_;

                    for (size_t k = 0; k < order.size(); k++) {
                        Note n = order[k];
                        const double delay = (double)k * strSpread + (k > 0 ? rand_ * u01(rng_) : 0.0);
                        uint32_t ns = MsToTick(tm, s.ppq, baseMs + delay);
                        if (k > 0 && strSpread > 0.0 && ns < strokeTk + (uint32_t)k) ns = strokeTk + (uint32_t)k;
                        n.start = ns;
                        n.end   = std::max(ns + 2, noteEndTk);
                        const double tap = (order.size() > 1) ? (1.0 - taper_ * (double)k / (double)(order.size() - 1)) : 1.0;
                        const double jitter = vj();
                        n.vel = (uint8_t)Clamp(RoundI((double)n.vel * accent * dirVel * tap * jitter), 1, 127);
                        outNotes.push_back(n);
                    }
                };

                if (pattern_ == 0 || chordDurMs < minHoldMs_) {
                    // Single strum anchored cleanly to s0
                    const bool down = (dir_ == 1) || (dir_ == 3 && !flip);
                    flip = !flip;
                    std::vector<Note> order = chord;
                    if (!down) { std::reverse(order.begin(), order.end()); thinUp(order); }
                    const double strSpread = (down ? spread_ : (spread_ * 0.85)) * spreadK();
                    const double sj = jit();
                    const double dirVel = down ? 1.0 : upVel_;
                    for (size_t k = 0; k < order.size(); k++) {
                        Note n = order[k];
                        const uint32_t origLen = std::max<uint32_t>(2, n.end - n.start);
                        const double delay = (double)k * strSpread + (k > 0 ? rand_ * u01(rng_) : 0.0);
                        uint32_t ns = MsToTick(tm, s.ppq, std::max(0.0, s0 + sj + delay));
                        if (k > 0 && strSpread > 0.0 && ns < tk0 + (uint32_t)k) ns = tk0 + (uint32_t)k;
                        n.start = ns;
                        if (n.end <= n.start + 1) n.end = n.start + std::max<uint32_t>(2, origLen / 2);
                        const double tap = (order.size() > 1) ? (1.0 - taper_ * (double)k / (double)(order.size() - 1)) : 1.0;
                        n.vel = (uint8_t)Clamp(RoundI((double)n.vel * dirVel * tap * vj()), 1, 127);
                        outNotes.push_back(n);
                    }
                } else {
                    // Rhythmic Strum / Accompaniment Pattern Generator across [tk0, chordEndTk)
                    const Step* pat = patFolk; int patLen = 16;
                    switch (pattern_) {
                    case 1: pat = patFolk;  patLen = 16; break;
                    case 2: pat = patRock;  patLen = 16; break;
                    case 3: pat = patArp;   patLen = 16; break;
                    case 4: pat = patFill;  patLen = 16; break;
                    case 5: pat = patWaltz; patLen = 12; break;
                    case 6: pat = patTight; patLen = 16; break;
                    }
                    const uint32_t stepTk = (uint32_t)std::max(1, RoundI((double)s.ppq / 4.0));
                    // Collect active step positions inside [tk0, chordEndTk)
                    std::vector<std::pair<uint32_t, Step> > hits;
                    for (uint32_t stepIdx = 0; ; stepIdx++) {
                        const uint32_t tk = tk0 + stepIdx * stepTk;
                        if (tk + stepTk / 2 >= chordEndTk) break;
                        const Step& st = pat[stepIdx % (uint32_t)patLen];
                        if (st.kind != 0) hits.push_back({ tk, st });
                    }
                    if (hits.empty()) {
                        emitStrum(tk0, chordEndTk, true, false, 1.0, 1.0);
                    } else if (pattern_ == 3) {
                        // Lyrical Arpeggio Accompaniment: pick individual chord strings in a musical rolling order
                        const size_t M = chord.size();
                        for (size_t h = 0; h < hits.size(); h++) {
                            const uint32_t hTk = hits[h].first;
                            const Step& st = hits[h].second;
                            // Rolling fingerpicking sequence: bass (0), then ascending/descending upper strings
                            size_t pick = 0;
                            if (h == 0) pick = 0;
                            else {
                                const size_t cyc = (M >= 3) ? (2 * M - 2) : M;
                                const size_t pos = h % cyc;
                                pick = (pos < M) ? pos : (2 * M - 2 - pos);
                            }
                            if (dir_ == 1) pick = h % M; else if (dir_ == 2) pick = (M - 1) - (h % M);   // 1 = ascending, 2 = descending, 3 = rolling
                            Note n = chord[pick];
                            const double jitterMs = jit();
                            const uint32_t ns = MsToTick(tm, s.ppq, std::max(0.0, TickToMs(tm, s.ppq, hTk) + jitterMs));
                            // Let arpeggio notes ring smoothly until the chord ends (scaled by gate_)
                            const double ringMs = (TickToMs(tm, s.ppq, chordEndTk) - TickToMs(tm, s.ppq, ns)) * std::max(0.55, gate_);
                            const uint32_t ne = std::min(chordEndTk, std::max(ns + stepTk, MsToTick(tm, s.ppq, TickToMs(tm, s.ppq, ns) + ringMs)));
                            n.start = ns;
                            n.end   = std::max(ns + 2, ne);
                            n.vel   = (uint8_t)Clamp(RoundI((double)n.vel * st.accent * vj()), 1, 127);
                            outNotes.push_back(n);
                        }
                    } else {
                        for (size_t h = 0; h < hits.size(); h++) {
                            const uint32_t hTk = hits[h].first;
                            const uint32_t nextTk = (h + 1 < hits.size()) ? hits[h + 1].first : chordEndTk;
                            const Step& st = hits[h].second;
                            const bool lowHalf = (st.kind == 3);
                            bool down = (st.kind == 1 || st.kind == 3);
                            if (!lowHalf) { if (dir_ == 1) down = true; else if (dir_ == 2) down = false; }   // 1 = all down, 2 = all up, 3 = as written
                            double acc = st.accent;
                            if (h > 0 && rs > 0 && acc < 0.9 && u01(rng_) < 0.2 * rv) acc *= 0.45;           // a weak hit is sometimes only brushed
                            emitStrum(hTk, nextTk, down, lowHalf, acc, st.gateMul);
                        }
                    }
                }
                i = j;
            }
        }
        RebuildTrack(t, outNotes, others);
    }
private:
    double spread_; int dir_; double win_, taper_, rand_;
    int pattern_; double minHoldMs_, upVel_, gate_;
    std::mt19937 rng_;
};

// ----------------------------------------------------------------- ADSR Envelope
class AdsrFx : public IEffect {
public:
    AdsrFx(double attackMs, double decayMs, double sustainPct, double releaseMs, double depthPct, int output,
           double legatoMs, double minNoteMs, bool hold)
        : a_(std::max(0.0, attackMs)), d_(std::max(0.0, decayMs)), s_(std::min(100.0, std::max(0.0, sustainPct)) / 100.0),
          r_(std::max(0.0, releaseMs)), depth_(std::min(100.0, std::max(0.0, depthPct)) / 100.0),
          output_(Clamp(output, 1, 5)), leg_(std::max(0.0, legatoMs)),
          min_(std::max(0.0, minNoteMs)), hold_(hold) {}

    void Process(Track& t, const Song& s) override {
        int ccs[2] = {}, ncc = 0;
        ResolveOutputCCs(output_, ccs, ncc);
        const bool doCC = depth_ > 0 && ncc > 0;
        const bool doHold = hold_ && r_ > 0;
        if (!doCC && !doHold) return;

        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<TempoSeg> tempo = BuildTempoMap(s);
        std::vector<Event> gen;
        bool handled[16] = {};
        uint32_t rangeA[16] = {}, rangeB[16] = {};
        std::vector<size_t> idx;
        for (int ch = 0; ch < 16; ch++) {
            if (ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            if (idx.empty()) continue;
            std::vector<Note> cn;
            for (size_t i : idx) cn.push_back(notes[i]);
            const size_t N = cn.size();

            std::vector<PN> pn(N);
            double runEnd = -1e18;
            for (size_t i = 0; i < N; i++) {
                pn[i].s = TickToMs(tempo, s.ppq, cn[i].start);
                pn[i].e = TickToMs(tempo, s.ppq, cn[i].end);
                pn[i].flat = (pn[i].e - pn[i].s) < min_;
                pn[i].slur = i > 0 && (pn[i].s - runEnd) <= leg_;
                runEnd = std::max(runEnd, pn[i].e);
            }
            if (doHold) {
                std::vector<uint32_t> starts;
                for (const Note& n : cn) starts.push_back(n.start);
                std::sort(starts.begin(), starts.end());
                for (size_t i = 0; i < N; i++) {
                    if (pn[i].flat) continue;
                    uint32_t want = MsToTick(tempo, s.ppq, pn[i].e + r_);
                    auto it = std::lower_bound(starts.begin(), starts.end(), cn[i].end);
                    if (it != starts.end() && *it < want) want = *it;
                    if (want > notes[idx[i]].end) notes[idx[i]].end = want;
                }
            }
            if (!doCC) continue;
            handled[ch] = true;
            GenChannel(ch, cn, pn, s.ppq, tempo, others, ccs, ncc, gen, rangeA[ch], rangeB[ch]);
        }
        std::vector<Event> kept;
        for (const Event& e : others) {
            if (e.IsChannel() && handled[e.status & 0x0F] && (e.status & 0xF0) == 0xB0) {
                const int ch = e.status & 0x0F;
                if (e.tick >= rangeA[ch] && e.tick <= rangeB[ch]) {
                    bool match = false;
                    for (int k = 0; k < ncc; k++) if (e.d1 == ccs[k]) match = true;
                    if (match) continue;
                }
            }
            kept.push_back(e);
        }
        kept.insert(kept.end(), gen.begin(), gen.end());
        RebuildTrack(t, notes, kept);
    }

private:
    struct PN { double s = 0, e = 0; bool flat = false, slur = false; };

    double Env(const PN& p, double el) const {
        const double len = p.e - p.s;
        if (p.flat) return el <= len ? 1.0 : 0.0;
        if (el <= len) return Body(p, el);
        if (r_ <= 0) return 0.0;
        const double u = (el - len) / r_;
        if (u >= 1.0) return 0.0;
        return Body(p, len) * (1.0 - Ease(u));
    }
    double Body(const PN& p, double el) const {
        if (p.slur) {
            if (d_ <= 0) return s_;
            const double st = s_ + 0.5 * (1.0 - s_);
            return el < d_ ? st - (st - s_) * Ease(el / d_) : s_;
        }
        const double peak = d_ > 0 ? 1.0 : s_;
        if (a_ > 0 && el < a_) return peak * Ease(el / a_);
        const double u = el - a_;
        if (d_ > 0 && u < d_) return 1.0 - (1.0 - s_) * Ease(u / d_);
        return s_;
    }

    static int ValueAt(const std::vector<std::pair<uint32_t, int> >& c, uint32_t tick, int defVal) {
        auto it = std::upper_bound(c.begin(), c.end(), tick,
            [](uint32_t v, const std::pair<uint32_t, int>& p) { return v < p.first; });
        return it == c.begin() ? defVal : (it - 1)->second;
    }

    void GenChannel(int ch, const std::vector<Note>& cn, const std::vector<PN>& pn, int ppq, const std::vector<TempoSeg>& tempo,
                    const std::vector<Event>& others, const int ccs[2], int ncc,
                    std::vector<Event>& out, uint32_t& ra, uint32_t& rb) {
        const size_t N = cn.size();
        const uint32_t first = cn.front().start;
        uint32_t last = 0;
        for (const Note& n : cn) last = std::max(last, n.end);
        const uint32_t tail = MsToTick(tempo, ppq, TickToMs(tempo, ppq, last) + r_);
        last = std::max(last, tail);
        if (last <= first) return;
        ra = first; rb = last;

        std::vector<std::pair<uint32_t, int> > base[2];
        for (const Event& e : others)
            if (e.IsChannel() && e.Channel() == ch && (e.status & 0xF0) == 0xB0) {
                for (int k = 0; k < ncc; k++)
                    if (e.d1 == ccs[k]) base[k].push_back(std::make_pair(e.tick, (int)e.d2));
            }
        for (int k = 0; k < ncc; k++)
            std::stable_sort(base[k].begin(), base[k].end(),
                [](const std::pair<uint32_t, int>& a, const std::pair<uint32_t, int>& b) { return a.first < b.first; });

        std::vector<uint32_t> tk;
        for (uint32_t x = first; x < last; x += StepTicksAt(tempo, ppq, x, 8.0)) tk.push_back(x);
        for (const Note& n : cn) { if (n.start >= first && n.start <= last) tk.push_back(n.start); if (n.end <= last) tk.push_back(n.end); }
        for (int k = 0; k < ncc; k++) for (const auto& b : base[k]) if (b.first > first && b.first < last) tk.push_back(b.first);
        tk.push_back(last);
        std::sort(tk.begin(), tk.end()); tk.erase(std::unique(tk.begin(), tk.end()), tk.end());

        int lastV[2] = { -1, -1 };
        auto emit = [&](uint32_t tick, int cc, int v) {
            Event e; e.tick = tick; e.status = (uint8_t)(0xB0 | ch); e.d1 = (uint8_t)cc; e.d2 = (uint8_t)v; out.push_back(e);
        };
        size_t nxt = 0;
        for (uint32_t x : tk) {
            while (nxt < N && cn[nxt].start <= x) nxt++;
            const double ms = TickToMs(tempo, ppq, x);
            double lvl = 0.0, lvlFlat = 0.0;
            bool shaped = false;
            for (size_t j = nxt, c = 0; j > 0 && c < 12; j--, c++) {
                const PN& p = pn[j - 1];
                if (p.e + r_ <= ms) continue;
                const double e = Env(p, ms - p.s);
                if (p.flat) lvlFlat = std::max(lvlFlat, e);
                else { lvl = std::max(lvl, e); shaped = true; }
            }
            if (!shaped) lvl = lvlFlat;
            for (int k = 0; k < ncc; k++) {
                const int defVal = (ccs[k] == 7) ? 100 : 127;
                const double b = ValueAt(base[k], x, defVal);
                const int v = Clamp(RoundI(b * (1.0 - depth_ * (1.0 - lvl))), 1, 127);
                if (v != lastV[k]) { emit(x, ccs[k], v); lastV[k] = v; }
            }
        }
        for (int k = 0; k < ncc; k++) {
            const int defVal = (ccs[k] == 7) ? 100 : 127;
            const int v = ValueAt(base[k], last, defVal);
            if (v != lastV[k]) emit(last, ccs[k], v);
        }
    }

    double a_, d_, s_, r_, depth_;
    int output_;
    double leg_, min_;
    bool hold_;
};

// ------------------------------------------------- Phrase Tempo / Rubato (R1/R41)
class RubatoTempoFx : public IEffect {
public:
    RubatoTempoFx(double openPct, double midPct, double closePct, double depthPct, double randPct, double stepMs, unsigned seed)
        : open_(openPct), mid_(midPct), close_(closePct),
          depth_(std::min(100.0, std::max(0.0, depthPct)) / 100.0),
          rand_(std::max(0.0, randPct)), stepMs_(std::max(10.0, stepMs)) { SeedRng(rng_, seed); }

    void Process(Track& t, const Song& s) override {
        if (depth_ <= 0.0) return;
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<Note> mel;
        for (const Note& n : notes) if (n.ch != 9) mel.push_back(n);
        if (mel.empty()) return;
        std::stable_sort(mel.begin(), mel.end(), [](const Note& a, const Note& b) { return a.start < b.start; });

        std::vector<Phrase> ph;
        DetectPhrases(mel, s.ppq, s.phrase, ph);
        if (ph.empty()) return;

        std::vector<TempoSeg> tempo = BuildTempoMap(s);
        const uint32_t first = ph.front().t0;
        const uint32_t last = ph.back().t1;

        std::vector<Event> kept;
        for (const Event& e : others) {
            if (e.IsMeta() && e.d1 == 0x51 && e.tick >= first && e.tick <= last) continue;
            kept.push_back(e);
        }

        auto emitTempo = [&](uint32_t tick, uint32_t uspq) {
            Event e; e.tick = tick; e.status = 0xFF; e.d1 = 0x51;
            e.data = { (uint8_t)((uspq >> 16) & 0xFF), (uint8_t)((uspq >> 8) & 0xFF), (uint8_t)(uspq & 0xFF) };
            kept.push_back(std::move(e));
        };

        std::uniform_real_distribution<double> ur(-1.0, 1.0);
        auto scaleTarget = [&](double tgt) {
            double jitter = rand_ > 0 ? ur(rng_) * rand_ : 0.0;
            double v = 100.0 + ((tgt + jitter) - 100.0) * depth_;
            return std::max(10.0, std::min(250.0, v));
        };

        uint32_t lastUspq = 0;
        for (const Phrase& f : ph) {
            if (f.t1 <= f.t0) continue;
            const double s0 = scaleTarget(open_);
            const double s1 = scaleTarget(mid_);
            const double s2 = scaleTarget(close_);
            const double span = (double)(f.t1 - f.t0);
            for (uint32_t tk = f.t0; tk < f.t1; tk += StepTicksAt(tempo, s.ppq, tk, stepMs_)) {
                const double x = C01((double)(tk - f.t0) / span);
                double pct = 100.0;
                if (x < 1.0 / 3.0) {
                    const double u = x * 3.0;
                    pct = 100.0 + (s0 - 100.0) * std::sin(u * (PI_ * 0.5));
                } else if (x < 2.0 / 3.0) {
                    const double u = (x - 1.0 / 3.0) * 3.0;
                    pct = s0 + (s1 - s0) * Ease(u);
                } else {
                    const double u = (x - 2.0 / 3.0) * 3.0;
                    pct = s1 + (s2 - s1) * std::sin(u * (PI_ * 0.5));
                }
                const double baseBpm = 60000000.0 / UspqAt(tempo, tk);
                const double bpm = std::max(10.0, std::min(250.0, baseBpm * (pct / 100.0)));
                const uint32_t uspq = (uint32_t)std::max(240000, std::min(6000000, RoundI(60000000.0 / bpm)));
                if (uspq != lastUspq) { emitTempo(tk, uspq); lastUspq = uspq; }
            }
        }
        const uint32_t restoreUspq = (uint32_t)RoundI(UspqAt(tempo, last));
        if (lastUspq != restoreUspq) emitTempo(last, restoreUspq);
        RebuildTrack(t, notes, kept);
    }

private:
    double open_, mid_, close_, depth_, rand_, stepMs_;
    std::mt19937 rng_;
};

// ------------------------------------------------- Melodic Run Shaper (R3)
class MelodicRunFx : public IEffect {
public:
    MelodicRunFx(int minNotes, int maxStep, double maxGapMs, int dir, double altVel, double altDurPct,
                 double swellVelPct, double pitchCents, unsigned seed)
        : minN_(std::max(2, minNotes)), maxStep_(std::max(1, maxStep)), maxGap_(std::max(0.0, maxGapMs)),
          dir_(Clamp(dir, 0, 2)), altVel_(altVel), altDur_(altDurPct / 100.0),
          swellVel_(std::max(0.0, swellVelPct) / 100.0), pitchC_(pitchCents) { SeedRng(rng_, seed); }

    void Process(Track& t, const Song& s) override {
        if (altVel_ == 0 && altDur_ == 0 && swellVel_ == 0 && pitchC_ == 0) return;
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<TempoSeg> tempo = BuildTempoMap(s);
        const double bendRange = std::min(24.0, std::max(0.5, s.bendRange));
        std::uniform_real_distribution<double> u01(0.85, 1.15);

        std::vector<Event> genPB;
        std::vector<size_t> idx;
        for (int ch = 0; ch < 16; ch++) {
            if (ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            if ((int)idx.size() < minN_) continue;
            std::vector<Note> cn;
            for (size_t i : idx) cn.push_back(notes[i]);
            std::vector<char> isChord;
            DetectChordNotes(cn, tempo, s.ppq, isChord, 25.0);

            size_t i = 0;
            while (i < cn.size()) {
                if (isChord[i]) { i++; continue; }
                size_t j = i + 1;
                while (j < cn.size() && !isChord[j]) {
                    const double gap = TickToMs(tempo, s.ppq, cn[j].start) - TickToMs(tempo, s.ppq, cn[j - 1].end);
                    const int diff = (int)cn[j].key - (int)cn[j - 1].key;
                    const int adiff = std::abs(diff);
                    bool okDir = (dir_ == 0 && adiff >= 1) || (dir_ == 1 && diff > 0) || (dir_ == 2 && diff < 0);
                    if (gap > maxGap_ || adiff > maxStep_ || !okDir) break;
                    j++;
                }
                const size_t runLen = j - i;
                if ((int)runLen >= minN_) {
                    const uint32_t t0 = cn[i].start, t1 = cn[j - 1].end;
                    const double span = (double)std::max<uint32_t>(1, t1 - t0);
                    const double rndScale = u01(rng_);
                    // Pass 1 (alternating odd/even) + Pass 2 (sinusoidal velocity swell)
                    for (size_t k = 0; k < runLen; k++) {
                        Note& n = notes[idx[i + k]];
                        const double sign = (k & 1) ? -1.0 : 1.0;
                        const double frac = C01((double)(n.start - t0) / span);
                        double vel = (double)n.vel + sign * altVel_ * rndScale;
                        if (swellVel_ > 0) vel *= (1.0 + swellVel_ * std::sin(PI_ * frac));
                        n.vel = (uint8_t)Clamp(RoundI(vel), 1, 127);
                        if (altDur_ != 0.0) {
                            double dur = (double)(n.end - n.start) * (1.0 + sign * altDur_);
                            n.end = n.start + (uint32_t)std::max(1.0, std::floor(dur + 0.5));
                        }
                    }
                    // Pass 2b: optional sinusoidal Pitch Bend arch across the run
                    if (pitchC_ != 0.0 && t1 > t0) {
                        int lastPB = -1;
                        for (uint32_t tk = t0; tk < t1; tk += StepTicksAt(tempo, s.ppq, tk, 8.0)) {
                            const double frac = C01((double)(tk - t0) / span);
                            const double cents = pitchC_ * rndScale * std::sin(PI_ * frac);
                            const int v = Clamp(RoundI(8192.0 + cents * 8192.0 / (bendRange * 100.0)), 0, 16383);
                            if (v != lastPB) {
                                Event e; e.tick = tk; e.status = (uint8_t)(0xE0 | ch); e.d1 = (uint8_t)(v & 0x7F); e.d2 = (uint8_t)(v >> 7);
                                genPB.push_back(e); lastPB = v;
                            }
                        }
                        if (lastPB != 8192) {
                            Event e; e.tick = t1; e.status = (uint8_t)(0xE0 | ch); e.d1 = 0; e.d2 = 64;
                            genPB.push_back(e);
                        }
                    }
                }
                i = (runLen >= (size_t)minN_) ? j : (i + 1);
            }
        }
        others.insert(others.end(), genPB.begin(), genPB.end());
        RebuildTrack(t, notes, others);
    }

private:
    int minN_, maxStep_; double maxGap_; int dir_;
    double altVel_, altDur_, swellVel_, pitchC_;
    std::mt19937 rng_;
};

// ------------------------------------------------- Ornament / Grace Notes (Notes Gen.)
class OrnamentFx : public IEffect {
public:
    OrnamentFx(int style, int onMode, int interval, double graceMs, double minNoteMs, double velPct, double chancePct, unsigned seed)
        : style_(Clamp(style, 1, 3)), on_(Clamp(onMode, 1, 3)), interval_(Clamp(interval, -12, 12)),
          graceMs_(std::max(15.0, graceMs)), minNoteMs_(std::max(100.0, minNoteMs)),
          velScale_(std::max(0.1, velPct / 100.0)), chance_(C01(chancePct / 100.0)) { SeedRng(rng_, seed); }

    void Process(Track& t, const Song& s) override {
        if (chance_ <= 0.0 || interval_ == 0) return;
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        std::vector<TempoSeg> tempo = BuildTempoMap(s);
        std::uniform_real_distribution<double> u01(0.0, 1.0);

        std::vector<Note> added;
        std::vector<size_t> idx;
        for (int ch = 0; ch < 16; ch++) {
            if (ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            if (idx.empty()) continue;
            std::vector<Note> cn;
            for (size_t i : idx) cn.push_back(notes[i]);
            std::vector<Phrase> ph;
            DetectPhrases(cn, s.ppq, s.phrase, ph);
            std::vector<char> isFirst(cn.size(), 0), isChord;
            for (const Phrase& f : ph) isFirst[f.first] = 1;
            DetectChordNotes(cn, tempo, s.ppq, isChord, 25.0);

            // Extract the channel's active pitch-class set (scale / raga) so ornaments never invent out-of-scale notes.
            bool inScale[12] = {};
            int scaleCount = 0;
            for (const Note& x : cn) {
                if (!inScale[x.key % 12]) { inScale[x.key % 12] = true; scaleCount++; }
            }
            auto snapInScale = [&](int baseKey, int wantOffset) -> int {
                const int raw = Clamp(baseKey + wantOffset, 0, 127);
                if (scaleCount < 3) return raw;
                const int dir = (wantOffset >= 0) ? 1 : -1;
                if (std::abs(wantOffset) <= 2) {
                    // Adjacent scale degree in the requested direction (within 4 semitones)
                    for (int s_ = 1; s_ <= 4; s_++) {
                        const int cand = baseKey + dir * s_;
                        if (cand >= 0 && cand <= 127 && inScale[cand % 12]) return cand;
                    }
                } else {
                    // Larger leap: nearest in-scale note to raw that stays on the same side of baseKey
                    for (int d_ = 0; d_ <= 4; d_++) {
                        const int c1 = raw + d_, c2 = raw - d_;
                        if (c1 >= 0 && c1 <= 127 && c1 != baseKey && ((c1 - baseKey) * dir > 0) && inScale[c1 % 12]) return c1;
                        if (c2 >= 0 && c2 <= 127 && c2 != baseKey && ((c2 - baseKey) * dir > 0) && inScale[c2 % 12]) return c2;
                    }
                }
                return baseKey; // skip ornament if no in-scale pitch exists nearby
            };

            for (size_t i = 0; i < cn.size(); i++) {
                if (isChord[i]) continue;
                Note& n = notes[idx[i]];
                const double msS = TickToMs(tempo, s.ppq, n.start);
                const double msE = TickToMs(tempo, s.ppq, n.end);
                const double lenMs = msE - msS;
                if (lenMs < minNoteMs_) continue;
                const bool eligible = (on_ == 1 && isFirst[i]) || (on_ == 2) || (on_ == 3);
                if (!eligible || u01(rng_) > chance_) continue;

                const uint8_t gVel = (uint8_t)Clamp(RoundI(n.vel * velScale_), 1, 127);
                if (style_ == 1) {
                    // Single scale-aware grace note / kan-swar stealing graceMs_ from the start of the target note
                    const int gKey = snapInScale((int)n.key, interval_);
                    if (gKey == n.key) continue;
                    const uint32_t splitTk = MsToTick(tempo, s.ppq, msS + graceMs_);
                    if (splitTk <= n.start || splitTk >= n.end) continue;
                    Note g = n; g.key = (uint8_t)gKey; g.vel = gVel; g.end = splitTk;
                    n.start = splitTk;
                    added.push_back(g);
                } else {
                    // Upper (style 2) or Lower (style 3) scale-aware mordent: main -> aux -> main
                    const int step = (style_ == 2) ? std::abs(interval_) : -std::abs(interval_);
                    const int auxKey = snapInScale((int)n.key, step);
                    if (auxKey == n.key) continue;
                    const uint32_t t1 = MsToTick(tempo, s.ppq, msS + graceMs_);
                    const uint32_t t2 = MsToTick(tempo, s.ppq, msS + 2.0 * graceMs_);
                    if (t1 <= n.start || t2 <= t1 || t2 >= n.end) continue;
                    Note g1 = n; g1.end = t1;
                    Note g2 = n; g2.key = (uint8_t)auxKey; g2.vel = gVel; g2.start = t1; g2.end = t2;
                    n.start = t2;
                    added.push_back(g1); added.push_back(g2);
                }
            }
        }
        notes.insert(notes.end(), added.begin(), added.end());
        RebuildTrack(t, notes, others);
    }

private:
    int style_, on_, interval_;
    double graceMs_, minNoteMs_, velScale_, chance_;
    std::mt19937 rng_;
};

// ------------------------------------------------- Controller Auto-Optimizer (Modeler.dll)
class OptimizeFx : public IEffect {
public:
    OptimizeFx(int pbMin, int exprMin, int breathMin, int modMin, int otherMin, double minSpaceMs)
        : pbMin_(std::max(0, pbMin)), exprMin_(std::max(0, exprMin)), breathMin_(std::max(0, breathMin)),
          modMin_(std::max(0, modMin)), otherMin_(std::max(0, otherMin)), minSpaceMs_(std::max(0.0, minSpaceMs)) {}

    void Process(Track& t, const Song& s) override {
        if (pbMin_ == 0 && exprMin_ == 0 && breathMin_ == 0 && modMin_ == 0 && otherMin_ == 0 && minSpaceMs_ == 0) return;
        SortTrack(t);
        std::vector<TempoSeg> tempo = BuildTempoMap(s);

        // Identify the last index of each controller stream so trailing resets are never stripped.
        std::map<uint32_t, size_t> lastIdx;
        auto streamKey = [](const Event& e) -> uint32_t {
            if (!e.IsChannel()) return 0;
            int hi = e.status & 0xF0;
            if (hi == 0xE0) return 0xE000u | (uint32_t)(e.status & 0x0F);
            if (hi == 0xB0 && (e.d1 == 1 || e.d1 == 2 || e.d1 == 7 || e.d1 == 10 || e.d1 == 11 || e.d1 == 74))
                return 0xB000u | ((uint32_t)(e.status & 0x0F) << 8) | e.d1;
            return 0;
        };
        // Record NoteOn ticks per channel so pre-note scoops/meends are never dropped or delayed by time-thinning.
        std::vector<uint32_t> noteTicks[16];
        for (size_t i = 0; i < t.events.size(); i++) {
            const Event& e = t.events[i];
            if (e.IsNoteOn()) noteTicks[e.Channel()].push_back(e.tick);
            uint32_t k = streamKey(e);
            if (k) lastIdx[k] = i;
        }
        auto nearNoteOn = [&](int ch, uint32_t tk) {
            const auto& nt = noteTicks[ch];
            auto it = std::lower_bound(nt.begin(), nt.end(), tk > 2 ? tk - 2 : 0u);
            return it != nt.end() && *it <= tk + 2;
        };

        struct LastState { double ms; int val; };
        std::map<uint32_t, LastState> prev;
        std::vector<Event> out;
        out.reserve(t.events.size());

        for (size_t i = 0; i < t.events.size(); i++) {
            const Event& e = t.events[i];
            const uint32_t k = streamKey(e);
            if (!k) { out.push_back(e); continue; }

            const bool isPB = (e.status & 0xF0) == 0xE0;
            const int val = isPB ? (int)(e.d1 | (e.d2 << 7)) : (int)e.d2;
            const int minD = isPB ? pbMin_ : (e.d1 == 11 ? exprMin_ : (e.d1 == 2 ? breathMin_ : (e.d1 == 1 ? modMin_ : otherMin_)));
            const double ms = TickToMs(tempo, s.ppq, e.tick);
            const bool isFinal = (lastIdx[k] == i);
            const bool isNeutral = (isPB && val == 8192) || (!isPB && ((e.d1 == 1 && val == 0) || ((e.d1 == 11 || e.d1 == 2) && val == 127)));

            auto it = prev.find(k);
            if (it == prev.end() || isFinal || isNeutral) {
                prev[k] = { ms, val };
                out.push_back(e);
            } else {
                const int diff = std::abs(val - it->second.val);
                const bool atNote  = (isPB && nearNoteOn(e.Channel(), e.tick));
                const bool deltaOk = atNote || (minD == 0) || (diff >= minD);
                const bool bigJump = atNote || (minD > 0 && diff >= minD * 4);
                const bool timeOk  = bigJump || (minSpaceMs_ <= 0.0) || ((ms - it->second.ms) >= minSpaceMs_);
                if (deltaOk && timeOk) {
                    it->second = { ms, val };
                    out.push_back(e);
                }
            }
        }
        t.events = std::move(out);
    }

private:
    int pbMin_, exprMin_, breathMin_, modMin_, otherMin_;
    double minSpaceMs_;
};


// ------------------------------------------------- Drum & Percussion Groove & Pattern Generator
class DrumGrooveFx : public IEffect {
public:
    DrumGrooveFx(int pattern, int mode, double swingPct, double snareMs, double hatMs,
                 double accentVel, double ghostFillPct, double humMs, unsigned seed, bool percOnly = true)
        : pattern_(Clamp(pattern, 0, 11)), mode_(Clamp(mode, 0, 2)),
          swing_(C01(swingPct / 100.0)), snareMs_(snareMs), hatMs_(hatMs),
          accentVel_(std::max(0.0, accentVel)), ghostFill_(C01(ghostFillPct / 100.0)),
          humMs_(std::max(0.0, humMs)), percOnly_(percOnly) {
        SeedRng(rng_, seed);
    }

    void Process(Track& t, const Song& s) override {
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        if (notes.empty()) return;

        // Identify which channels are percussion:
        //   - Channel 10 (index 9) is ALWAYS percussion.
        //   - Any channel with a GM Percussive program (112..119) or Timpani (47) is percussion.
        //   - If the track name contains a percussion keyword, all channels on that track count as percussion.
        bool isPercCh[16] = {};
        isPercCh[9] = true;
        bool trackNamePerc = false;
        for (const Event& e : others) {
            if (e.IsMeta() && e.d1 == 0x03 && !e.data.empty()) {
                std::string nm(e.data.begin(), e.data.end());
                for (char& c : nm) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
                static const char* kws[] = { "drum", "perc", "tabla", "dhol", "mridang", "kit", "taal", "tala", "conga", "bongo", "cajon", "rhythm", "pakhawaj", "ghatam", "kanjira" };
                for (const char* kw : kws) if (nm.find(kw) != std::string::npos) { trackNamePerc = true; break; }
            } else if (e.IsChannel() && (e.status & 0xF0) == 0xC0) {
                const int pg = (int)e.d1;
                if ((pg >= 112 && pg <= 119) || pg == 47) isPercCh[e.Channel()] = true;
            }
        }
        if (trackNamePerc) for (int c = 0; c < 16; c++) isPercCh[c] = true;

        // Determine target percussion channel and span
        int targetCh = -1;
        uint32_t minTk = 0xFFFFFFFFu, maxTk = 0;
        double velSum = 0.0; int velCnt = 0;
        for (const Note& n : notes) {
            const int ch = n.ch & 15;
            if (!percOnly_ || isPercCh[ch]) {
                if (targetCh < 0 || ch == 9) targetCh = ch;
                minTk = std::min(minTk, n.start);
                maxTk = std::max(maxTk, n.end);
                velSum += (double)n.vel; velCnt++;
            }
        }
        // Strictly ignore melodic tracks when percOnly_ is enabled!
        if (percOnly_ && targetCh < 0) return;
        if (targetCh < 0) targetCh = notes.front().ch & 15;

        const double baseVel = velCnt > 0 ? std::max(72.0, std::min(108.0, velSum / (double)velCnt)) : 92.0;
        std::vector<TempoSeg> tm = BuildTempoMap(s);
        std::normal_distribution<double> nd(0.0, 1.0);
        std::uniform_real_distribution<double> u01(0.0, 1.0);
        auto bell = [&](double r) { double v = nd(rng_) * r * 0.5; return std::max(-r, std::min(r, v)); };

        int num = 4, den = 4; GetTimeSig(s, num, den);
        const uint32_t beatTk = (uint32_t)std::max(1, RoundI((double)s.ppq * 4.0 / std::max(1, den)));
        const uint32_t barTk  = (uint32_t)std::max<uint32_t>(beatTk, beatTk * (uint32_t)std::max(1, num));
        const uint32_t stepTk = (uint32_t)std::max(1, RoundI((double)beatTk / 4.0)); // 16th-note resolution
        const uint32_t hitDur = std::max<uint32_t>(1, stepTk * 3 / 4);

        // ---- STEP 1: Pattern Generation (when pattern_ > 0 and mode_ is 1=Replace or 2=Layer) ----
        if (pattern_ > 0 && mode_ > 0 && maxTk > minTk) {
            const uint32_t startTk = (minTk / barTk) * barTk;
            const uint32_t endTk   = std::max(maxTk, ((maxTk + barTk - 1) / barTk) * barTk);

            std::vector<Note> gen;
            auto hit = [&](uint32_t tk, uint8_t key, double vMul) {
                if (tk >= endTk) return;
                Note n; n.ch = (uint8_t)targetCh; n.key = key;
                n.start = tk; n.end = std::min(endTk, tk + hitDur);
                n.vel = (uint8_t)Clamp(RoundI(baseVel * vMul * (0.94 + 0.12 * u01(rng_))), 12, 127);
                gen.push_back(n);
            };
            // Indian percussion helper (GM Ch 10 standard mapping for Tabla/Dholak):
            //   Dha = Ge(64) + Na(60)  |  Dhin = Ge(64) + Tin(63)  |  Na/Ta = 60  |  Tin = 63
            //   Ti/Te/Kat = Mute Conga(62) / Low Bongo(61)  |  Ge = Low Conga(64)
            auto bol = [&](uint32_t tk, int b, double vMul) {
                switch (b) {
                case 1: /* Dha  */ hit(tk, 64, vMul * 1.00); hit(tk, 60, vMul * 0.96); break;
                case 2: /* Dhin */ hit(tk, 64, vMul * 0.95); hit(tk, 63, vMul * 0.92); break;
                case 3: /* Na/Ta*/ hit(tk, 60, vMul * 0.88); break;
                case 4: /* Tin  */ hit(tk, 63, vMul * 0.84); break;
                case 5: /* Ti/Te*/ hit(tk, 62, vMul * 0.72); break;
                case 6: /* Ge   */ hit(tk, 64, vMul * 0.88); break;
                case 7: /* Kat  */ hit(tk, 61, vMul * 0.78); break;
                }
            };

            if (pattern_ <= 5) {
                // Western drum kits: bar-based 16-step (or 12-step for Blues) generator
                int barIdx = 0;
                for (uint32_t bStart = startTk; bStart < endTk; bStart += barTk, barIdx++) {
                    const bool isFillBar = ((barIdx % 4) == 3) && (u01(rng_) < std::max(0.35, ghostFill_));
                    const bool isPhraseStart = (barIdx % 4) == 0;
                    const uint32_t nSteps = std::max<uint32_t>(4, barTk / stepTk);

                    for (uint32_t st = 0; st < nSteps; st++) {
                        const uint32_t tk = bStart + st * stepTk;
                        const uint32_t s16 = st % 16;

                        if (pattern_ == 1) {
                            // 1: Pop - tight studio pocket
                            if (st == 0 && isPhraseStart) hit(tk, 49, 0.92);
                            if (s16 == 0 || s16 == 8 || s16 == 10) hit(tk, 36, s16 == 0 ? 1.05 : 0.92);
                            if (s16 == 4 || s16 == 12) hit(tk, 38, 1.00);
                            if ((s16 % 2) == 0) {
                                if (s16 == 14 && !isFillBar) hit(tk, 46, 0.74);
                                else hit(tk, 42, (s16 % 4) == 0 ? 0.82 : 0.62);
                            }
                            if (isFillBar && st >= nSteps - 4) {
                                const uint8_t fk[4] = { 38, 48, 45, 41 };
                                hit(tk, fk[st - (nSteps - 4)], 0.82 + 0.05 * (double)(st - (nSteps - 4)));
                            }
                        } else if (pattern_ == 2) {
                            // 2: Rock - driving backbeat & pocket
                            if (st == 0 && isPhraseStart) hit(tk, 49, 1.02);
                            if (s16 == 0 || s16 == 6 || s16 == 8 || s16 == 10) hit(tk, 36, s16 == 0 ? 1.10 : 0.95);
                            if (s16 == 4 || s16 == 12) hit(tk, 38, 1.08);
                            if ((s16 % 2) == 0) hit(tk, (s16 == 14 && !isFillBar) ? 46 : 42, (s16 % 4) == 0 ? 0.90 : 0.72);
                            if (isFillBar && st >= nSteps - 4) {
                                const uint8_t fk[4] = { 38, 48, 45, 41 };
                                hit(tk, fk[st - (nSteps - 4)], 0.92 + 0.04 * (double)(st - (nSteps - 4)));
                            }
                        } else if (pattern_ == 3) {
                            // 3: Jazz - swung ride (ding ding-a ding), hi-hat pedal on 2 & 4, feathered kick & snare comping
                            if (s16 == 0 || s16 == 4 || s16 == 6 || s16 == 8 || s16 == 12 || s16 == 14)
                                hit(tk, 51, (s16 == 0 || s16 == 8) ? 0.94 : ((s16 == 4 || s16 == 12) ? 0.86 : 0.72));
                            if (s16 == 4 || s16 == 12) hit(tk, 44, 0.76);           // pedal hi-hat on 2 & 4
                            if (s16 == 0 || s16 == 8) hit(tk, 36, 0.58);            // feathered kick
                            if (s16 == 10 && u01(rng_) < 0.65) hit(tk, 38, 0.62);   // comping snare
                            if (s16 == 14 && u01(rng_) < 0.45) hit(tk, 38, 0.55);
                            if (isFillBar && st >= nSteps - 3) hit(tk, (st == nSteps - 1) ? 45 : 38, 0.78);
                        } else if (pattern_ == 4) {
                            // 4: Blues - slow shuffle / 12-8 feel
                            if (st == 0 && isPhraseStart) hit(tk, 49, 0.88);
                            if (s16 == 0 || s16 == 6 || s16 == 8) hit(tk, 36, s16 == 0 ? 1.02 : 0.85);
                            if (s16 == 4 || s16 == 12) hit(tk, 38, 0.96);
                            if ((s16 % 2) == 0) hit(tk, 51, (s16 % 4) == 0 ? 0.84 : 0.68);
                            if (s16 == 4 || s16 == 12) hit(tk, 44, 0.64);
                            if (isFillBar && st >= nSteps - 4 && (st % 2) == 0) hit(tk, (st == nSteps - 2) ? 45 : 38, 0.86);
                        } else if (pattern_ == 5) {
                            // 5: Ballad - soft side-stick/brushes & gentle kick
                            if (s16 == 0 || s16 == 6 || s16 == 10) hit(tk, 36, s16 == 0 ? 0.88 : 0.74);
                            if (s16 == 4 || s16 == 12) hit(tk, 37, 0.84);           // rimshot / side-stick
                            if ((s16 % 2) == 0) hit(tk, 42, (s16 % 4) == 0 ? 0.64 : 0.46);
                            if ((s16 % 4) == 2) hit(tk, 70, 0.48);                  // subtle shaker
                            if (isFillBar && st == nSteps - 2) { hit(tk, 38, 0.72); hit(tk, 45, 0.70); }
                        }
                    }
                }
            } else {
                // Indian Ethnic Taal Patterns (beat-cycle driven: 6=Dadra, 7=Rupak, 8=Keherwa, 10=Jhaptal, 12=Ektaal, 16=Teentaal)
                // Bol codes: 1=Dha, 2=Dhin, 3=Na/Ta, 4=Tin, 5=Ti/Te, 6=Ge, 7=Kat
                static const int taalDadra[6]    = { 1, 2, 3, 1, 4, 3 };                                            // Dha Dhin Na | Dha Tin Na
                static const int taalRupak[7]    = { 4, 4, 3, 2, 3, 2, 3 };                                         // Tin Tin Na | Dhi Na | Dhi Na
                static const int taalKeherwa[8]  = { 1, 6, 3, 5, 3, 7, 2, 3 };                                      // Dha Ge Na Ti | Na Ka Dhi Na
                static const int taalJhaptal[10] = { 2, 3, 2, 2, 3, 4, 3, 2, 2, 3 };                                // Dhi Na | Dhi Dhi Na | Ti Na | Dhi Dhi Na
                static const int taalEktaal[12]  = { 2, 2, 1, 5, 4, 3, 7, 3, 1, 5, 2, 3 };                          // Dhin Dhin | DhaGe TirKita | Tu Na | Kat Ta | DhaGe TirKita | Dhi Na
                static const int taalTeentaal[16]= { 1, 2, 2, 1, 1, 2, 2, 1, 1, 4, 4, 3, 3, 2, 2, 1 };              // Dha Dhin Dhin Dha | x2 | Dha Tin Tin Ta | Ta Dhin Dhin Dha

                const int* taal = taalTeentaal; int cyc = 16;
                switch (pattern_) {
                case 6:  taal = taalDadra;    cyc = 6;  break;
                case 7:  taal = taalRupak;    cyc = 7;  break;
                case 8:  taal = taalKeherwa;  cyc = 8;  break;
                case 9:  taal = taalJhaptal;  cyc = 10; break;
                case 10: taal = taalEktaal;   cyc = 12; break;
                case 11: taal = taalTeentaal; cyc = 16; break;
                }

                uint32_t beatIdx = 0;
                for (uint32_t tk = startTk; tk < endTk; tk += beatTk, beatIdx++) {
                    const int pos = (int)(beatIdx % (uint32_t)cyc);
                    const bool isSam = (pos == 0);
                    // Subtle ghungroo / manjira pulse on Sam & half-beats
                    if (isSam && pattern_ != 7) hit(tk, 80, 0.56);
                    hit(tk + beatTk / 2, 70, 0.42);

                    bol(tk, taal[pos], isSam ? 1.06 : 0.94);

                    // Authentic subdivisions: Ektaal TirKita on beats 4 & 10, Keherwa syncopation, and cycle-end TirKita fill
                    if (pattern_ == 10 && (pos == 3 || pos == 9)) {
                        bol(tk + stepTk,     5, 0.68);
                        bol(tk + stepTk * 2, 7, 0.72);
                        bol(tk + stepTk * 3, 3, 0.74);
                    } else if (pattern_ == 8 && (pos == 0 || pos == 4)) {
                        bol(tk + beatTk / 2, pos == 0 ? 5 : 6, 0.66);
                    } else if (pos == cyc - 1 && u01(rng_) < std::max(0.30, ghostFill_)) {
                        // Crisp TirKita lead-in back to Sam
                        bol(tk + stepTk,     5, 0.68);
                        bol(tk + stepTk * 2, 7, 0.74);
                        bol(tk + stepTk * 3, 3, 0.80);
                    }
                }
            }

            if (mode_ == 1) {
                // Replace percussion notes with the newly generated pattern (preserving any non-percussion notes if mixed)
                std::vector<Note> kept;
                for (const Note& n : notes) if (percOnly_ && !isPercCh[n.ch & 15]) kept.push_back(n);
                kept.insert(kept.end(), gen.begin(), gen.end());
                notes = std::move(kept);
            } else {
                // Layer pattern on top of existing notes
                notes.insert(notes.end(), gen.begin(), gen.end());
            }
        }

        // ---- STEP 2: Groove, Pocket, Swing, Metric/Taal Accents, Ghost Notes & Humanize ----
        const double eighthTk = std::max(1.0, (double)beatTk * 0.5);
        const double sixteenthTk = std::max(1.0, (double)beatTk * 0.25);
        const int cyc = (pattern_ == 6) ? 6 : (pattern_ == 7 ? 7 : (pattern_ == 8 ? 8 : (pattern_ == 9 ? 10 : (pattern_ == 10 ? 12 : (pattern_ == 11 ? 16 : (pattern_ == 4 ? 6 : 4))))));

        auto isSnare = [](uint8_t k) { return k == 37 || k == 38 || k == 39 || k == 40; };
        auto isHat   = [](uint8_t k) { return k == 42 || k == 44 || k == 46 || k == 51 || k == 53 || k == 54 || k == 69 || k == 70; };

        std::vector<Note> ghosts;
        for (Note& n : notes) {
            if (percOnly_ && !isPercCh[n.ch & 15]) continue;
            const uint32_t origLen = std::max<uint32_t>(1, n.end - n.start);
            double shiftTk = 0.0;

            if (swing_ > 0.0) {
                const double slot = std::floor((double)n.start / eighthTk + 0.5);
                if (std::fabs((double)n.start - slot * eighthTk) <= sixteenthTk * 0.45 && ((long long)slot & 1)) {
                    shiftTk += eighthTk * 0.35 * swing_;
                }
            }

            double shiftMs = 0.0;
            if (isSnare(n.key)) shiftMs += snareMs_;
            else if (isHat(n.key)) shiftMs += hatMs_;
            if (humMs_ > 0.0) shiftMs += bell(humMs_);

            if (cyc > 0 && accentVel_ > 0.0) {
                const long long beatIdx = (long long)std::floor((double)n.start / (double)beatTk + 0.15);
                const int pos = (int)(((beatIdx % cyc) + cyc) % cyc);
                const double distBeat = std::fabs((double)n.start - (double)beatIdx * (double)beatTk);
                double mult = -0.30;
                if (distBeat <= sixteenthTk * 0.5) {
                    if (cyc == 7) {
                        if (pos == 0) mult = -0.35;
                        else if (pos == 3 || pos == 5) mult = 0.85;
                        else mult = 0.0;
                    } else if (pos == 0) {
                        mult = 1.0;
                    } else if (cyc == 4 && pos == 2) {
                        mult = 0.45;
                    } else if (cyc == 6 && pos == 3) {
                        mult = -0.45;
                    } else if (cyc == 8 && pos == 4) {
                        mult = -0.45;
                    } else if (cyc == 10) {
                        if (pos == 2 || pos == 7) mult = 0.60;
                        else if (pos == 5) mult = -0.50;
                        else mult = 0.0;
                    } else if (cyc == 12) {
                        if (pos == 4 || pos == 8 || pos == 10) mult = 0.55;
                        else if (pos == 2 || pos == 6) mult = -0.50;
                        else mult = 0.0;
                    } else if (cyc == 16) {
                        if (pos == 4 || pos == 12) mult = 0.55;
                        else if (pos == 8) mult = -0.55;
                        else mult = 0.0;
                    } else {
                        mult = 0.0;
                    }
                }
                n.vel = (uint8_t)Clamp(RoundI((double)n.vel + accentVel_ * mult), 1, 127);
            }

            if (ghostFill_ > 0.0 && isSnare(n.key) && n.vel >= 65 && n.start >= (uint32_t)sixteenthTk) {
                if (u01(rng_) < ghostFill_ * 0.65) {
                    Note g = n;
                    const double gMs = std::max(0.0, TickToMs(tm, s.ppq, n.start - (uint32_t)sixteenthTk) + bell(std::max(2.0, humMs_)));
                    g.start = MsToTick(tm, s.ppq, gMs);
                    g.end   = g.start + std::max<uint32_t>(1, (uint32_t)(sixteenthTk * 0.6));
                    g.vel   = (uint8_t)Clamp(RoundI((double)n.vel * 0.32 * (0.85 + 0.3 * u01(rng_))), 10, 75);
                    ghosts.push_back(g);
                }
            }

            const double newMs = std::max(0.0, TickToMs(tm, s.ppq, (uint32_t)std::max(0.0, (double)n.start + shiftTk)) + shiftMs);
            n.start = MsToTick(tm, s.ppq, newMs);
            n.end   = n.start + origLen;
        }
        notes.insert(notes.end(), ghosts.begin(), ghosts.end());
        RebuildTrack(t, notes, others);
    }

private:
    int pattern_, mode_;
    double swing_, snareMs_, hatMs_, accentVel_, ghostFill_, humMs_;
    bool percOnly_;
    std::mt19937 rng_;
};

// ------------------------------------------------- Legato & Sustain Pedal Shaper
class LegatoPedalFx : public IEffect {
public:
    LegatoPedalFx(double overlapMs, double maxGapMs, bool autoPedal, double liftMs, double minChordGapMs, bool skipDrums)
        : overlapMs_(overlapMs), maxGapMs_(std::max(0.0, maxGapMs)), autoPedal_(autoPedal),
          liftMs_(std::max(10.0, liftMs)), minChordGapMs_(std::max(50.0, minChordGapMs)), skipDrums_(skipDrums) {}

    void Process(Track& t, const Song& s) override {
        if (overlapMs_ == 0.0 && !autoPedal_) return;
        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        if (notes.empty()) return;
        std::vector<TempoSeg> tempo = BuildTempoMap(s);

        std::vector<Event> genCC64;
        bool pedHandled[16] = {};
        uint32_t rangeA[16] = {}, rangeB[16] = {};
        std::vector<size_t> idx;

        for (int ch = 0; ch < 16; ch++) {
            if (skipDrums_ && ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            if (idx.empty()) continue;
            std::vector<Note> cn;
            for (size_t i : idx) cn.push_back(notes[i]);
            std::vector<char> isChord;
            DetectChordNotes(cn, tempo, s.ppq, isChord, 30.0);

            if (overlapMs_ != 0.0) {
                for (size_t i = 0; i + 1 < cn.size(); i++) {
                    if (isChord[i]) continue;
                    size_t j = i + 1;
                    while (j < cn.size() && cn[j].start <= cn[i].start) j++;
                    if (j >= cn.size() || cn[j].key == cn[i].key) continue;
                    const double msS = TickToMs(tempo, s.ppq, cn[i].start);
                    const double msE = TickToMs(tempo, s.ppq, cn[i].end);
                    const double msNext = TickToMs(tempo, s.ppq, cn[j].start);
                    const double gap = msNext - msE;
                    if (gap <= maxGapMs_ && gap >= -80.0) {
                        const double targetEnd = std::max(msS + 25.0, msNext + overlapMs_);
                        notes[idx[i]].end = std::max(notes[idx[i]].start + 1, MsToTick(tempo, s.ppq, targetEnd));
                    }
                }
            }

            if (autoPedal_) {
                pedHandled[ch] = true;
                rangeA[ch] = cn.front().start;
                uint32_t lastEnd = 0;
                for (const Note& n : cn) lastEnd = std::max(lastEnd, n.end);
                rangeB[ch] = lastEnd;

                auto emitPed = [&](uint32_t tk, int v) {
                    Event e; e.tick = tk; e.status = (uint8_t)(0xB0 | ch); e.d1 = 64; e.d2 = (uint8_t)v;
                    genCC64.push_back(e);
                };

                double lastLiftMs = -1e9;
                bool pedDown = false;
                size_t i = 0;
                while (i < cn.size()) {
                    const double grpMs = TickToMs(tempo, s.ppq, cn[i].start);
                    size_t j = i + 1;
                    while (j < cn.size() && (TickToMs(tempo, s.ppq, cn[j].start) - grpMs) <= 35.0) j++;
                    if (!pedDown) {
                        emitPed(cn[i].start, 127);
                        pedDown = true;
                        lastLiftMs = grpMs;
                    } else if ((grpMs - lastLiftMs) >= minChordGapMs_) {
                        const uint32_t upTk = MsToTick(tempo, s.ppq, std::max(0.0, grpMs - liftMs_));
                        const uint32_t dnTk = MsToTick(tempo, s.ppq, grpMs + 5.0);
                        emitPed(upTk, 0);
                        emitPed(dnTk, 127);
                        lastLiftMs = grpMs;
                    }
                    i = j;
                }
                if (pedDown) emitPed(lastEnd, 0);
            }
        }

        std::vector<Event> kept;
        for (const Event& e : others) {
            if (autoPedal_ && e.IsChannel() && pedHandled[e.Channel()] && (e.status & 0xF0) == 0xB0 && e.d1 == 64) {
                const int ch = e.Channel();
                if (e.tick >= rangeA[ch] && e.tick <= rangeB[ch]) continue;
            }
            kept.push_back(e);
        }
        kept.insert(kept.end(), genCC64.begin(), genCC64.end());
        RebuildTrack(t, notes, kept);
    }

private:
    double overlapMs_, maxGapMs_;
    bool autoPedal_;
    double liftMs_, minChordGapMs_;
    bool skipDrums_;
};

// ------------------------------------------------- Raga / Shruti Micro-Tuner
class ShrutiFx : public IEffect {
public:
    ShrutiFx(int tonic, int style, double strengthPct, double minNoteMs, bool blendPB)
        : tonic_(Clamp(tonic, -1, 11)), style_(Clamp(style, 0, 4)),
          strength_(std::max(0.0, std::min(200.0, strengthPct)) / 100.0),
          minNoteMs_(std::max(0.0, minNoteMs)), blendPB_(blendPB) {}

    void Process(Track& t, const Song& s) override {
        if (strength_ <= 0.0) return;
        static const double tables[5][12] = {
            /* 0 Just Intonation */ { 0, +12, +4, +16, -14, -2, -10, +2, +14, -16, +18, -12 },
            /* 1 Hindustani      */ { 0, -22, +4, -28, -14, -2, +18, +2, -24, -16, -26, -12 },
            /* 2 Carnatic        */ { 0, -10, +6, +16, -14, -2, +24, +2, -10,  +6, +18, +12 },
            /* 3 Arabic Maqam    */ { 0, -12, +4, -15, -50, -2, -10, +2, -14, -50, -12, -50 },
            /* 4 Blues/BlueNote  */ { 0,   0,  0, -30, -12,  0, -28,  0,   0, -12, -32,   0 },
        };

        std::vector<Note> notes; std::vector<Event> others;
        ExtractNotes(t, notes, others);
        if (notes.empty()) return;
        std::vector<TempoSeg> tempo = BuildTempoMap(s);
        const double bendRange = std::min(24.0, std::max(0.5, s.bendRange));

        std::vector<Event> genPB;
        bool handled[16] = {};
        uint32_t rangeA[16] = {}, rangeB[16] = {};
        std::vector<size_t> idx;

        for (int ch = 0; ch < 16; ch++) {
            if (ch == 9) continue;
            ChannelNotes(notes, ch, idx);
            if (idx.empty()) continue;
            std::vector<Note> cn;
            for (size_t i : idx) cn.push_back(notes[i]);
            std::vector<char> isChord;
            DetectChordNotes(cn, tempo, s.ppq, isChord, 15.0);

            int sa = tonic_;
            if (sa < 0) {
                double durPC[12] = {};
                for (const Note& n : cn) durPC[n.key % 12] += (double)(n.end - n.start);
                sa = 0;
                for (int pc = 1; pc < 12; pc++) if (durPC[pc] > durPC[sa]) sa = pc;
            }

            const uint32_t first = cn.front().start;
            uint32_t last = 0;
            for (const Note& n : cn) last = std::max(last, n.end);
            handled[ch] = true; rangeA[ch] = first; rangeB[ch] = last;

            std::vector<std::pair<uint32_t, int> > basePB;
            if (blendPB_) {
                for (const Event& e : others)
                    if (e.IsChannel() && e.Channel() == ch && (e.status & 0xF0) == 0xE0)
                        basePB.push_back({ e.tick, (int)(e.d1 | (e.d2 << 7)) });
                std::stable_sort(basePB.begin(), basePB.end(),
                    [](const std::pair<uint32_t, int>& a, const std::pair<uint32_t, int>& b) { return a.first < b.first; });
            }
            auto pbAt = [&](uint32_t tk) -> int {
                if (basePB.empty()) return 8192;
                auto it = std::upper_bound(basePB.begin(), basePB.end(), tk,
                    [](uint32_t v, const std::pair<uint32_t, int>& p) { return v < p.first; });
                return it == basePB.begin() ? 8192 : (it - 1)->second;
            };

            std::vector<uint32_t> ticks;
            for (const auto& p : basePB) if (p.first >= first && p.first <= last) ticks.push_back(p.first);
            for (const Note& n : cn) { ticks.push_back(n.start); ticks.push_back(n.end); }
            std::sort(ticks.begin(), ticks.end());
            ticks.erase(std::unique(ticks.begin(), ticks.end()), ticks.end());

            int lastV = -1;
            auto emitPB = [&](uint32_t tk, int v) {
                Event e; e.tick = tk; e.status = (uint8_t)(0xE0 | ch); e.d1 = (uint8_t)(v & 0x7F); e.d2 = (uint8_t)(v >> 7);
                genPB.push_back(e); lastV = v;
            };

            size_t nxt = 0;
            for (uint32_t tk : ticks) {
                while (nxt < cn.size() && cn[nxt].start <= tk) nxt++;
                int cur = -1;
                for (size_t j = nxt, c = 0; j > 0 && c < 16; j--, c++)
                    if (cn[j - 1].end > tk) { cur = (int)(j - 1); break; }
                double cents = 0.0;
                if (cur >= 0 && !isChord[(size_t)cur]) {
                    const double durMs = TickToMs(tempo, s.ppq, cn[(size_t)cur].end) - TickToMs(tempo, s.ppq, cn[(size_t)cur].start);
                    if (durMs >= minNoteMs_) {
                        const int deg = ((int)cn[(size_t)cur].key - sa + 120) % 12;
                        cents = tables[style_][deg] * strength_;
                    }
                }
                const int baseV = blendPB_ ? pbAt(tk) : 8192;
                const int delta = RoundI(cents * 8192.0 / (bendRange * 100.0));
                const int v = Clamp(baseV + delta, 0, 16383);
                if (v != lastV) emitPB(tk, v);
            }
            if (lastV != 8192) emitPB(last + (uint32_t)std::max(1, s.ppq / 8), 8192);
        }

        std::vector<Event> kept;
        for (const Event& e : others) {
            if (e.IsChannel() && handled[e.Channel()] && (e.status & 0xF0) == 0xE0) {
                const int ch = e.Channel();
                if (e.tick >= rangeA[ch] && e.tick <= rangeB[ch]) continue;
            }
            kept.push_back(e);
        }
        kept.insert(kept.end(), genPB.begin(), genPB.end());
        RebuildTrack(t, notes, kept);
    }

private:
    int tonic_, style_;
    double strength_, minNoteMs_;
    bool blendPB_;
};

// ------------------------------------------------- CC Remapper & Range Scaler
// Reads one continuous controller of every channel, rescales / curves it and writes it to another one.
// Controller numbers 0-127 are MIDI CCs, 128 = Channel Aftertouch.  (Pitch bend is a different kind of message and is not remapped.)
class CcRemapFx : public IEffect {
public:
    CcRemapFx(int src, int dst, double inMin, double inMax, double outMin, double outMax, double curve,
              bool invert, bool keep, bool skipDrums)
        : src_(Clamp(src, 0, 128)), dst_(Clamp(dst, 0, 128)),
          inMin_(Clamp(RoundI(inMin), 0, 127)), inMax_(Clamp(RoundI(inMax), 0, 127)),
          outMin_(Clamp(RoundI(outMin), 0, 127)), outMax_(Clamp(RoundI(outMax), 0, 127)),
          gamma_(std::pow(2.0, std::max(-100.0, std::min(100.0, curve)) / 50.0)),
          invert_(invert), keep_(keep), skip_(skipDrums) {}

    void Process(Track& t, const Song&) override {
        const bool inPlace = (src_ == dst_);
        bool has[16] = {};
        bool any = false;
        for (const Event& e : t.events)
            if (e.IsChannel() && Is(e, src_) && !(skip_ && e.Channel() == 9)) { has[e.Channel()] = true; any = true; }
        if (!any) return;
        SortTrack(t);
        std::vector<Event> out;
        out.reserve(t.events.size() + 16);
        int last[16];
        for (int c = 0; c < 16; c++) last[c] = -1;
        for (const Event& e : t.events) {
            if (e.IsChannel() && has[e.Channel()]) {
                const int ch = e.Channel();
                if (Is(e, src_)) {
                    if (keep_ && !inPlace) out.push_back(e);
                    const int v = Map(Read(e));
                    if (v != last[ch]) {
                        Event n; n.tick = e.tick;
                        if (dst_ == 128) { n.status = (uint8_t)(0xD0 | ch); n.d1 = (uint8_t)v; n.d2 = 0; }
                        else             { n.status = (uint8_t)(0xB0 | ch); n.d1 = (uint8_t)dst_; n.d2 = (uint8_t)v; }
                        out.push_back(n);
                        last[ch] = v;
                    }
                    continue;
                }
                if (!inPlace && Is(e, dst_)) continue;           // whatever the destination held on this channel is replaced
            }
            out.push_back(e);
        }
        t.events = std::move(out);
    }

private:
    static bool Is(const Event& e, int kind) {
        const int hi = e.status & 0xF0;
        if (kind == 128) return hi == 0xD0;
        return hi == 0xB0 && e.d1 == kind;
    }
    static int Read(const Event& e) { return (e.status & 0xF0) == 0xD0 ? (int)e.d1 : (int)e.d2; }
    int Map(int v) const {
        double x = (inMax_ > inMin_) ? C01((double)(v - inMin_) / (double)(inMax_ - inMin_)) : (v >= inMin_ ? 1.0 : 0.0);
        if (invert_) x = 1.0 - x;
        x = std::pow(x, gamma_);
        return Clamp(RoundI((double)outMin_ + (double)(outMax_ - outMin_) * x), 0, 127);
    }
    int src_, dst_, inMin_, inMax_, outMin_, outMax_;
    double gamma_;
    bool invert_, keep_, skip_;
};

// Ready-made ADSR shapes (Presets > ADSR envelope styles).  Parameters in the order of the effect:
// attack ms, decay ms, sustain %, release ms, depth %, output, legato gap ms, min note ms, hold.
struct AdsrStyle { const wchar_t* name; double p[9]; };
inline int AdsrStyleCount() { return 10; }
inline const AdsrStyle& GetAdsrStyle(int i) {
    static const AdsrStyle st[10] = {
        { L"Wind - soft breath (slow attack)",     { 90, 200, 85, 160, 70, 1, 40, 150, 0 } },
        { L"Sax / reed - legato, slurred notes",   { 45, 150, 90, 120, 60, 1, 70, 150, 0 } },
        { L"Brass - punchy attack",                { 25, 140, 85, 100, 65, 1, 50, 150, 0 } },
        { L"Bowed strings - swell",                { 160, 250, 85, 300, 65, 1, 80, 200, 1 } },
        { L"Pad - slow attack, long release",      { 600, 400, 80, 900, 80, 1, 150, 300, 1 } },
        { L"Plucked - quick decay",                { 5, 350, 25, 200, 80, 1, 0, 120, 0 } },
        { L"Piano - natural decay",                { 3, 900, 40, 250, 60, 1, 0, 200, 0 } },
        { L"Organ - tight gate",                   { 8, 0, 100, 40, 40, 1, 0, 0, 0 } },
        { L"Staccato - short and dry",             { 2, 120, 30, 60, 75, 1, 0, 0, 0 } },
        { L"Indian reed - bell swell (expr + breath)", { 70, 250, 80, 200, 75, 3, 60, 200, 0 } },
    };
    return st[i < 0 ? 0 : (i >= 10 ? 9 : i)];
}

// ------------------------------------------------------------------- factory
inline std::unique_ptr<IEffect> MakeEffect(int type, const double* p) {
    switch (type) {
    case FX_TRANSPOSE:  return std::unique_ptr<IEffect>(new TransposeFx(RoundI(p[0]), p[1] != 0));
    case FX_QUANTIZE:   return std::unique_ptr<IEffect>(new QuantizeFx(RoundI(p[0]), p[1], p[2], p[3], RoundI(p[4]), p[5]));
    case FX_HUMANIZE:   return std::unique_ptr<IEffect>(new HumanizeFx(p[0], RoundI(p[1]), p[2], (unsigned)RoundI(p[3])));
    case FX_VELOCITY:   return std::unique_ptr<IEffect>(new VelocityFx(p[0], RoundI(p[1])));
    case FX_AUTOPHRASE: return std::unique_ptr<IEffect>(new PhraseFinderFx(p[0], p[1], p[2], p[3], RoundI(p[4])));
    case FX_HUMANCC:    return std::unique_ptr<IEffect>(new HumanControllersFx(p[0], p[1], p[2], RoundI(p[3]), p[4], p[5], RoundI(p[6]), p[7], p[8], (unsigned)RoundI(p[9])));
    case FX_BREATH:     return std::unique_ptr<IEffect>(new BreathFx(p[0], p[1], p[2], p[3], p[4], p[5], p[6], RoundI(p[7]), (unsigned)RoundI(p[8]), p[9]));
    case FX_STRUM:      return std::unique_ptr<IEffect>(new StrumFx(p[0], RoundI(p[1]), p[2], p[3], p[4], (unsigned)RoundI(p[5]), RoundI(p[6]), p[7], p[8], p[9]));
    case FX_ADSR:       return std::unique_ptr<IEffect>(new AdsrFx(p[0], p[1], p[2], p[3], p[4], RoundI(p[5]), p[6], p[7], p[8] != 0));
    case FX_RUBATO:     return std::unique_ptr<IEffect>(new RubatoTempoFx(p[0], p[1], p[2], p[3], p[4], p[5], (unsigned)RoundI(p[6])));
    case FX_MELODICRUN: return std::unique_ptr<IEffect>(new MelodicRunFx(RoundI(p[0]), RoundI(p[1]), p[2], RoundI(p[3]), p[4], p[5], p[6], p[7], (unsigned)RoundI(p[8])));
    case FX_ORNAMENT:   return std::unique_ptr<IEffect>(new OrnamentFx(RoundI(p[0]), RoundI(p[1]), RoundI(p[2]), p[3], p[4], p[5], p[6], (unsigned)RoundI(p[7])));
    case FX_OPTIMIZE:    return std::unique_ptr<IEffect>(new OptimizeFx(RoundI(p[0]), RoundI(p[1]), RoundI(p[2]), RoundI(p[3]), RoundI(p[4]), p[5]));
    case FX_DRUMGROOVE:  return std::unique_ptr<IEffect>(new DrumGrooveFx(RoundI(p[0]), RoundI(p[1]), p[2], p[3], p[4], p[5], p[6], p[7], (unsigned)RoundI(p[8]), p[9] != 0));
    case FX_LEGATOPEDAL: return std::unique_ptr<IEffect>(new LegatoPedalFx(p[0], p[1], p[2] != 0, p[3], p[4], p[5] != 0));
    case FX_SHRUTI:      return std::unique_ptr<IEffect>(new ShrutiFx(RoundI(p[0]), RoundI(p[1]), p[2], p[3], p[4] != 0));
    case FX_CCREMAP:     return std::unique_ptr<IEffect>(new CcRemapFx(RoundI(p[0]), RoundI(p[1]), p[2], p[3], p[4], p[5], p[6], p[7] != 0, p[8] != 0, p[9] != 0));
    }
    return nullptr;
}

// --------------------------------------------------------------- FX chains
enum FxRangeMode { RANGE_ALL = 0, RANGE_EXC = 1, RANGE_USE = 2 };

// One effect inside a track's chain, as shown in the "MFX Chain" dialog.
struct FxInstance {
    int    type = 0;
    double p[FX_MAXP] = {};
    bool   enabled = true;        // "Mute" column: false = bypassed
    int    mode = RANGE_ALL;      // "All" = whole track, "Exclude" = everything except From..To, "Use" = only From..To
    int    fromBar = 1;           // "From": first bar of the range (inclusive)
    int    toBar = 4;             // "To":   last bar of the range (inclusive)
    std::string data;             // learned gesture library (FX_GESTURE only)
    int    seed = 1;              // used when the effect's seed parameter is 0 ("auto")
    std::wstring preset;          // name of the preset this effect came from (empty = added by hand)
    int    presetPos = 0, presetCount = 0;                // its position in that preset, and the number of effects the preset had
    unsigned long long presetSig = 0;                     // fingerprint of its settings when the preset was loaded (detects edits)
};
typedef std::vector<FxInstance> FxChain;

inline uint32_t TrackedCtrlKey(const Event& e) {
    if (!e.IsChannel()) return 0;
    const int hi = e.status & 0xF0;
    if (hi == 0xE0) return 0xE000u | (uint32_t)(e.status & 0x0F);
    if (hi == 0xB0 && (e.d1 == 1 || e.d1 == 2 || e.d1 == 7 || e.d1 == 10 || e.d1 == 11 || e.d1 == 74))
        return 0xB000u | ((uint32_t)(e.status & 0x0F) << 8) | e.d1;
    return 0;
}

// Runs an effect only on the part of a track whose notes start in [t0, t1) and
// whose other events lie in [t0, t1); preserves controller continuity across t0 and t1.
inline void ProcessRange(Track& t, const Song& ctx, IEffect& fx, uint32_t t0, uint32_t t1) {
    if (t1 <= t0) return;
    std::vector<Note> notes; std::vector<Event> others;
    ExtractNotes(t, notes, others);
    std::vector<Note> inN, outN; std::vector<Event> inO, outO;
    std::map<uint32_t, Event> chaseBeforeT0, chaseBeforeT1;
    std::map<uint32_t, bool> hasAtT1;

    for (const Note& n : notes) ((n.start >= t0 && n.start < t1) ? inN : outN).push_back(n);
    for (const Event& e : others) {
        const uint32_t ck = TrackedCtrlKey(e);
        if (ck) {
            if (e.tick < t0) chaseBeforeT0[ck] = e;
            if (e.tick < t1) chaseBeforeT1[ck] = e;
            if (e.tick == t1) hasAtT1[ck] = true;
        }
        ((e.tick >= t0 && e.tick < t1) ? inO : outO).push_back(e);
    }
    if (inN.empty() && inO.empty()) return;

    // Seed pre-t0 controller state at t0 - 1 so AdsrFx / relative processors see the active controller level.
    if (t0 > 0) {
        for (const auto& kv : chaseBeforeT0) {
            Event seed = kv.second;
            seed.tick = t0 - 1;
            inO.push_back(seed);
        }
    }

    Track tmp;
    RebuildTrack(tmp, inN, inO);
    fx.Process(tmp, ctx);
    std::vector<Note> n2; std::vector<Event> o2;
    ExtractNotes(tmp, n2, o2);

    std::map<uint32_t, bool> touched;
    for (const Event& e : o2) {
        if (t0 > 0 && e.tick < t0) continue;                     // drop temporary pre-t0 seed events
        if (t1 < 0xFFFFFFFFu && e.tick > t1) continue;           // keep range strictly bounded
        const uint32_t ck = TrackedCtrlKey(e);
        if (ck) touched[ck] = true;
        outO.push_back(e);
    }

    // Restore original chased controller value at t1 if the effect modified that controller and nothing sits at t1.
    if (t1 < 0xFFFFFFFFu) {
        for (const auto& kv : touched) {
            if (hasAtT1[kv.first]) continue;
            auto it = chaseBeforeT1.find(kv.first);
            if (it != chaseBeforeT1.end()) {
                Event restore = it->second;
                restore.tick = t1;
                outO.push_back(restore);
            }
        }
    }

    outN.insert(outN.end(), n2.begin(), n2.end());
    RebuildTrack(t, outN, outO);
}

// Scales expressive depth parameters by a master Intensity % macro (Modeler.dll / SEM 2.0 Variable concept).
inline void ApplyIntensityScale(int type, double* p, double scale) {
    if (std::fabs(scale - 1.0) < 1e-6) return;
    auto sc = [&](int idx) { p[idx] = ClampParam(type, idx, p[idx] * scale); };
    switch (type) {
    case FX_HUMANIZE:   sc(0); sc(1); sc(2); break;
    case FX_HUMANCC:    sc(0); sc(1); sc(2); sc(4); sc(5); sc(6); sc(8); break;
    case FX_BREATH:     sc(0); sc(6); break;
    case FX_STRUM:      sc(0); sc(4); break;
    case FX_ADSR:       sc(4); break;
    case FX_RUBATO:     sc(3); break;
    case FX_MELODICRUN: sc(4); sc(5); sc(6); sc(7); break;
    case FX_ORNAMENT:   sc(6); break;
    case FX_DRUMGROOVE: sc(2); sc(3); sc(4); sc(5); sc(6); sc(7); break;
    case FX_SHRUTI:     sc(2); break;
    case FX_GESTURE:    sc(0); break;
    default: break;
    }
}

// Applies a whole chain to a track (non-destructive callers work on a copy).
inline void ApplyChain(Track& t, const Song& ctx, const FxChain& chain, double intensityPct = 100.0) {
    ctx.phrase = PhraseCfg();                     // a Phrase Finder in the chain replaces these defaults
    const double scale = std::max(0.0, std::min(200.0, intensityPct)) / 100.0;
    int num = 4, den = 4; GetTimeSig(ctx, num, den);
    const uint32_t barTicks = (uint32_t)std::max(1, ctx.ppq * 4 / std::max(1, den) * num);
    for (const FxInstance& it : chain) {
        if (!it.enabled || it.type < 0 || it.type >= FX_COUNT) continue;
        double p[FX_MAXP];
        for (int k = 0; k < FX_MAXP; k++) p[k] = it.p[k];
        for (int k = 0; k < GetFxDesc(it.type).np; k++) p[k] = ClampParam(it.type, k, p[k]);
        ApplyIntensityScale(it.type, p, scale);
        const FxDesc& d = GetFxDesc(it.type);
        if (d.seedIdx >= 0 && RoundI(p[d.seedIdx]) == 0) p[d.seedIdx] = it.seed;   // stable "auto" seed
        std::unique_ptr<IEffect> fx = it.type == FX_GESTURE
            ? std::unique_ptr<IEffect>(new GestureFx(p[0], (unsigned)RoundI(p[1]), it.data)) : MakeEffect(it.type, p);
        if (!fx) continue;
        if (it.type == FX_AUTOPHRASE || it.mode == RANGE_ALL) { fx->Process(t, ctx); continue; }
        const int a = std::max(1, std::min(it.fromBar, it.toBar));      // From / To may be typed in either order
        const int b = std::max(1, std::max(it.fromBar, it.toBar));
        const uint32_t t0 = (uint32_t)(a - 1) * barTicks;
        const uint32_t t1 = (uint32_t)b * barTicks;                      // end of bar "To"
        if (it.mode == RANGE_USE) ProcessRange(t, ctx, *fx, t0, t1);
        else { ProcessRange(t, ctx, *fx, 0, t0); ProcessRange(t, ctx, *fx, t1, 0xFFFFFFFFu); }
    }
}

// ---- Sections: a part of a track (bars From..To) with an effect chain of its own
struct FxZone {
    int     fromBar = 1;
    int     toBar = 4;
    FxChain chain;
};
typedef std::vector<FxZone> FxZones;

inline void ZoneTicks(const Song& ctx, int fromBar, int toBar, uint32_t& t0, uint32_t& t1) {
    int num = 4, den = 4; GetTimeSig(ctx, num, den);
    const uint32_t barTicks = (uint32_t)std::max(1, ctx.ppq * 4 / std::max(1, den) * num);
    const int a = std::max(1, std::min(fromBar, toBar));
    const int b = std::max(1, std::max(fromBar, toBar));
    t0 = (uint32_t)(a - 1) * barTicks;
    t1 = (uint32_t)b * barTicks;                       // end of bar "To"
}

// a whole chain used as one effect (so that ProcessRange can run it on a part of a track)
class ChainFx : public IEffect {
public:
    explicit ChainFx(const FxChain& c, double intensityPct = 100.0) : c_(c), int_(intensityPct) {}
    void Process(Track& t, const Song& s) override { ApplyChain(t, s, c_, int_); }
private:
    const FxChain& c_;
    double int_;
};

// Runs the chain of every section on its own bars, one section after the other.
inline void ApplyZones(Track& t, const Song& ctx, const FxZones& zones, double intensityPct = 100.0) {
    for (const FxZone& z : zones) {
        bool any = false;
        for (const FxInstance& it : z.chain) if (it.enabled) any = true;
        if (!any) continue;
        uint32_t t0 = 0, t1 = 0;
        ZoneTicks(ctx, z.fromBar, z.toBar, t0, t1);
        ChainFx fx(z.chain, intensityPct);
        ProcessRange(t, ctx, fx, t0, t1);
    }
}

#include "fx/fx_overrides.h"

// Runs a chain using a per-bar Intensity % curve when OVL_INT points exist, otherwise flat intensityPct.
inline void ApplyChainWithIntensityCurve(Track& t, const Song& ctx, const FxChain& chain,
                                         double fallbackIntensityPct, const TrackOverrides& ov) {
    if (!ov.HasLane(OVL_INT)) {
        ApplyChain(t, ctx, chain, fallbackIntensityPct);
        return;
    }
    int num = 4, den = 4; GetTimeSig(ctx, num, den);
    const uint32_t barTicks = (uint32_t)std::max(1, ctx.ppq * 4 / std::max(1, den) * num);
    const uint32_t endTk = std::max(t.endTick, ctx.EndTick());
    const int nBars = std::max(1, (int)((endTk + barTicks - 1) / barTicks));
    TrackOverrides sortedOv = ov;
    sortedOv.ClampAndSort(OVL_INT);
    for (int bar = 0; bar < nBars; ++bar) {
        const uint32_t t0 = (uint32_t)bar * barTicks;
        const uint32_t t1 = (uint32_t)(bar + 1) * barTicks;
        const uint32_t mid = t0 + barTicks / 2;
        const double inten = sortedOv.EvalAt(OVL_INT, mid, fallbackIntensityPct);
        ChainFx fx(chain, inten);
        ProcessRange(t, ctx, fx, t0, t1);
    }
}

// Phrase settings that the chain will use (first enabled Phrase Finder, else the defaults).
inline PhraseCfg ChainPhraseCfg(const FxChain& chain) {
    for (const FxInstance& it : chain)
        if (it.enabled && it.type == FX_AUTOPHRASE) return PhraseCfgFromParams(it.p);
    return PhraseCfg();
}

// Phrase settings in force for the phrase-aware effects (Human Pitch/Mod/Expr, Breath, Rubato, Ornaments).
inline PhraseCfg ChainPhraseCfgInOrder(const FxChain& chain) {
    PhraseCfg cur, used; bool any = false;
    for (const FxInstance& it : chain) {
        if (!it.enabled) continue;
        if (it.type == FX_AUTOPHRASE) cur = PhraseCfgFromParams(it.p);
        else if (it.type == FX_HUMANCC || it.type == FX_BREATH || it.type == FX_RUBATO || it.type == FX_ORNAMENT) {
            used = cur; any = true;
        }
    }
    return any ? used : cur;
}


// ===========================================================================
//  Multi-File, Instrument-Aware Reference-to-Preset Analyzer
// ===========================================================================
enum LearnInstrClass {
    LEARN_AUTO = 0,
    LEARN_SITAR_SAROD,        // Sitar / Sarod (Plucked Fretless - Meend & Gamaka)
    LEARN_VEENA,              // Veena (Carnatic Plucked - Fast Gamaka & Mod)
    LEARN_BANSURI_FLUTE,      // Bansuri / Flute (Wind - Breath CC2 + Expr CC11)
    LEARN_SHEHNAI_NADASWARAM, // Shehnai / Nadaswaram (Reed - Breath CC2 + Expr CC11)
    LEARN_BOWED,              // Sarangi / Violin / Cello (Bowed Strings)
    LEARN_PLUCKED_FRETTED,    // Guitar / Harp / Mandolin (Plucked Fretted)
    LEARN_KEYBOARD,           // Piano / Organ / Accordion (Keyboard)
    LEARN_DRUMS,              // Drums & Percussion (Ch 10 / Tabla / Kit)
    LEARN_CLASS_COUNT
};

inline const wchar_t* LearnInstrClassName(int cls) {
    static const wchar_t* names[LEARN_CLASS_COUNT] = {
        L"Auto-detect from MIDI",
        L"Sitar / Sarod (Plucked Fretless - Meend & Gamaka)",
        L"Veena (Carnatic Plucked - Fast Gamaka & Mod)",
        L"Bansuri / Flute (Wind - Breath CC2 + Expr CC11)",
        L"Shehnai / Nadaswaram (Reed - Breath CC2 + Expr CC11)",
        L"Sarangi / Violin / Cello (Bowed Strings)",
        L"Guitar / Harp / Mandolin (Plucked Fretted)",
        L"Piano / Organ / Accordion (Keyboard)",
        L"Drums & Percussion (Ch 10 / Tabla / Kit)"
    };
    return names[Clamp(cls, 0, LEARN_CLASS_COUNT - 1)];
}

inline bool LearnPresetFromMIDIs(const std::vector<Song>& refs, int instrClass, FxChain& outChain, std::wstring& report) {
    outChain.clear(); report.clear();
    if (refs.empty()) { report = L"Please add at least one reference MIDI file."; return false; }

    struct FileStat {
        int ch = 0, melNotes = 0, ksIgnored = 0, cc64Cnt = 0, breathOut = 1;
        bool hasBreath = false, hasPB = false, hasMod = false, isDrum = false;
        double bendRange = 2.0, velMed = 90.0, velSpread = 16.0, medDurMs = 350.0;
        double chordFrac = 0.0, strumMs = 0.0;
        double overlapFrac = 0.0, overlapMs = 0.0;
        double graceRate = 0.0, graceMs = 40.0;
        double runRate = 0.0, runAltVel = 6.0;
        double pbActiveRate = 0.0, scoopC = 0.0, glideC = 0.0, meendPeakC = 0.0, fallC = 0.0, vibC = 0.0;
        double modPeak = 0.0;
        double ccP10 = 60.0, ccMed = 90.0, ccP90 = 120.0, avgSwell = 6.0, turbStd = 4.0;
    };

    auto medVec = [](std::vector<double> v, double def = 0.0) {
        if (v.empty()) return def;
        std::sort(v.begin(), v.end());
        return v[v.size() / 2];
    };

    // IQR-trimmed median across multiple files: rejects statistical outlier files
    auto robustPool = [&](const std::vector<double>& raw, double def, bool ignoreZeros, int& outliersDropped) -> double {
        std::vector<double> v;
        for (double x : raw) if (!ignoreZeros || x > 1e-6) v.push_back(x);
        if (v.empty()) return def;
        std::sort(v.begin(), v.end());
        if (v.size() >= 4) {
            const double q1 = v[v.size() / 4];
            const double q3 = v[(3 * v.size()) / 4];
            const double iqr = std::max(1e-6, q3 - q1);
            const double lo = q1 - 1.5 * iqr, hi = q3 + 1.5 * iqr;
            std::vector<double> inliers;
            for (double x : v) {
                if (x >= lo && x <= hi) inliers.push_back(x);
                else outliersDropped++;
            }
            if (!inliers.empty()) return inliers[inliers.size() / 2];
        }
        return v[v.size() / 2];
    };

    std::vector<FileStat> stats;
    int totalMelNotes = 0, totalKsIgnored = 0, gestures = 0;
    std::string lib, laneNames;
    typedef std::vector<std::pair<uint32_t, int> > Curve;
    struct Src { const Song* ref; std::vector<Note> notes; std::vector<TempoSeg> tempo; Curve pb, cc[GLANES]; double bend; };
    std::vector<Src> srcs;

    for (const Song& ref : refs) {
        if (ref.tracks.empty()) continue;
        std::vector<Note> allNotes;
        std::vector<Event> allOthers;
        for (const Track& tr : ref.tracks) {
            std::vector<Note> n; std::vector<Event> o;
            ExtractNotes(tr, n, o);
            allNotes.insert(allNotes.end(), n.begin(), n.end());
            allOthers.insert(allOthers.end(), o.begin(), o.end());
        }
        if (allNotes.empty()) continue;

        int cnt[16] = {};
        for (const Note& n : allNotes) cnt[n.ch & 15]++;
        int bestCh = -1;
        if (instrClass == LEARN_DRUMS && cnt[9] > 0) {
            bestCh = 9;
        } else {
            for (int ch = 0; ch < 16; ch++) {
                if (ch == 9) continue;
                if (cnt[ch] > 0 && (bestCh < 0 || cnt[ch] > cnt[bestCh])) bestCh = ch;
            }
            if (bestCh < 0) bestCh = 9;
        }

        std::vector<Note> rawCn;
        for (const Note& n : allNotes) if (n.ch == bestCh) rawCn.push_back(n);
        std::stable_sort(rawCn.begin(), rawCn.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        std::vector<TempoSeg> tempo = BuildTempoMap(ref);

        FileStat st;
        st.ch = bestCh;
        st.isDrum = (bestCh == 9 || instrClass == LEARN_DRUMS);

        // Instrument-aware keyswitch / Chikari trigger filtering
        std::vector<Note> cn;
        const bool filterKS = !st.isDrum && (instrClass != LEARN_KEYBOARD && instrClass != LEARN_PLUCKED_FRETTED);
        if (filterKS) {
            std::vector<int> midKeys;
            for (const Note& n : rawCn) if (n.key >= 36 && n.key <= 96) midKeys.push_back(n.key);
            if (midKeys.size() >= 8) {
                std::sort(midKeys.begin(), midKeys.end());
                const int medK = midKeys[midKeys.size() / 2];
                for (const Note& n : rawCn) {
                    if (n.key >= 36 && n.key <= 96 && std::abs((int)n.key - medK) <= 28 &&
                        ((instrClass != LEARN_AUTO && instrClass != LEARN_SITAR_SAROD && instrClass != LEARN_VEENA) || medK - (int)n.key <= 20)) cn.push_back(n);
                    else st.ksIgnored++;
                }
            }
        }
        if (cn.size() < 4) { cn = rawCn; st.ksIgnored = 0; }
        st.melNotes = (int)cn.size();
        totalMelNotes += st.melNotes;
        totalKsIgnored += st.ksIgnored;

        std::vector<double> vels, durs;
        for (const Note& n : cn) {
            vels.push_back((double)n.vel);
            durs.push_back(TickToMs(tempo, ref.ppq, n.end) - TickToMs(tempo, ref.ppq, n.start));
        }
        std::sort(vels.begin(), vels.end());
        st.velMed    = vels[vels.size() / 2];
        st.velSpread = vels.size() > 4 ? (vels[(size_t)(0.90 * (double)vels.size())] - vels[(size_t)(0.10 * (double)vels.size())]) : 14.0;
        st.medDurMs  = medVec(durs, 350.0);

        if (st.isDrum) { srcs.push_back({ &ref, rawCn, tempo, {}, {}, 2.0 }); stats.push_back(st); continue; }

        int rpnMsb = -1, rpnLsb = -1;
        for (const Event& e : allOthers) {
            if (!e.IsChannel() || e.Channel() != bestCh || (e.status & 0xF0) != 0xB0) continue;
            if (e.d1 == 101) rpnMsb = e.d2;
            else if (e.d1 == 100) rpnLsb = e.d2;
            else if (e.d1 == 6 && rpnMsb == 0 && rpnLsb == 0 && e.d2 >= 1 && e.d2 <= 24) { st.bendRange = (double)e.d2; break; }
        }

        std::vector<std::pair<uint32_t, int> > pb, cc1, cc2, cc11, cc64, cc74;
        for (const Event& e : allOthers) {
            if (!e.IsChannel() || e.Channel() != bestCh) continue;
            const int hi = e.status & 0xF0;
            if (hi == 0xE0) pb.push_back({ e.tick, (int)(e.d1 | (e.d2 << 7)) - 8192 });
            else if (hi == 0xB0) {
                if (e.d1 == 1)  cc1.push_back({ e.tick, (int)e.d2 });
                if (e.d1 == 2)  cc2.push_back({ e.tick, (int)e.d2 });
                if (e.d1 == 11) cc11.push_back({ e.tick, (int)e.d2 });
                if (e.d1 == 64) cc64.push_back({ e.tick, (int)e.d2 });
                if (e.d1 == 74) cc74.push_back({ e.tick, (int)e.d2 });
            }
        }
        auto sortPts = [](std::vector<std::pair<uint32_t, int> >& v) {
            std::stable_sort(v.begin(), v.end(), [](const std::pair<uint32_t, int>& a, const std::pair<uint32_t, int>& b) { return a.first < b.first; });
        };
        sortPts(pb); sortPts(cc1); sortPts(cc2); sortPts(cc11); sortPts(cc64); sortPts(cc74);
        srcs.push_back({ &ref, rawCn, tempo, pb, { cc11, cc2, cc1, cc64 }, st.bendRange });
        auto valAt = [](const std::vector<std::pair<uint32_t, int> >& c, uint32_t tk, int def) {
            auto it = std::upper_bound(c.begin(), c.end(), tk, [](uint32_t v, const std::pair<uint32_t, int>& p) { return v < p.first; });
            return it == c.begin() ? def : (it - 1)->second;
        };

        st.hasPB     = (pb.size() >= 10);
        std::vector<char> isChord;
        DetectChordNotes(cn, tempo, ref.ppq, isChord, 30.0);
        int chordNotes = 0, overlapCount = 0, connCount = 0;
        std::vector<double> strumSpreads, overlapMsList, graceDurs;
        for (size_t i = 0; i < cn.size(); i++) {
            if (isChord[i]) chordNotes++;
            const double s0 = TickToMs(tempo, ref.ppq, cn[i].start);
            const double e0 = TickToMs(tempo, ref.ppq, cn[i].end);
            const double dur = e0 - s0;
            if (i + 1 < cn.size()) {
                const double s1 = TickToMs(tempo, ref.ppq, cn[i + 1].start);
                const double dStart = s1 - s0;
                const double gap = s1 - e0;
                if (dStart > 1.0 && dStart <= 30.0) strumSpreads.push_back(dStart);
                if (dStart > 30.0 && gap <= 60.0 && gap >= -75.0) {
                    connCount++;
                    if (gap < -2.0) { overlapCount++; overlapMsList.push_back(-gap); }
                }
                if (!isChord[i] && dur >= 15.0 && dur < 85.0 && gap <= 40.0 &&
                    std::abs((int)cn[i + 1].key - (int)cn[i].key) >= 1 && std::abs((int)cn[i + 1].key - (int)cn[i].key) <= 4) {
                    graceDurs.push_back(dur);
                }
            }
        }
        st.chordFrac   = cn.empty() ? 0.0 : (double)chordNotes / (double)cn.size();
        st.strumMs     = medVec(strumSpreads, 0.0);
        st.overlapFrac = connCount >= 4 ? (double)overlapCount / (double)connCount : 0.0;
        st.overlapMs   = medVec(overlapMsList, 0.0);
        st.graceRate   = cn.empty() ? 0.0 : (double)graceDurs.size() / (double)cn.size();
        st.graceMs     = medVec(graceDurs, 40.0);

        int runNotes = 0;
        std::vector<double> altVelDiffs;
        size_t ri = 0;
        while (ri < cn.size()) {
            if (isChord[ri]) { ri++; continue; }
            size_t rj = ri + 1;
            while (rj < cn.size() && !isChord[rj]) {
                const double g = TickToMs(tempo, ref.ppq, cn[rj].start) - TickToMs(tempo, ref.ppq, cn[rj - 1].end);
                const int d = std::abs((int)cn[rj].key - (int)cn[rj - 1].key);
                if (g > 90.0 || d == 0 || d > 4) break;
                rj++;
            }
            if (rj - ri >= 3) {
                runNotes += (int)(rj - ri);
                for (size_t k = ri + 1; k < rj; k++) altVelDiffs.push_back(std::fabs((double)cn[k].vel - (double)cn[k - 1].vel));
                ri = rj;
            } else ri++;
        }
        st.runRate   = cn.empty() ? 0.0 : (double)runNotes / (double)cn.size();
        st.runAltVel = medVec(altVelDiffs, 6.0);

        if (st.hasPB || st.hasMod) {
            std::vector<double> scoopL, glideL, fallL, vibL, peakL;
            int pbActive = 0, preExitCnt = 0, connMono = 0;
            const double toCents = (st.bendRange * 100.0) / 8192.0;
            for (size_t i = 0; i < cn.size(); i++) {
                if (isChord[i]) continue;
                const double msS = TickToMs(tempo, ref.ppq, cn[i].start);
                const double msE = TickToMs(tempo, ref.ppq, cn[i].end);
                const double dur = msE - msS;
                if (dur < 100.0) continue;

                const double pb0   = (double)valAt(pb, cn[i].start, 0) * toCents;
                const double pbMid = (double)valAt(pb, (cn[i].start + cn[i].end) / 2, 0) * toCents;
                const double pbEnd = (double)valAt(pb, cn[i].end > 0 ? cn[i].end - 1 : 0, 0) * toCents;

                double peakAbs = 0.0;
                for (int k = 1; k <= 9; k++) {
                    const uint32_t tk = cn[i].start + (uint32_t)((double)(cn[i].end - cn[i].start) * (k / 10.0));
                    peakAbs = std::max(peakAbs, std::fabs((double)valAt(pb, tk, 0) * toCents));
                }
                if (peakAbs >= 25.0) { pbActive++; peakL.push_back(peakAbs); }
                if (pb0 < -15.0 && std::fabs(pbMid) < 40.0) scoopL.push_back(-pb0);
                if (i > 0 && !isChord[i - 1]) {
                    const double prevGap = msS - TickToMs(tempo, ref.ppq, cn[i - 1].end);
                    const int diff = (int)cn[i].key - (int)cn[i - 1].key;
                    if (prevGap <= 200.0 && diff != 0 && std::abs(diff) <= 12) {
                        connMono++;
                        if (std::fabs(pb0) >= 20.0) glideL.push_back(std::min(120.0, std::fabs(pb0) / (double)std::abs(diff)));
                    }
                }
                if (i + 1 < cn.size()) {
                    const double nextGap = TickToMs(tempo, ref.ppq, cn[i + 1].start) - msE;
                    const int diffNext = (int)cn[i + 1].key - (int)cn[i].key;
                    if (nextGap <= 200.0 && diffNext != 0 && std::abs(diffNext) <= 12 &&
                        (pbEnd - pbMid) * diffNext > 0 && std::fabs(pbEnd - pbMid) >= 20.0) preExitCnt++;
                    if (nextGap > 180.0 && (pbMid - pbEnd) > 25.0 && (pbMid - pbEnd) < 160.0) fallL.push_back(pbMid - pbEnd);
                }
                if (dur >= 450.0 && st.hasPB) {
                    double smp[9] = {}, lo = 1e9, hi = -1e9;
                    for (int k = 0; k < 9; k++) {
                        const uint32_t tk = cn[i].start + (uint32_t)((double)(cn[i].end - cn[i].start) * (0.25 + 0.55 * k / 8.0));
                        smp[k] = (double)valAt(pb, tk, 0) * toCents;
                        lo = std::min(lo, smp[k]); hi = std::max(hi, smp[k]);
                    }
                    int flips = 0, lastDir = 0;
                    for (int k = 1; k < 9; k++) {
                        double d = smp[k] - smp[k - 1];
                        int dir = (d > 2.5) ? 1 : ((d < -2.5) ? -1 : 0);
                        if (dir != 0 && lastDir != 0 && dir != lastDir) flips++;
                        if (dir != 0) lastDir = dir;
                    }
                    if (flips >= 2 && (hi - lo) > 4.0 && (hi - lo) < 60.0) vibL.push_back((hi - lo) * 0.5);
                }
            }
            st.pbActiveRate = cn.empty() ? 0.0 : (double)pbActive / (double)cn.size();
            st.scoopC       = medVec(scoopL, 0.0);
            st.glideC       = medVec(glideL, 0.0);
            st.meendPeakC   = medVec(peakL, 0.0);
            st.vibC         = medVec(vibL, 0.0);
            st.fallC        = (fallL.size() >= 3) ? medVec(fallL, 0.0)
                            : ((st.hasBreath && connMono > 4 && preExitCnt * 4 >= connMono) ? 80.0 : 0.0);
            if (st.hasMod) {
                std::vector<double> mv;
                for (const auto& p : cc1) if (p.second > 0) mv.push_back((double)p.second);
                if (!mv.empty()) { std::sort(mv.begin(), mv.end()); st.modPeak = mv[(size_t)(0.90 * (double)mv.size())]; }
            }
        }

        if (st.hasBreath) {
            const std::vector<std::pair<uint32_t, int> >* primary = &cc11;
            if (cc11.size() >= 10 && cc2.size() >= 10)      { st.breathOut = 3; primary = &cc11; }
            else if (cc2.size() >= 10 && cc11.size() < 10)  { st.breathOut = 2; primary = &cc2;  }
            else if (cc74.size() >= 10 && cc11.size() < 10) { st.breathOut = 4; primary = &cc74; }
            else                                            { st.breathOut = 1; primary = &cc11; }
            std::vector<double> vs;
            for (const auto& p : *primary) vs.push_back((double)p.second);
            std::sort(vs.begin(), vs.end());
            st.ccP10 = vs[(size_t)(0.10 * (double)vs.size())];
            st.ccMed = vs[vs.size() / 2];
            st.ccP90 = vs[(size_t)(0.90 * (double)vs.size())];
            double swellSum = 0.0; int swellCnt = 0;
            std::vector<double> stds;
            for (const Note& n : cn) {
                const double dur = TickToMs(tempo, ref.ppq, n.end) - TickToMs(tempo, ref.ppq, n.start);
                if (dur < 400.0) continue;
                const double vS = (double)valAt(*primary, n.start, (int)st.ccMed);
                const double vM = (double)valAt(*primary, (n.start + n.end) / 2, (int)st.ccMed);
                const double vE = (double)valAt(*primary, n.end > 0 ? n.end - 1 : 0, (int)st.ccMed);
                swellSum += (vM - 0.5 * (vS + vE)); swellCnt++;
                if (dur >= 700.0) {
                    double m = 0, s2 = 0;
                    for (int k = 0; k < 16; k++) {
                        double v = (double)valAt(*primary, n.start + (uint32_t)((n.end - n.start) * (0.2 + 0.6 * k / 15.0)), (int)st.ccMed);
                        m += v; s2 += v * v;
                    }
                    m /= 16.0;
                    stds.push_back(std::sqrt(std::max(0.0, s2 / 16.0 - m * m)));
                }
            }
            st.avgSwell = swellCnt > 0 ? (swellSum / swellCnt) : 8.0;
            st.turbStd  = medVec(stds, 5.0);
        }

        stats.push_back(st);
    }

    if (stats.empty()) { report = L"No usable notes were found in the selected MIDI file(s)."; return false; }

    auto makeFx = [](int type) {
        FxInstance f; f.type = type; f.enabled = true; f.mode = RANGE_ALL; f.fromBar = 1; f.toBar = 4; f.seed = 1;
        for (int k = 0; k < FX_MAXP; k++) f.p[k] = GetFxDesc(type).def[k];
        return f;
    };

    int outliers = 0;
    auto pool = [&](auto getter, double def, bool ignoreZeros) {
        std::vector<double> v;
        for (const FileStat& s : stats) v.push_back(getter(s));
        return robustPool(v, def, ignoreZeros, outliers);
    };

    int drumFiles = 0, breathFiles = 0, pbFiles = 0, modFiles = 0, pedalFiles = 0;
    for (const FileStat& s : stats) {
        if (s.isDrum) drumFiles++;
        if (s.hasBreath) breathFiles++;
        if (s.hasPB) pbFiles++;
        if (s.hasMod) modFiles++;
        if (s.cc64Cnt >= 6) pedalFiles++;
    }

    const double pVelMed     = pool([](const FileStat& s){ return s.velMed; }, 95.0, false);
    const double pVelSpread  = pool([](const FileStat& s){ return s.velSpread; }, 20.0, false);
    const double pMedDur     = pool([](const FileStat& s){ return s.medDurMs; }, 350.0, false);
    const double pChordFrac  = pool([](const FileStat& s){ return s.chordFrac; }, 0.0, false);
    const double pStrumMs    = pool([](const FileStat& s){ return s.strumMs; }, 0.0, true);
    const double pOverlapFrac= pool([](const FileStat& s){ return s.overlapFrac; }, 0.0, false);
    const double pOverlapMs  = pool([](const FileStat& s){ return s.overlapMs; }, 20.0, true);
    const double pGraceRate  = pool([](const FileStat& s){ return s.graceRate; }, 0.0, false);
    const double pGraceMs    = pool([](const FileStat& s){ return s.graceMs; }, 40.0, true);
    const double pRunRate    = pool([](const FileStat& s){ return s.runRate; }, 0.0, false);
    const double pRunAltVel  = pool([](const FileStat& s){ return s.runAltVel; }, 6.0, true);
    const double pPbAct      = pool([](const FileStat& s){ return s.pbActiveRate; }, 0.0, false);
    const double pScoop      = pool([](const FileStat& s){ return s.scoopC; }, 0.0, true);
    const double pGlide      = pool([](const FileStat& s){ return s.glideC; }, 0.0, true);
    const double pMeendPeak  = pool([](const FileStat& s){ return s.meendPeakC; }, 0.0, true);
    const double pFall       = pool([](const FileStat& s){ return s.fallC; }, 0.0, true);
    const double pVib        = pool([](const FileStat& s){ return s.vibC; }, 0.0, true);
    const double pMod        = pool([](const FileStat& s){ return s.modPeak; }, 0.0, true);
    const double pBendRange  = pool([](const FileStat& s){ return s.bendRange; }, 2.0, true);

    // Resolve effective instrument class when set to Auto-detect
    int cls = instrClass;
    if (cls == LEARN_AUTO) {
        if (drumFiles * 2 >= (int)stats.size()) cls = LEARN_DRUMS;
        else if (breathFiles * 2 >= (int)stats.size()) cls = (pMedDur < 220.0) ? LEARN_SHEHNAI_NADASWARAM : LEARN_BANSURI_FLUTE;
        else if (pChordFrac >= 0.20) cls = (pStrumMs >= 6.0) ? LEARN_PLUCKED_FRETTED : LEARN_KEYBOARD;
        else if (pbFiles > 0 && pPbAct >= 0.25) cls = (pMedDur < 250.0 && modFiles * 2 >= (int)stats.size()) ? LEARN_VEENA : LEARN_SITAR_SAROD;
        else cls = LEARN_KEYBOARD;
    }

    const bool isPluckedFretless = (cls == LEARN_SITAR_SAROD || cls == LEARN_VEENA);
    const bool isWindReed        = (cls == LEARN_BANSURI_FLUTE || cls == LEARN_SHEHNAI_NADASWARAM);

    // ---- Gesture library: what the player did on every note
    const bool fretless = (cls == LEARN_SITAR_SAROD || cls == LEARN_VEENA);
    const bool polyClass = (cls == LEARN_KEYBOARD || cls == LEARN_PLUCKED_FRETTED);
    const int regLo = fretless ? 20 : (polyClass ? 127 : 28), regHi = polyClass ? 127 : 28;
    auto minEv = [](int l) { return l == 3 ? 6u : (l == 2 ? 5u : 10u); };
    bool want[GLANES] = {}, wantBend = false;
    {
        size_t nb = 0, nc[GLANES] = {};
        for (const Src& src : srcs) {
            if (src.pb.size() >= 10) nb++;
            for (int l = 0; l < GLANES; l++) if (src.cc[l].size() >= minEv(l)) nc[l]++;
        }
        wantBend = nb > 0 && cls != LEARN_KEYBOARD;
        for (int l = 0; l < 2; l++) want[l] = !fretless && nc[l] * 2 >= srcs.size() && nc[l] > 0;
        want[2] = cls != LEARN_SITAR_SAROD && nc[2] * 4 >= srcs.size() && nc[2] > 0;
        want[3] = polyClass && nc[3] * 2 >= srcs.size() && nc[3] > 0;
    }
    const bool mirror = isWindReed && (want[0] || want[1]);       // winds drive both Expression and Breath
    if (mirror) want[0] = want[1] = true;
    for (const Src& src : srcs) {
        if (cls == LEARN_DRUMS) break;
        std::vector<Note> cn = src.notes, rep;
        KeepRegister(cn, regLo, regHi);
        std::vector<std::vector<size_t> > members;
        GroupChords(cn, src.tempo, src.ref->ppq, rep, members);
        const std::vector<GCtx> ctx = GestureContext(rep, src.tempo, src.ref->ppq);
        std::vector<int> vels;
        for (const Note& n : cn) vels.push_back(n.vel);
        std::sort(vels.begin(), vels.end());
        const int velMed = vels.empty() ? 90 : vels[vels.size() / 2];
        const Curve* cc[GLANES];
        for (int l = 0; l < GLANES; l++) cc[l] = src.cc[l].size() >= minEv(l) ? &src.cc[l] : nullptr;
        if (mirror) { if (!cc[0]) cc[0] = cc[1]; if (!cc[1]) cc[1] = cc[0]; }
        const bool bend = wantBend && src.pb.size() >= 10;
        bool any = bend || polyClass;
        for (int l = 0; l < GLANES; l++) any = any || (want[l] && cc[l]);
        if (!any) continue;
        auto at = [](const Curve& c, uint32_t tk, int def) {
            auto it = std::upper_bound(c.begin(), c.end(), tk, [](uint32_t v, const std::pair<uint32_t, int>& p) { return v < p.first; });
            return it == c.begin() ? def : (it - 1)->second;
        };
        for (size_t i = 0; i < rep.size() && gestures < 6000; i++, gestures++) {
            const double s0 = TickToMs(src.tempo, src.ref->ppq, rep[i].start);
            char head[64];
            std::snprintf(head, sizeof head, "%.0f,%d,%d,%d,", ctx[i].ms, ctx[i].interval, ctx[i].swara, ctx[i].start ? 1 : 0);
            lib += head;
            std::vector<uint32_t> ticks;
            for (int k = 0; k < 200 && (k == 0 || k * 20.0 < ctx[i].ms); k++)
                ticks.push_back(k == 0 ? rep[i].start : MsToTick(src.tempo, src.ref->ppq, s0 + k * 20.0));
            if (bend) for (uint32_t tk : ticks)
                lib += (char)('A' + 24 + Clamp(RoundI(at(src.pb, tk, 0) * src.bend * 100.0 / 8192.0 / 10.0), -24, 24));
            for (int l = 0; l < GLANES; l++) {
                if (!want[l] || !cc[l]) continue;
                lib += ':'; lib += GTAG[l];
                for (uint32_t tk : ticks) lib += G64[at(*cc[l], tk, l < 2 ? 127 : 0) * 63 / 127];
            }
            if (polyClass) { lib += ":V"; lib += G64[Clamp(32 + (rep[i].vel - velMed) / 2, 0, 63)]; }
            lib += '|';
        }
    }
    if (!lib.empty()) {
        lib = "@R" + std::to_string(regLo) + "," + std::to_string(regHi) + "|" + lib;
        const char* nm[GLANES] = { "expression", "breath", "modulation", "sustain pedal" };
        if (wantBend) laneNames += ", pitch bend";
        for (int l = 0; l < GLANES; l++) if (want[l]) laneNames += std::string(", ") + nm[l];
        if (polyClass) laneNames += ", velocity";
    }
    const bool useGest = !laneNames.empty();   // replay what was played instead of synthesising it
    const bool gestLoud = want[0] || want[1];

    if (cls == LEARN_DRUMS) {
        FxInstance dg = makeFx(FX_DRUMGROOVE);
        dg.p[0] = 0; dg.p[1] = 0; dg.p[2] = 0; dg.p[3] = 6; dg.p[4] = -3;
        dg.p[5] = Clamp(RoundI(pVelSpread / 3.0), 6, 22);
        dg.p[6] = 25; dg.p[7] = 5; dg.p[9] = 1;
        for (const Src& src : srcs)
            for (const Note& n : src.notes) {
                if (n.ch != 9 || gestures >= 6000) continue;
                double off = 0;
                const int step = DrumStep(*src.ref, src.tempo, n.start, off);
                char r[64];
                std::snprintf(r, sizeof r, "%d,%d,%d,%.0f|", n.key, step, n.vel, std::max(-40.0, std::min(40.0, off)));
                lib += r; gestures++;
            }
        if (gestures > 0) {
            FxInstance ge = makeFx(FX_GESTURE);
            ge.data = "@D|" + lib;
            outChain.push_back(ge);
        } else outChain.push_back(dg);
        wchar_t buf[384];
        swprintf(buf, 384, L"Analyzed %u drum file(s) (%d hits, median vel %.0f, spread %.0f).\r\nLearned the velocity and timing of every hit for replay (channel 10).",
                   (unsigned)stats.size(), totalMelNotes, pVelMed, pVelSpread);
        report = buf;
        return true;
    }

    const bool hasBreath = (breathFiles * 2 >= (int)stats.size()) && (isWindReed || cls == LEARN_BOWED || cls == LEARN_KEYBOARD);
    const bool hasPB     = (pbFiles > 0) && (cls != LEARN_KEYBOARD);
    const bool hasMod    = (modFiles * 4 >= (int)stats.size()) && (pMod >= 15.0);

    // 1. Phrase Finder
    if (hasPB || hasBreath || hasMod || pGraceRate >= 0.015) {
        FxInstance ap = makeFx(FX_AUTOPHRASE);
        ap.p[0] = 16; ap.p[1] = 48; ap.p[2] = 4; ap.p[3] = 50; ap.p[4] = 3;
        outChain.push_back(ap);
    }

    // 2. Ornament / Grace Notes (kan-swar)
    if (!useGest && (isPluckedFretless || isWindReed || cls == LEARN_BOWED) && (pGraceRate >= 0.012 || cls == LEARN_VEENA || cls == LEARN_SHEHNAI_NADASWARAM)) {
        FxInstance orn = makeFx(FX_ORNAMENT);
        orn.p[0] = (cls == LEARN_SHEHNAI_NADASWARAM) ? 2.0 : 1.0; // upper mordent for Shehnai/Nadaswaram, kan-swar for Sitar/Veena/Bansuri
        orn.p[1] = (cls == LEARN_VEENA || cls == LEARN_SHEHNAI_NADASWARAM) ? 3.0 : ((isPluckedFretless && pGraceRate >= 0.025) ? 2.0 : 1.0);
        orn.p[2] = (cls == LEARN_SHEHNAI_NADASWARAM) ? 2.0 : -2.0;
        orn.p[3] = Clamp(RoundI(pGraceMs), 28, (cls == LEARN_VEENA || cls == LEARN_SHEHNAI_NADASWARAM) ? 40 : 50);
        orn.p[4] = (cls == LEARN_VEENA) ? 260.0 : (isPluckedFretless ? 320.0 : 360.0);
        orn.p[5] = 78.0;
        orn.p[6] = Clamp(RoundI(38.0 + pGraceRate * 380.0), 42, 65);
        outChain.push_back(orn);
    }

    // 3. Strum / Guitar Accompaniment
    if ((cls == LEARN_PLUCKED_FRETTED || cls == LEARN_KEYBOARD) && pChordFrac >= 0.18) {
        FxInstance st = makeFx(FX_STRUM);
        st.p[0] = (cls == LEARN_PLUCKED_FRETTED) ? Clamp(RoundI(std::max(12.0, pStrumMs)), 10, 26)
                                                 : Clamp(RoundI(std::max(4.0, pStrumMs)), 4, 10);
        st.p[1] = 3; st.p[2] = 35; st.p[3] = 14; st.p[4] = 2;
        outChain.push_back(st);
    }

    // 4. Legato & Sustain Pedal (ONLY when musically appropriate)
    const bool wantPedal  = (cls == LEARN_KEYBOARD || cls == LEARN_PLUCKED_FRETTED) && (pedalFiles * 2 >= (int)stats.size());
    const bool wantLegato = (isWindReed || cls == LEARN_BOWED) && (pOverlapFrac >= 0.45);
    if (wantPedal || wantLegato) {
        FxInstance lp = makeFx(FX_LEGATOPEDAL);
        lp.p[0] = wantLegato ? (double)Clamp(RoundI(pOverlapMs), 10, 35) : 0.0;
        lp.p[1] = 110.0;
        lp.p[2] = (wantPedal && !want[3]) ? 1.0 : 0.0;
        lp.p[3] = 35.0; lp.p[4] = 280.0; lp.p[5] = 1.0;
        outChain.push_back(lp);
    }

    // 5. Humanize
    {
        FxInstance hu = makeFx(FX_HUMANIZE);
        hu.p[0] = (cls == LEARN_KEYBOARD || cls == LEARN_PLUCKED_FRETTED) ? 6.0 : (isPluckedFretless ? 4.0 : 3.0);
        hu.p[1] = polyClass ? 0.0 : (double)Clamp(RoundI(pVelSpread / 3.5), 2, 14);
        hu.p[2] = 2.0;
        outChain.push_back(hu);
    }

    // 6. Melodic Run Shaper (taans)
    if ((isPluckedFretless || isWindReed || cls == LEARN_BOWED) && pRunRate >= 0.15) {
        FxInstance mr = makeFx(FX_MELODICRUN);
        mr.p[0] = 4; mr.p[1] = 4; mr.p[2] = 85; mr.p[3] = 0;
        mr.p[4] = Clamp(RoundI(pRunAltVel * 0.65), 4, 10);
        mr.p[5] = 7.0;
        mr.p[6] = Clamp(RoundI(10.0 + pRunRate * 25.0), 12, 20);
        mr.p[7] = 0.0;
        outChain.push_back(mr);
    }

    // 7. Human Pitch / Mod / Expr
    double outScoop = 0, outGlide = 0, outVib = 0, outFall = 0;
    int outMod = 0;
    if (useGest) {
        FxInstance ge = makeFx(FX_GESTURE);
        ge.data = lib;
        outChain.push_back(ge);
    } else if (hasPB || hasMod) {
        if (isPluckedFretless) {
            // Sitar / Sarod / Veena: strong bidirectional split-meend (60-75 c/st) + mid-note gamaka arch + scoopOn = 2
            outGlide = std::max(pGlide, (pMeendPeak >= 45.0) ? std::min(75.0, 52.0 + pMeendPeak * 0.16) : 65.0);
            outGlide = std::max(58.0, std::min(75.0, outGlide));
            outScoop = (pScoop >= 15.0) ? std::max(35.0, std::min(80.0, pScoop * 0.65)) : 55.0;
            outVib   = (pVib >= 4.0) ? std::max(8.0, std::min(15.0, pVib * 0.55)) : 10.0;
            outFall  = 0.0; // triggers HumanControllersFx pluckedGamaka (split entry/exit meend + mid-note string-pull arch!)
            outMod   = (cls == LEARN_VEENA) ? Clamp(RoundI(std::max(55.0, pMod * 0.85)), 45, 80)
                                            : (hasMod ? Clamp(RoundI(pMod * 0.65), 25, 70) : 0);
        } else if (cls == LEARN_PLUCKED_FRETTED) {
            outGlide = std::min(35.0, pGlide);
            outScoop = std::min(50.0, pScoop);
            outVib   = std::min(16.0, pVib);
            outFall  = std::min(40.0, pFall);
            outMod   = hasMod ? Clamp(RoundI(pMod * 0.8), 15, 80) : 0;
        } else {
            outGlide = std::min(75.0, std::max(isWindReed ? 55.0 : 0.0, pGlide));
            outScoop = std::min(115.0, pScoop);
            outVib   = std::min(16.0, pVib);
            outFall  = std::min(115.0, std::max(isWindReed ? 80.0 : 0.0, pFall));
            outMod   = hasMod ? Clamp(RoundI(pMod * 0.9), 20, 95) : 0;
        }

        FxInstance pm = makeFx(FX_HUMANCC);
        pm.p[0] = (isPluckedFretless || cls == LEARN_PLUCKED_FRETTED) ? 2.0 : 3.0;
        pm.p[1] = RoundI(outVib);
        pm.p[2] = RoundI(outScoop);
        pm.p[3] = (isPluckedFretless || isWindReed) ? 2.0 : ((outScoop >= 15.0) ? 1.0 : 0.0); // scoopOn = 2 for Sitar/Veena/Winds!
        pm.p[4] = RoundI(outGlide);
        pm.p[5] = RoundI(outFall);
        pm.p[6] = (double)outMod;
        pm.p[7] = (cls == LEARN_VEENA) ? 420.0 : (isPluckedFretless ? 500.0 : 520.0);
        pm.p[8] = 0.0;
        outChain.push_back(pm);
    }

    // 8. Breath & Phrase Dynamics — Output = 3 (CC11 Expr + CC2 Breath) for Indian Winds/Reeds so Breath & Chiff are ALWAYS driven!
    double pCcP10 = 0, pCcMed = 0, pCcP90 = 0;
    int finalBreathOut = 1;
    if (hasBreath && !gestLoud) {
        std::vector<double> v10, v50, v90, vSw, vTb;
        int bOut = 1;
        for (const FileStat& s : stats) if (s.hasBreath) {
            v10.push_back(s.ccP10); v50.push_back(s.ccMed); v90.push_back(s.ccP90);
            vSw.push_back(s.avgSwell); vTb.push_back(s.turbStd); bOut = s.breathOut;
        }
        pCcP10 = robustPool(v10, 40.0, false, outliers);
        pCcMed = robustPool(v50, 75.0, false, outliers);
        pCcP90 = robustPool(v90, 115.0, false, outliers);
        const double pSw = robustPool(vSw, 8.0, false, outliers);
        const double pTb = robustPool(vTb, 5.0, false, outliers);

        // Wind / Reed instruments drive BOTH CC11 Expression AND CC2 Breath (Output = 3) so breath-controlled synths & chiff work!
        finalBreathOut = isWindReed ? 3 : bOut;

        const int floorPct = (pCcMed <= 68.0) ? Clamp(RoundI((95.0 - pCcMed) * 2.2), 40, 100) : 0;
        const int depthPct = Clamp(RoundI(55.0 + (pCcP90 - pCcP10) * 0.65), 50, 95);
        const int pulsePct = (pSw >= 8.0) ? 85 : ((pSw >= 3.0) ? 60 : 35);
        const int turbPct  = Clamp(RoundI(pTb * 3.0), isWindReed ? 20 : 10, 50);

        FxInstance br = makeFx(FX_BREATH);
        br.p[0] = (double)depthPct; br.p[1] = 55.0; br.p[2] = (double)pulsePct; br.p[3] = (double)turbPct;
        br.p[4] = 0.0; br.p[5] = 65.0; br.p[6] = (pVelSpread >= 15.0) ? 14.0 : 0.0;
        br.p[7] = (double)finalBreathOut; br.p[9] = (double)floorPct;
        outChain.push_back(br);
    }

    // 9. Controller Auto-Optimizer
    if (hasBreath || hasPB || hasMod) outChain.push_back(makeFx(FX_OPTIMIZE));

    wchar_t buf[1024];
    swprintf(buf, 1024,
        L"Analyzed %u reference MIDI file(s) as [%ls]\r\n"
        L"  Melody notes pooled: %d%ls | Bend range: +/-%g st | Outlier metrics trimmed: %d\r\n"
        L"  Velocity: median %.0f (spread %.0f) | Grace notes: %.1f%% (%.0f ms) | Melodic runs: %.1f%%\r\n"
        L"  Pitch Bend: scoop %.0fc, glide %.0fc/st, vibrato %.0fc, fall-off %.0fc | Mod peak: %d\r\n"
        L"  Breath / Expression: %ls\r\n"
        L"  Generated %u-effect chain and loaded it into the current track.",
        (unsigned)stats.size(), LearnInstrClassName(cls),
        totalMelNotes,
        totalKsIgnored > 0 ? (L" (" + std::to_wstring(totalKsIgnored) + L" keyswitch/drone triggers ignored)").c_str() : L"",
        pBendRange, outliers,
        pVelMed, pVelSpread, pGraceRate * 100.0, pGraceMs, pRunRate * 100.0,
        outScoop, outGlide, outVib, outFall, outMod,
        hasBreath ? (L"Output " + std::to_wstring(finalBreathOut) + (finalBreathOut == 3 ? L" (CC11 Expr + CC2 Breath)" : L" (CC11)")
                     + L" | p10=" + std::to_wstring(RoundI(pCcP10)) + L", med=" + std::to_wstring(RoundI(pCcMed)) + L", p90=" + std::to_wstring(RoundI(pCcP90))).c_str() : L"none",
        (unsigned)outChain.size());
    report = buf;
    if (useGest) report += L"\r\n  Replay: " + std::to_wstring(gestures) + L" played gestures stored (" + std::wstring(laneNames.begin() + 2, laneNames.end()) + L").";
    return !outChain.empty();
}

// Single-file convenience wrapper
inline bool LearnPresetFromMIDI(const Song& ref, FxChain& outChain, std::wstring& report, int instrClass = LEARN_AUTO) {
    return LearnPresetFromMIDIs(std::vector<Song>{ ref }, instrClass, outChain, report);
}

} // namespace mc
