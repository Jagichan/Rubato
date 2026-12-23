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
// fx_overrides.h - Non-destructive graphical curve overrides and per-bar Intensity % curves.
// Platform independent (no Windows dependencies). Included by midi_fx.h inside namespace mc.
// (c) 2026, O.Jagannatha Rao (JagiChan)
#pragma once

enum OverrideLane {
    OVL_BEND   = 0,  // Pitch Bend (0..16383, center 8192)
    OVL_EXPR   = 1,  // CC11 Expression (0..127)
    OVL_MOD    = 2,  // CC1 Modulation (0..127)
    OVL_BREATH = 3,  // CC2 Breath (0..127)
    OVL_VOL    = 4,  // CC7 Volume (0..127)
    OVL_VEL    = 5,  // Note-On Velocity (1..127)
    OVL_INT    = 6,  // Per-bar FX Intensity % (0..200)
    OVL_COUNT  = 7
};

struct CurvePoint {
    uint32_t tick  = 0;
    int      value = 0;   // PB: 0..16383, CC: 0..127, Vel: 1..127, INT: 0..200
    uint8_t  mode  = 0;   // 0 = linear ramp, 1 = step/hold, 2 = legacy end-of-segment break
    int      seg   = 0;   // segment ID (points only connect to others in the same segment)
};

inline void OverrideLaneBounds(int l, int& lo, int& hi, int& defVal) {
    switch (l) {
    case OVL_BEND: lo = 0; hi = 16383; defVal = 8192; break;
    case OVL_VEL:  lo = 1; hi = 127;   defVal = 96;   break;
    case OVL_INT:  lo = 0; hi = 200;   defVal = 100;  break;
    default:       lo = 0; hi = 127;   defVal = 100;  break;
    }
}

inline int OverrideLaneCC(int l) {
    switch (l) {
    case OVL_EXPR:   return 11;
    case OVL_MOD:    return 1;
    case OVL_BREATH: return 2;
    case OVL_VOL:    return 7;
    default:         return -1;
    }
}

struct TrackOverrides {
    std::vector<CurvePoint> lane[OVL_COUNT];

    bool HasLane(int l) const { return l >= 0 && l < OVL_COUNT && !lane[l].empty(); }

    bool HasAny() const {
        for (int l = 0; l < OVL_COUNT; ++l) if (!lane[l].empty()) return true;
        return false;
    }

    void ClearLane(int l) {
        if (l >= 0 && l < OVL_COUNT) lane[l].clear();
    }

    void ClearAll() {
        for (int l = 0; l < OVL_COUNT; ++l) lane[l].clear();
    }

    void SortLane(int l) {
        if (l < 0 || l >= OVL_COUNT) return;
        std::stable_sort(lane[l].begin(), lane[l].end(),
            [](const CurvePoint& a, const CurvePoint& b) { return a.tick < b.tick; });
    }

    void ClampAndSort(int l) {
        if (l < 0 || l >= OVL_COUNT) return;
        int lo = 0, hi = 127, defV = 0;
        OverrideLaneBounds(l, lo, hi, defV);
        for (CurvePoint& pt : lane[l]) {
            pt.value = std::max(lo, std::min(hi, pt.value));
            if (pt.mode > 2) pt.mode = 0;
        }
        SortLane(l);
    }

    // Evaluates curve at `tick` (assumes lane is sorted by tick).
    // Points only connect within the same segment (same seg ID and no legacy mode==2 break).
    double EvalAt(int l, uint32_t tick, double fallback) const {
        if (l < 0 || l >= OVL_COUNT || lane[l].empty()) return fallback;
        const auto& pts = lane[l];
        size_t i = 0;
        while (i < pts.size()) {
            size_t segEnd = i;
            while (segEnd + 1 < pts.size() && pts[segEnd].mode != 2 && pts[segEnd + 1].seg == pts[i].seg) ++segEnd;
            const uint32_t s0 = pts[i].tick;
            const uint32_t s1 = pts[segEnd].tick;
            if (tick >= s0 && tick <= s1) {
                if (i == segEnd || s1 <= s0) return (double)pts[i].value;
                for (size_t k = i; k < segEnd; ++k) {
                    const CurvePoint& a = pts[k];
                    const CurvePoint& b = pts[k + 1];
                    if (tick >= a.tick && tick <= b.tick) {
                        if (a.mode == 1 || b.tick <= a.tick) return (tick == b.tick) ? (double)b.value : (double)a.value;
                        const double t = (double)(tick - a.tick) / (double)(b.tick - a.tick);
                        return (double)a.value + ((double)b.value - (double)a.value) * t;
                    }
                }
                return (double)pts[segEnd].value;
            }
            // Single segment with no explicit break still holds outside for backward compat
            if (i == 0 && segEnd == pts.size() - 1) {
                if (tick < s0) return (double)pts[i].value;
                if (tick > s1) return (double)pts[segEnd].value;
            }
            i = segEnd + 1;
        }
        return fallback;
    }
};

