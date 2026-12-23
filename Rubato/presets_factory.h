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
// presets_factory.h - Factory preset definitions, sorted alphabetically within each category.
// Included inside BuildFactoryPresets() in main.cpp.
// (c) 2026, O.Jagannatha Rao (JagiChan)
#pragma once

    // All presets are ordered alphabetically within each category (and sorted again in ScanPresets).
    const wchar_t* W = L"Wind - flutes and pipes";
    add(W, L"Bansuri (Indian bamboo flute)",       Chain{ AP(20,40,4,50,3), HU(3,2,2), PM(4,12,78,2,68,90,34,500), BR(92,50,85,48,80,90,4,3,98), OP(32,2,2,2,2,15) });
    add(W, L"Flute - Blues (bent & gritty)",       Chain{ AP(12,28,4,55,3), OR(1,1,-2,38,340,76,45), HU(5,8,4), PM(6,18,95,2,40,75,45,380), BR(88,48,78,52,85,78,18,1,55), OP(32,2,2,2,2,15) });
    add(W, L"Flute - Classical (orchestral pure)", Chain{ AP(24,48,4,40,3), HU(2,3,1), PM(2,10,20,1,0,0,28,600), BR(82,58,68,18,90,72,20,1,45), OP(32,2,2,2,2,15) });
    add(W, L"Flute - concert rubato & ornaments",  Chain{ AP(16,36,4,45,3), OR(1,1,-2,40,380,72,50), HU(3,4,2), MR(4,3,85,0,5,6,14,0), PM(4,10,45,2,0,0,38,440), BR(82,42,78,34,80,60,16,1), RU(103,100,92,40,3,45), OP(32,2,2,2,2,15) });
    add(W, L"Flute - Country (warm fiddle-like)",  Chain{ AP(16,32,4,45,3), HU(3,5,2), PM(3,11,35,2,18,22,26,460), BR(76,42,66,22,70,58,14,1,40), OP(32,2,2,2,2,15) });
    add(W, L"Flute - Folk / Celtic (cuts, dry)",   Chain{ AP(12,24,4,40,3), OR(2,2,2,22,190,82,65), HU(2,4,2), PM(2,0,15,3,0,0,0,600), BR(64,28,72,26,50,48,14,1,30), OP(32,2,2,2,2,15) });
    add(W, L"Flute - Jazz (swung & scoops)",       Chain{ AP(12,32,4,55,3), MR(3,4,95,0,7,8,16,0), HU(6,8,3), PM(5,16,68,2,22,58,42,500), BR(80,45,74,40,75,65,18,1,50), OP(32,2,2,2,2,15) });
    add(W, L"Flute - legato breathy",              Chain{ AP(12,20,4,40,3), HU(2,3,1), PM(4,8,55,2,0,0,28,420), BR(88,34,85,32,76,65,18,1), OP(32,2,2,2,2,15) });
    add(W, L"Flute - lyrical, song-length lines",  Chain{ AP(24,44,4,40,3), HU(3,4,2), PM(4,9,45,2,0,0,38,460), BR(82,40,78,30,85,60,16,1), OP(32,2,2,2,2,15) });
    add(W, L"Flute - Pop (clean studio hook)",     Chain{ AP(16,32,4,40,3), HU(2,3,1), PM(2,7,22,1,0,0,20,520), BR(60,34,54,16,65,50,12,1,28), OP(32,2,2,2,2,15) });
    add(W, L"Flute - Rock (driving & bright)",     Chain{ AP(12,28,4,50,3), HU(4,9,3), PM(5,20,55,3,28,45,58,340), BR(86,32,88,58,55,62,22,1,20), OP(32,2,2,2,2,15) });
    add(W, L"Flute - soft studio",                 Chain{ AP(24,48,4,40,3), HU(2,2,1), PM(3,6,30,2,0,0,24,480), BR(62,32,58,20,70,50,12,1), OP(32,2,2,2,2,15) });
    add(W, L"Ocarina",                             Chain{ AP(16,32,4,40,3), HU(3,3,2), PM(3,6,35,1,0,0,15,500), BR(60,35,50,10,60,55,10,1), OP(32,2,2,2,2,15) });
    add(W, L"Pan flute (breathy)",                 Chain{ AP(16,32,4,40,3), HU(3,4,2), PM(3,5,40,2,0,25,25,450), BR(85,40,80,55,70,60,16,1), OP(32,2,2,2,2,15) });
    add(W, L"Piccolo",                             Chain{ AP(16,28,4,40,3), HU(2,4,1), PM(2,4,25,2,0,0,20,400), BR(70,30,65,15,55,55,16,1), OP(32,2,2,2,2,15) });
    add(W, L"Recorder / whistle",                  Chain{ AP(16,32,4,40,3), HU(3,4,2), PM(2,2,20,2,0,0,10,500), BR(65,30,55,35,60,55,14,1), OP(32,2,2,2,2,15) });

    const wchar_t* R = L"Reed - sax, clarinet, oboe, accordion family";
    add(R, L"Accordion - lyrical solo",            Chain{ AP(16,32,4,40,3), VE(92,-2), HU(3,7,3), PM(2,4,65,1,6,5,15,475), BR(85,65,45,0,0,40,6,1), OP(32,2,2,2,2,15) });
    add(R, L"Accordion - rhythm fill",             Chain{ HU(3,10,6), ST(10,3,25,3,0), PM(2,3,0,0,0,0,0,550), OP(32,2,2,2,2,15) });
    add(R, L"Accordion / harmonium (bellows)",     Chain{ AP(16,32,4,40,3), HU(4,5,2), ST(3,3,25,8,2), PM(2,0,0,0,0,0,0,600), BR(60,60,25,0,35,55,14,1), OP(32,2,2,2,2,15) });
    add(R, L"Alto sax - ballad rubato & runs",     Chain{ AP(16,36,4,50,3), OR(1,1,-2,42,400,74,50), HU(4,5,2), MR(3,4,90,0,6,7,16,0), PM(4,16,50,2,12,60,50,500), BR(82,45,75,38,85,65,18,1), RU(103,99,90,40,3,45), OP(32,2,2,2,2,15) });
    add(R, L"Alto sax - expressive",               Chain{ AP(16,32,4,50,3), HU(4,5,2), PM(4,16,40,2,10,55,50,540), BR(82,45,80,38,85,65,20,1), OP(32,2,2,2,2,15) });
    add(R, L"Baritone sax - growly",               Chain{ AP(16,32,4,50,3), HU(5,6,3), PM(4,12,30,2,0,70,42,580), BR(80,45,80,45,90,65,22,1), OP(32,2,2,2,2,15) });
    add(R, L"Clarinet - smooth",                   Chain{ AP(20,40,4,40,3), HU(3,5,2), PM(3,5,15,1,0,0,14,540), BR(85,55,48,28,60,55,18,1), OP(32,2,2,2,2,15) });
    add(R, L"English horn / bassoon",              Chain{ AP(20,40,4,40,3), HU(3,4,2), PM(4,11,20,2,0,0,32,500), BR(72,42,58,30,70,55,16,1), OP(32,2,2,2,2,15) });
    add(R, L"Harmonica",                           Chain{ AP(12,24,4,40,3), HU(4,6,3), PM(3,8,45,2,0,25,25,400), BR(70,35,65,35,45,55,18,1), OP(32,2,2,2,2,15) });
    add(R, L"Oboe",                                Chain{ AP(20,40,4,40,3), HU(3,4,2), PM(4,12,20,2,0,0,34,460), BR(72,42,48,30,60,55,16,1), OP(32,2,2,2,2,15) });
    add(R, L"Sax - chords and fills",              Chain{ AP(16,32,4,50,3), VE(100,3), HU(2,14,4), PM(2,0,50,1,4,0,42,475), BR(90,65,25,0,60,45,4,1), OP(32,2,2,2,2,15) });
    add(R, L"Sax - crying: scoops and falls",      Chain{ AP(16,32,4,50,3), VE(100,-3), HU(2,12,0), PM(2,12,115,1,22,75,50,350), BR(92,65,40,0,95,70,4,1), OP(32,2,2,2,2,15) });
    add(R, L"Sax - legato, soft attack",           Chain{ AP(16,32,4,50,3), VE(98,0), HU(2,10,6), PM(2,4,60,1,0,0,85,650), BR(92,65,40,0,0,55,0,1), OP(32,2,2,2,2,15) });
    add(R, L"Shehnai (Indian reed)",               Chain{ AP(16,32,4,50,3), HU(4,5,2), PM(3,12,80,2,55,80,55,500), BR(88,55,70,25,65,55,14,3,85), OP(32,2,2,2,2,15) });
    add(R, L"Soprano sax",                         Chain{ AP(16,32,4,50,3), HU(4,5,2), PM(3,16,38,2,0,48,55,550), BR(80,40,75,20,80,60,20,1), OP(32,2,2,2,2,15) });
    add(R, L"Tenor sax - warm",                    Chain{ AP(16,32,4,50,3), HU(5,5,3), PM(3,15,35,2,0,65,50,650), BR(80,45,75,28,90,65,20,1), OP(32,2,2,2,2,15) });

    const wchar_t* B = L"Brass";
    add(B, L"Brass section",                       Chain{ AP(16,32,4,40,3), HU(7,6,3), PM(2,4,22,1,0,38,0,700), BR(70,40,55,5,60,55,20,1), OP(32,2,2,2,2,15) });
    add(B, L"French horn - warm",                  Chain{ AP(20,40,4,40,3), HU(5,5,3), PM(2,3,15,1,0,0,10,700), BR(70,50,40,8,95,55,18,1), OP(32,2,2,2,2,15) });
    add(B, L"Trombone - slides",                   Chain{ AP(16,28,4,50,3), HU(5,6,3), PM(3,5,25,2,35,50,20,700), BR(75,40,65,10,85,60,20,1), OP(32,2,2,2,2,15) });
    add(B, L"Trumpet - bright",                    Chain{ AP(16,28,4,50,3), HU(4,6,2), PM(3,6,28,2,0,55,25,700), BR(78,40,55,10,80,60,22,1), OP(32,2,2,2,2,15) });

    const wchar_t* S = L"Strings - bowed";
    add(S, L"Cello - deep",                        Chain{ AP(16,32,4,50,3), HU(5,5,3), PM(3,14,12,1,16,0,48,450), BR(58,40,55,0,35,35,16,1), OP(32,2,2,2,2,15) });
    add(S, L"Cello - romantic rubato",             Chain{ AP(20,44,4,45,3), OR(1,1,-2,55,500,70,45), HU(5,5,3), MR(3,4,100,0,5,6,14,0), PM(3,14,18,1,18,0,48,440), BR(65,50,55,0,40,40,16,1), RU(102,99,89,45,3,50), OP(32,2,2,2,2,15) });
    add(S, L"Contrabass",                          Chain{ AP(16,32,4,50,3), HU(7,5,3), PM(2,5,10,0,10,0,18,600), BR(50,30,45,0,40,30,14,1), OP(32,2,2,2,2,15) });
    add(S, L"Pizzicato strings",                   Chain{ HU(6,10,5) });
    add(S, L"String ensemble - slow swells",       Chain{ AP(32,64,4,40,3), HU(12,5,3), PM(2,7,0,0,0,0,25,500), BR(52,50,60,0,0,0,14,1), OP(32,2,2,2,2,15) });
    add(S, L"Strings - chords and fills",          Chain{ AP(32,64,4,40,3), VE(100,2), HU(2,18,2), PM(2,4,5,1,0,0,20,475), BR(88,65,40,0,8,35,6,1), OP(32,2,2,2,2,15) });
    add(S, L"Strings - soft, gentle vibrato",      Chain{ AP(32,64,4,40,3), VE(100,3), HU(2,2,0), PM(2,14,25,0,2,0,85,350), BR(88,65,20,0,80,30,4,1), OP(32,2,2,2,2,15) });
    add(S, L"Viola",                               Chain{ AP(16,32,4,50,3), HU(5,5,3), PM(3,14,15,1,14,0,50,400), BR(58,40,55,0,30,35,16,1), OP(32,2,2,2,2,15) });
    add(S, L"Violin - expressive",                 Chain{ AP(16,32,4,50,3), HU(4,5,3), PM(3,16,15,1,14,0,55,360), BR(58,40,55,0,25,35,16,1), OP(32,2,2,2,2,15) });
    add(S, L"Violin - solo rubato & baroque mordents", Chain{ AP(16,36,4,50,3), OR(2,3,2,36,360,78,50), HU(4,5,3), MR(4,3,80,0,6,7,15,0), PM(3,16,20,1,14,0,52,360), BR(62,45,55,0,30,40,16,1), RU(103,100,91,40,3,45), OP(32,2,2,2,2,15) });

    const wchar_t* P = L"Plucked - guitar, harp, bass";
    add(P, L"Bass guitar",                         Chain{ HU(4,5,3), PM(2,0,20,3,15,0,0,600), OP(32,2,2,2,2,15) });
    add(P, L"Guitar - lyric rhythm fill, spread chords", Chain{ ST(26,3,40,14,3,4,420,76,88), HU(3,5,2) });
    add(P, L"Guitar - lyrical accompaniment",      Chain{ ST(22,3,40,15,3,3,420,82,95), HU(4,5,2), PM(2,0,20,3,10,0,0,600), OP(32,2,2,2,2,15) });
    add(P, L"Guitar - pop / rock accompaniment",   Chain{ ST(15,3,35,14,2,1,420,78,82), HU(3,5,2), PM(1,0,16,3,0,0,0,600), OP(32,2,2,2,2,15) });
    add(P, L"Guitar - rhythm strumming",           Chain{ ST(14,3,35,12,2,2,420,74,80), HU(2,6,2) });
    add(P, L"Guitar - strumming",                  Chain{ ST(18,3,40,16,3,1,420,78,88), HU(4,6,2) });
    add(P, L"Guitar - tight strumming",            Chain{ ST(10,3,35,12,2,6,420,70,62), HU(2,5,2) });
    add(P, L"Guitar solo - frets gliding",         Chain{ AP(12,20,4,40,3), VE(85,0), HU(4,24,0), PM(2,0,0,0,15,0,55,600), OP(32,2,2,2,2,15) });
    add(P, L"Guitar solo - lyrical, bends and slides", Chain{ AP(12,20,4,40,3), VE(95,0), HU(4,4,2), PM(2,10,50,1,24,35,85,500), OP(32,2,2,2,2,15) });
    add(P, L"Guitar solo - slow attack, swells",   Chain{ AP(12,20,4,40,3), VE(95,0), HU(4,3,4), PM(2,4,35,2,10,5,80,350), BR(90,65,80,0,60,70,0,1), OP(32,2,2,2,2,15) });
    add(P, L"Guitar solo - vibrato and bending",   Chain{ AP(12,20,4,40,3), VE(100,-6), HU(4,16,1), PM(3,18,40,1,28,55,80,400), OP(32,2,2,2,2,15) });
    add(P, L"Harp",                                Chain{ ST(22,1,40,14,3,0,420,85,95), HU(4,5,2) });
    add(P, L"Harp - flowing w/ auto sustain pedal", Chain{ ST(22,1,40,14,3,0,420,85,95), HU(4,5,2), LP(0,120,1,40,320,1) });
    add(P, L"Nylon / acoustic guitar",             Chain{ ST(18,3,35,14,3,0,420,80,90), HU(4,5,2), PM(2,0,22,3,12,0,45,500), OP(32,2,2,2,2,15) });

    const wchar_t* MA = L"Mallets - vibraphone, marimba";
    add(MA, L"Marimba - warm wooden mallets",      Chain{ HU(5,12,4), ST(4,3,25,6,2) });
    add(MA, L"Vibraphone - natural dynamics",      Chain{ VE(90,-2), HU(2,20,8) });

    const wchar_t* K = L"Keys and voice";
    add(K, L"Choir / voice oohs",                  Chain{ AP(24,48,4,40,3), HU(10,5,3), PM(2,10,25,1,0,0,40,450), BR(65,50,60,10,85,55,14,1), OP(32,2,2,2,2,15) });
    add(K, L"Organ",                               Chain{ HU(3,0,2) });
    add(K, L"Piano - expressive w/ auto pedal",    Chain{ HU(7,8,3), ST(5,3,25,10,2), LP(0,120,1,35,300,1) });
    add(K, L"Piano - gentle human feel",           Chain{ HU(8,7,3), ST(4,3,25,8,2) });
    add(K, L"Vocal - Indian gamaka style",         Chain{ AP(20,40,4,40,3), HU(5,5,2), PM(3,12,55,2,55,40,55,450), BR(82,50,75,20,85,60,16,1,80), OP(32,2,2,2,2,15) });

    // ---- Ethnic: tuned directly against real human Indian classical MIDI recordings (bansuri, nadaswaram, sarod, shehnai,
    // sitar, surbahar, surnaii, veena, sarangi). Uses low drift (2-3c) so sustained notes stay purely in tune, gap-gated bidirectional meend
    // (with split pre-exit + entry glides on winds/bowed strings, and pure entry glides on plucked strings), scale-aware
    // kan-swar/mordents, and anti-pumping wind-controller CC11 curves.
    const wchar_t* X = L"Ethnic";
    add(X, L"Bansuri - Alap & kan-swar",           Chain{ AP(20,64,4,50,3), OR(1,1,-2,45,400,75,40), HU(3,2,2), MR(3,4,90,0,4,5,12,0), PM(4,12,82,2,72,110,36,560), BR(94,55,85,52,70,90,3,3,100), OP(32,2,2,2,2,15) });
    add(X, L"Bansuri - expressive",                Chain{ AP(20,64,4,50,3), HU(3,0,2), PM(4,12,82,2,72,120,38,600), BR(94,50,85,55,70,90,0,3,100), OP(32,2,2,2,2,15) });
    add(X, L"Mandolin - picked",                   Chain{ HU(4,14,2), PM(2,0,12,3,0,0,0,600), OP(32,2,2,2,2,15) });
    add(X, L"Nadaswaram - bright temple reed",     Chain{ AP(20,56,4,50,3), HU(3,12,2), PM(4,10,82,2,62,100,52,540), BR(92,65,42,44,65,88,14,3,88), OP(32,2,2,2,2,15) });
    add(X, L"Nadaswaram - temple concert (ornate)", Chain{ AP(16,48,4,50,3), OR(2,3,2,36,340,82,62), HU(3,8,2), MR(3,4,80,0,6,7,18,0), PM(4,10,82,2,62,95,54,480), BR(92,60,42,42,65,86,16,3,85), OP(32,2,2,2,2,15) });
    add(X, L"Sarangi - bowed gamaka",              Chain{ AP(20,64,4,50,3), HU(3,4,2), PM(3,10,50,2,70,40,85,550), BR(95,65,85,20,50,80,0,1,75), OP(32,2,2,2,2,15) });
    add(X, L"Sarangi - vocal bowing & meend",      Chain{ AP(20,56,4,50,3), OR(1,1,-1,50,420,72,60), HU(3,4,2), MR(3,3,95,0,4,5,14,0), PM(3,10,45,2,70,35,80,500), BR(95,65,85,15,45,70,8,1,75), OP(32,2,2,2,2,15) });
    add(X, L"Sarod - fretless slides",             Chain{ AP(16,48,4,50,3), HU(4,8,2), PM(2,10,55,2,68,0,0,500), OP(32,2,2,2,2,15) });
    add(X, L"Shehnai - festive taans & gamaka",    Chain{ AP(16,48,4,50,3), OR(2,3,2,35,320,80,65), HU(4,8,2), MR(3,3,75,0,6,7,16,0), PM(3,12,85,2,62,85,55,550), BR(92,65,75,34,65,86,14,3,85), OP(32,2,2,2,2,15) });
    add(X, L"Shehnai - reed with gamaka",          Chain{ AP(20,56,4,50,3), HU(4,12,2), PM(3,12,90,2,62,90,58,600), BR(92,70,75,38,65,84,12,3,88), OP(32,2,2,2,2,15) });
    add(X, L"Sitar - Jhala & taan runs",           Chain{ AP(16,40,4,45,3), OR(1,2,-2,36,300,78,50), HU(4,8,2), MR(4,4,70,0,8,8,20,0), PM(2,12,60,2,72,0,24,500), OP(40,2,2,2,2,15) });
    add(X, L"Sitar - meend and ringing strings",   Chain{ AP(16,48,4,50,3), HU(4,10,2), PM(2,12,65,2,72,0,26,500), OP(32,2,2,2,2,15) });
#if defined(RUBATO_ENABLE_NEXT_ETHNIC_PRESETS)
    add(X, L"Surbahar - deep bass meend",          Chain{ AP(16,48,4,50,3), HU(4,10,2), PM(2,10,60,2,75,0,22,580), OP(32,2,2,2,2,15) });
    add(X, L"Surnaii - folk reed & gamaka",        Chain{ AP(16,48,4,50,3), OR(1,1,-2,38,300,78,55), HU(4,12,2), MR(3,3,75,0,6,7,16,0), PM(3,12,85,2,62,90,54,520), BR(92,65,70,38,65,86,14,3,86), OP(32,2,2,2,2,15) });
#endif
    add(X, L"Veena - gamaka and sustain",          Chain{ AP(16,48,4,50,3), OR(1,3,-2,35,260,78,52), HU(4,10,2), PM(2,12,60,2,72,0,65,420), OP(32,2,2,2,2,15) });

    learned(X, L"Bansuri - learned from human playing", FG_BANSURI);
    learned(X, L"Nadaswaram - learned from human playing", FG_NADASWARAM);
    learned(X, L"Sitar - learned from human playing", FG_SITAR);
    learned(X, L"Veena - learned from human playing", FG_VEENA);

    const wchar_t* T = L"Tuning";       // choosing one ADDS the tuner to the chain
    add(T, L"Shruti - Arabic Maqam micro-tuning", Chain{ SH(-1,3,100,40,1) });
    add(T, L"Shruti - Carnatic 22-shruti tuning", Chain{ SH(-1,2,100,40,1) });
    add(T, L"Shruti - Hindustani 22-shruti tuning", Chain{ SH(-1,1,100,40,1) });
    add(T, L"Micro-tuning - Blues / Blue Notes", Chain{ SH(-1,4,100,40,1) });
    add(T, L"Micro-tuning - Just Intonation", Chain{ SH(-1,0,100,40,1) });

    const wchar_t* SC = L"Synth compatibility";   // choosing one ADDS the remapper to the end of the chain
    add(SC, L"Breath CC2 to expression CC11",                  Chain{ CR(2,11,0,127,0,127,0,0,0,1) });
    add(SC, L"Compress dynamics - CC11 limited to 40..110",    Chain{ CR(11,11,0,127,40,110,0,0,0,1) });
    add(SC, L"Dynamics - copy CC11 to mod wheel CC1 (keep both)", Chain{ CR(11,1,0,127,0,127,0,0,1,1) });
    add(SC, L"Dynamics - expression CC11 to brightness CC74",  Chain{ CR(11,74,0,127,0,127,0,0,0,1) });
    add(SC, L"Dynamics - expression CC11 to breath CC2",       Chain{ CR(11,2,0,127,0,127,0,0,0,1) });
    add(SC, L"Dynamics - expression CC11 to channel aftertouch", Chain{ CR(11,128,0,127,0,127,0,0,0,1) });
    add(SC, L"Dynamics - expression CC11 to mod wheel CC1",    Chain{ CR(11,1,0,127,0,127,0,0,0,1) });
    add(SC, L"Gentle curve - lift the soft CC11 values",       Chain{ CR(11,11,0,127,0,127,-40,0,0,1) });

    const wchar_t* D = L"Drums & Percussion";
    add(D, L"Ballad - soft brushes & pocket",      Chain{ DG(5, 1,  0, 10, -2, 10, 25, 5) });
    add(D, L"Blues - slow 6/8 & 12/8 shuffle",     Chain{ DG(4, 1, 42, 10, -2, 14, 35, 5) });
    add(D, L"Ethnic - Dadra (6-beat taal)",        Chain{ DG(6, 1,  0,  4, -2, 16, 40, 4) });
    add(D, L"Ethnic - Ektaal (12-beat taal)",      Chain{ DG(10,1,  0,  4, -2, 17, 45, 4) });
    add(D, L"Ethnic - Jhaptal (10-beat taal)",     Chain{ DG(9, 1,  0,  4, -2, 17, 40, 4) });
    add(D, L"Ethnic - Keherwa (8-beat taal)",      Chain{ DG(8, 1,  0,  4, -2, 16, 45, 4) });
    add(D, L"Ethnic - Rupak (7-beat taal)",        Chain{ DG(7, 1,  0,  3, -2, 17, 40, 4) });
    add(D, L"Ethnic - Teentaal (16-beat taal)",    Chain{ DG(11,1,  0,  4, -2, 18, 45, 4) });
    add(D, L"Jazz - swung ride & ghost snare",     Chain{ DG(3, 1, 40,  6, -3, 14, 45, 5) });
    add(D, L"Pop - tight studio pocket",           Chain{ DG(1, 1,  0,  5, -2, 11, 35, 3) });
    add(D, L"Rock - driving backbeat & pocket",    Chain{ DG(2, 1,  0,  9, -4, 15, 45, 4) });

    const wchar_t* G = L"General";
    add(G, L"Any instrument - gentle human feel",  Chain{ HU(8,6,3) });
    add(G, L"Any instrument - loose, laid-back",   Chain{ HU(14,8,5) });
    add(G, L"Auto sustain pedal (CC64 on chords)", Chain{ LP(0,120,1,35,280,1) });
    add(G, L"Legato overlap - solo winds & strings (25 ms)", Chain{ LP(25,120,0,35,250,1) });
    add(G, L"Legato overlap - tight synth / DNC (15 ms)",    Chain{ LP(15,90,0,35,250,1) });
    add(G, L"Swing the eighth notes",              Chain{ QU(8,100,0,33,0,0) });
    add(G, L"Tidy up: quantize to 1/16 (60%)",     Chain{ QU(16,60,0,0,0,0) });