// Applies non-destructive user-drawn curve overrides for channel `ch` on top of processed track `t`.
// Each contiguous segment (split after any point with mode == 2) only replaces events within its own
// [segFirst.tick, segLast.tick] span; gaps between segments and outside spans are left untouched.
inline void ApplyCurveOverrides(Track& t, const Song& ctx, int ch, const TrackOverrides& ov) {
    if (ch < 0 || ch > 15 || !ov.HasAny()) return;

    const std::vector<TempoSeg> tempo = BuildTempoMap(ctx);
    const int ppq = std::max(1, ctx.ppq);

    // 1. Continuous controller & pitch bend lanes (0..4)
    for (int l = 0; l <= OVL_VOL; ++l) {
        if (!ov.HasLane(l)) continue;
        TrackOverrides sortedOv = ov;
        sortedOv.ClampAndSort(l);
        const auto& pts = sortedOv.lane[l];
        const int cc = OverrideLaneCC(l);
        const bool isBend = (l == OVL_BEND);

        int lo = 0, hi = 127, defV = 0;
        OverrideLaneBounds(l, lo, hi, defV);

        size_t sStart = 0;
        while (sStart < pts.size()) {
            size_t sEnd = sStart;
            while (sEnd + 1 < pts.size() && pts[sEnd].mode != 2 && pts[sEnd + 1].seg == pts[sStart].seg) ++sEnd;
            const uint32_t t0 = pts[sStart].tick;
            const uint32_t t1 = pts[sEnd].tick;

            // Remove existing matching events inside this segment's [t0, t1]
            t.events.erase(std::remove_if(t.events.begin(), t.events.end(),
                [&](const Event& e) {
                    if (!e.IsChannel() || e.Channel() != ch) return false;
                    if (e.tick < t0 || e.tick > t1) return false;
                    const int hiSt = e.status & 0xF0;
                    if (isBend) return hiSt == 0xE0;
                    return hiSt == 0xB0 && e.d1 == cc;
                }), t.events.end());

            // Build segment-local evaluation ticks (~8 ms grid + exact control points)
            std::vector<uint32_t> ticks;
            if (t0 == t1) {
                ticks.push_back(t0);
            } else {
                for (uint32_t tk = t0; tk < t1; ) {
                    ticks.push_back(tk);
                    uint32_t step = StepTicksAt(tempo, ppq, tk, 8.0);
                    if (step == 0) step = 1;
                    if (tk > t1 - step) break;
                    tk += step;
                }
                ticks.push_back(t1);
                for (size_t k = sStart; k <= sEnd; ++k) ticks.push_back(pts[k].tick);
                std::sort(ticks.begin(), ticks.end());
                ticks.erase(std::unique(ticks.begin(), ticks.end()), ticks.end());
            }

            int lastVal = -1;
            for (uint32_t tk : ticks) {
                const int v = Clamp(RoundI(sortedOv.EvalAt(l, tk, (double)defV)), lo, hi);
                if (v == lastVal && tk != t1) continue;
                Event e;
                e.tick = tk;
                if (isBend) {
                    e.status = (uint8_t)(0xE0 | ch);
                    e.d1 = (uint8_t)(v & 0x7F);
                    e.d2 = (uint8_t)((v >> 7) & 0x7F);
                } else {
                    e.status = (uint8_t)(0xB0 | ch);
                    e.d1 = (uint8_t)cc;
                    e.d2 = (uint8_t)v;
                }
                t.events.push_back(e);
                lastVal = v;
            }
            sStart = sEnd + 1;
        }
        SortTrack(t);
    }

    // 2. Velocity lane (5): overrides NoteOn velocity inside each segment's [t0, t1]
    if (ov.HasLane(OVL_VEL)) {
        TrackOverrides sortedOv = ov;
        sortedOv.ClampAndSort(OVL_VEL);
        const auto& pts = sortedOv.lane[OVL_VEL];
        size_t sStart = 0;
        while (sStart < pts.size()) {
            size_t sEnd = sStart;
            while (sEnd + 1 < pts.size() && pts[sEnd].mode != 2 && pts[sEnd + 1].seg == pts[sStart].seg) ++sEnd;
            const uint32_t t0 = pts[sStart].tick;
            const uint32_t t1 = pts[sEnd].tick;
            for (Event& e : t.events) {
                if (!e.IsNoteOn() || e.Channel() != ch) continue;
                if (e.tick < t0 || e.tick > t1) continue;
                e.d2 = (uint8_t)Clamp(RoundI(sortedOv.EvalAt(OVL_VEL, e.tick, (double)e.d2)), 1, 127);
            }
            sStart = sEnd + 1;
        }
    }
}
