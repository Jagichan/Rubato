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
// inspector.h - Expandable lower Inspector lane with Before/After diff overlay and
// non-destructive mouse-editable curve points (PB, CC11, CC1, CC2, CC7, Vel, INT%).
// (c) 2026, O.Jagannatha Rao (JagiChan)
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "midi_fx.h"

namespace RubatoInspector {

constexpr int INSPECTOR_BAR_H      = 26;    // collapsed header height (quick toggle + lane tabs)
constexpr int INSPECTOR_SPLITTER_H = 5;     // top resize handle when expanded
constexpr int INSPECTOR_MIN_H      = 110;   // minimum expanded height
constexpr int INSPECTOR_MAX_H      = 600;   // maximum expanded height

constexpr int IDM_INS_DEL     = 9201;
constexpr int IDM_INS_LINEAR  = 9202;
constexpr int IDM_INS_STEP    = 9203;
constexpr int IDM_INS_BREAK   = 9204;
constexpr int IDM_INS_CLEAR   = 9205;
constexpr int IDM_INS_COPYSEG = 9206;
constexpr int IDM_INS_PASTESEG = 9207;
constexpr int IDM_INS_SMOOTH  = 9208;
constexpr int IDM_INS_DELSEL  = 9209;

using CurvePts = std::vector<std::pair<uint32_t, int> >;

struct Host {
    HWND hwndParent = NULL;
    HFONT font = NULL;
    HFONT fontSmall = NULL;

    // Query callbacks into main window state
    std::function<bool()>               isLoaded;
    std::function<int()>                selectedTrack;
    std::function<int()>                lpw;              // left track-list width (aligns timeline)
    std::function<uint32_t()>           scrollTick;
    std::function<double()>             pxPerBeat;
    std::function<int()>                ppq;
    std::function<int()>                tsNum;
    std::function<int()>                tsDen;
    std::function<double()>             bendRange;
    std::function<double(int)>          bendScale;        // cents half-range for track i
    std::function<uint32_t()>           songEndTick;
    std::function<double(int)>          trackIntensity;
    std::function<const CurvePts*(int, int)> curCurve;    // (track, lane 0..5)
    std::function<const CurvePts*(int, int)> ghostCurve;  // (track, lane 0..5)
    std::function<mc::TrackOverrides*(int)>  overrides;   // mutable overrides for track i

    // Notification callbacks
    std::function<void()>               onPushUndo;
    std::function<void(int)>            onPointsChanged;  // live recompute track i
    std::function<void()>               onLayoutChanged;  // expand/collapse/resize
    std::function<void()>               onPrefsChanged;   // persist open/height/lane/diff
    std::function<void(const wchar_t*)> onStatus;
    std::function<bool(int)>            isBypassed;       // true when track is bypassed (A/B = A or global bypass)
    std::function<void(double)>         onZoom;           // zoom factor synced with main timeline
    std::function<void(double)>         onScrollTime;     // horizontal scroll in notches synced with main timeline
    std::function<bool()>               isPlaying;        // true while playback is active
    std::function<uint32_t()>           playTick;         // current playback tick
    std::function<uint32_t()>           startTick;        // current start-marker tick
    std::function<void(uint32_t)>       onSelectTick;     // move start/paste marker tick synced with main timeline
    std::function<const std::vector<mc::Note>*(int, int&, int&)> trackNotes; // (track, outMinKey, outMaxKey)
};

struct State {
    HWND hwnd       = NULL;
    HWND tip        = NULL;
    std::wstring lastTip;
    bool open       = false;    // starts collapsed by default
    int  savedH     = 180;      // remembered user-resized height when expanded
    int  lane       = 1;        // 0=PB, 1=EXP, 2=MOD, 3=BREATH, 4=VOL, 5=VEL, 6=INT%
    bool showDiff   = true;     // Before/After delta shading

    int  hoverPt    = -1;
    int  selPt      = -1;
    int  activeSeg  = -1;       // active segment ID (-1 = next click starts a brand new unique segment)
    uint8_t defaultMode = 0;    // 0 = linear ramp (default), 1 = step/hold (remembered across segments)
    bool pendingNewSeg = true;  // true after Esc / Right-click end: next click gets a fresh unique seg ID
    bool dragPt     = false;
    bool dragSplit  = false;
    bool drawingPencil = false;
    bool dragMarquee = false;
    bool hasMarqRect = false;               // persists after mouse-up until Esc / click away / lane change
    POINT marqStart = { 0, 0 };
    POINT marqEnd   = { 0, 0 };
    uint32_t marqT0 = 0, marqT1 = 0;        // tick span of persistent marquee selection
    double   marqV0 = 0.0, marqV1 = 0.0;    // display-value span of persistent marquee selection
    std::vector<int> selSet;                // indices of points selected via rectangular marquee
    std::vector<mc::CurvePoint> pencilPts;
    std::vector<mc::CurvePoint> clipSeg;    // copied points/segments (ticks relative to leftmost copied point)
    int  clipLane   = -1;
    int  dragStartY = 0;
    int  dragStartH = 0;
    bool undoPushedForDrag = false;
    ULONGLONG lastDragRefresh = 0;
    long hoverTick  = -1;
    int  hoverVal   = 0;

    Host host;
};

inline State& S() {
    static State s;
    return s;
}

inline COLORREF LaneCol(int l) {
    // Match exact LM[] colors from main.cpp so graphs look identical while editing
    switch (l) {
    case 0: return RGB(255, 190, 70);   // PITCH  (amber)
    case 1: return RGB(100, 215, 255);  // EXP    (cyan)
    case 2: return RGB(215, 140, 255);  // MOD    (lavender)
    case 3: return RGB(120, 240, 180);  // BREATH (mint)
    case 4: return RGB(250, 235, 100);  // VOL    (yellow)
    case 5: return RGB(255, 125, 145);  // VEL    (coral pink)
    case 6: return RGB(240, 140, 220);  // INT%   (magenta)
    default: return RGB(160, 165, 175);
    }
}

inline COLORREF BlendColor(COLORREF bg, COLORREF fg, double alpha) {
    int r = (int)std::llround(GetRValue(bg) * (1.0 - alpha) + GetRValue(fg) * alpha);
    int g = (int)std::llround(GetGValue(bg) * (1.0 - alpha) + GetGValue(fg) * alpha);
    int b = (int)std::llround(GetBValue(bg) * (1.0 - alpha) + GetBValue(fg) * alpha);
    return RGB(std::max(0, std::min(255, r)), std::max(0, std::min(255, g)), std::max(0, std::min(255, b)));
}

inline const wchar_t* LaneLabel(int l) {
    switch (l) {
    case 0: return L"PITCH";
    case 1: return L"EXP";
    case 2: return L"MOD";
    case 3: return L"BREATH";
    case 4: return L"VOL";
    case 5: return L"VEL";
    case 6: return L"INT%";
    default: return L"";
    }
}

inline int DesiredHeight() {
    State& st = S();
    if (!st.open) return INSPECTOR_BAR_H;
    return std::max(INSPECTOR_MIN_H, std::min(INSPECTOR_MAX_H, st.savedH));
}

inline void SetOpen(bool open, bool notify = true) {
    State& st = S();
    st.open = open;
    if (st.hwnd) InvalidateRect(st.hwnd, NULL, FALSE);
    if (notify && st.host.onLayoutChanged) st.host.onLayoutChanged();
    if (notify && st.host.onPrefsChanged) st.host.onPrefsChanged();
}

inline void ToggleOpen() {
    SetOpen(!S().open, true);
}

inline void Invalidate() {
    if (S().hwnd) InvalidateRect(S().hwnd, NULL, FALSE);
}

// Header layout hitboxes
inline RECT HeaderToggleRect() { return RECT{ 4, 3, 28, INSPECTOR_BAR_H - 3 }; }
inline RECT LaneBtnRect(int l) {
    int x = 34 + l * 58;
    return RECT{ x, 3, x + 55, INSPECTOR_BAR_H - 3 };
}
inline RECT DiffBtnRect()  { int x = 34 + 7 * 58 + 10; return RECT{ x, 3, x + 48, INSPECTOR_BAR_H - 3 }; }
inline RECT ClearBtnRect() { int x = 34 + 7 * 58 + 64; return RECT{ x, 3, x + 52, INSPECTOR_BAR_H - 3 }; }

inline bool PtInR(const RECT& r, int x, int y) {
    return x >= r.left && x < r.right && y >= r.top && y < r.bottom;
}

inline int CanvasTop() { return S().open ? (INSPECTOR_BAR_H + INSPECTOR_SPLITTER_H) : INSPECTOR_BAR_H; }

inline void ValueRange(int lane, int track, double& lo, double& hi) {
    State& st = S();
    if (lane == mc::OVL_BEND) {
        double sc = st.host.bendScale ? st.host.bendScale(track) : 200.0;
        if (sc < 25.0) sc = 25.0;
        lo = -sc; hi = sc;
    } else if (lane == mc::OVL_INT) {
        lo = 0.0; hi = 200.0;
    } else if (lane == mc::OVL_VEL) {
        lo = 1.0; hi = 127.0;
    } else {
        lo = 0.0; hi = 127.0;
    }
}

// Converts raw stored value (e.g. PB 0..16383) to display value (e.g. cents)
inline double RawToDisp(int lane, int raw) {
    if (lane == mc::OVL_BEND) {
        double br = S().host.bendRange ? S().host.bendRange() : 2.0;
        return (double)(raw - 8192) * (br * 100.0) / 8192.0;
    }
    return (double)raw;
}

inline int DispToRaw(int lane, double disp) {
    int lo = 0, hi = 127, defV = 0;
    mc::OverrideLaneBounds(lane, lo, hi, defV);
    if (lane == mc::OVL_BEND) {
        double br = std::max(0.5, S().host.bendRange ? S().host.bendRange() : 2.0);
        int v = (int)std::llround(8192.0 + disp * 8192.0 / (br * 100.0));
        return std::max(lo, std::min(hi, v));
    }
    return std::max(lo, std::min(hi, (int)std::llround(disp)));
}

inline int TickToX(uint32_t tk) {
    State& st = S();
    const int lpw = st.host.lpw ? st.host.lpw() : 0;
    const uint32_t stTk = st.host.scrollTick ? st.host.scrollTick() : 0;
    const double ppb = st.host.pxPerBeat ? st.host.pxPerBeat() : 40.0;
    const int ppq = std::max(1, st.host.ppq ? st.host.ppq() : 480);
    return lpw + (int)std::llround((double)((int64_t)tk - (int64_t)stTk) * ppb / (double)ppq);
}

inline uint32_t XToTick(int x) {
    State& st = S();
    const int lpw = st.host.lpw ? st.host.lpw() : 0;
    const uint32_t stTk = st.host.scrollTick ? st.host.scrollTick() : 0;
    const double ppb = std::max(1.0, st.host.pxPerBeat ? st.host.pxPerBeat() : 40.0);
    const int ppq = std::max(1, st.host.ppq ? st.host.ppq() : 480);
    double tk = (double)stTk + (double)(x - lpw) * (double)ppq / ppb;
    return (uint32_t)std::max(0.0, tk);
}

inline int DispToY(double disp, double lo, double hi, int cTop, int cBot) {
    const int pad = 8;
    const int h = std::max(10, (cBot - cTop) - 2 * pad);
    double f = (hi > lo) ? (disp - lo) / (hi - lo) : 0.5;
    f = std::max(0.0, std::min(1.0, f));
    return cBot - pad - (int)std::llround(f * (double)h);
}

inline double YToDisp(int y, double lo, double hi, int cTop, int cBot) {
    const int pad = 8;
    const int h = std::max(10, (cBot - cTop) - 2 * pad);
    double f = (double)(cBot - pad - y) / (double)h;
    f = std::max(0.0, std::min(1.0, f));
    return lo + f * (hi - lo);
}

inline void FillR(HDC dc, int l, int t, int r, int b, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c);
    RECT rc = { l, t, r, b };
    FillRect(dc, &rc, br);
    DeleteObject(br);
}

inline void FrameR(HDC dc, int l, int t, int r, int b, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c);
    RECT rc = { l, t, r, b };
    FrameRect(dc, &rc, br);
    DeleteObject(br);
}

inline int SamplePtsAt(const CurvePts* pts, uint32_t tk, int fallback) {
    if (!pts || pts->empty()) return fallback;
    if (pts->size() == 1 || tk <= pts->front().first) return pts->front().second;
    if (tk >= pts->back().first) return pts->back().second;
    auto it = std::lower_bound(pts->begin(), pts->end(), std::make_pair(tk, 0),
        [](const std::pair<uint32_t, int>& a, const std::pair<uint32_t, int>& b) { return a.first < b.first; });
    if (it == pts->begin()) return it->second;
    auto prev = it - 1;
    if (it == pts->end() || it->first == prev->first) return prev->second;
    return prev->second; // step hold matches MIDI CC/PB semantics
}

inline int HitTestPoint(int x, int y, int track, int lane, int cTop, int cBot) {
    State& st = S();
    if (!st.host.overrides) return -1;
    mc::TrackOverrides* ov = st.host.overrides(track);
    if (!ov || !ov->HasLane(lane)) return -1;
    double lo = 0, hi = 127;
    ValueRange(lane, track, lo, hi);
    const auto& pts = ov->lane[lane];
    int best = -1, bestD2 = 100; // 10 px hit radius
    for (int i = 0; i < (int)pts.size(); ++i) {
        int px = TickToX(pts[(size_t)i].tick);
        int py = DispToY(RawToDisp(lane, pts[(size_t)i].value), lo, hi, cTop, cBot);
        int dx = x - px, dy = y - py;
        int d2 = dx * dx + dy * dy;
        if (d2 <= bestD2) { bestD2 = d2; best = i; }
    }
    return best;
}

inline void DrawCurvePolyline(HDC dc, const CurvePts* pts, int lane, double lo, double hi,
                              int lpw, int W, int cTop, int cBot, COLORREF col, int width, int style) {
    if (!pts || pts->empty()) return;
    HPEN pen = CreatePen(style, width, col);
    HGDIOBJ old = SelectObject(dc, pen);
    bool started = false;
    int lastY = 0;
    for (size_t i = 0; i < pts->size(); ++i) {
        int x = TickToX((*pts)[i].first);
        int y = DispToY(RawToDisp(lane, (*pts)[i].second), lo, hi, cTop, cBot);
        if (!started) {
            MoveToEx(dc, x, y, NULL);
            started = true;
        } else {
            if (lane != mc::OVL_VEL) LineTo(dc, x, lastY); // step-hold horizontal
            LineTo(dc, x, y);
        }
        lastY = y;
        if (x > W + 40) break;
    }
    if (started && lane != mc::OVL_VEL) LineTo(dc, W, lastY);
    SelectObject(dc, old);
    DeleteObject(pen);
}

inline void Paint(HWND hwnd, HDC dc, const RECT& rc) {
    State& st = S();
    const int W = rc.right - rc.left;
    const int H = rc.bottom - rc.top;
    if (W <= 0 || H <= 0) return;

    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, W, H);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    SetBkMode(mem, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(mem, st.host.fontSmall ? st.host.fontSmall : GetStockObject(DEFAULT_GUI_FONT));

    // Header bar (always visible even when collapsed)
    FillR(mem, 0, 0, W, INSPECTOR_BAR_H, RGB(228, 230, 236));
    FillR(mem, 0, 0, W, 1, RGB(165, 168, 178));
    FillR(mem, 0, INSPECTOR_BAR_H - 1, W, INSPECTOR_BAR_H, RGB(165, 168, 178));

    // Quick Collapse / Expand button (Unicode escapes avoid MSVC codepage mojibake)
    RECT tg = HeaderToggleRect();
    FillR(mem, tg.left, tg.top, tg.right, tg.bottom, st.open ? RGB(70, 125, 210) : RGB(206, 210, 220));
    FrameR(mem, tg.left, tg.top, tg.right, tg.bottom, RGB(115, 120, 132));
    SetTextColor(mem, st.open ? RGB(255, 255, 255) : RGB(25, 25, 35));
    DrawTextW(mem, st.open ? L"\x25BC" : L"\x25B2", -1, &tg, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    const int track = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
    const bool bypassed = (track >= 0 && st.host.isBypassed && st.host.isBypassed(track));
    mc::TrackOverrides* ov = (track >= 0 && st.host.overrides) ? st.host.overrides(track) : nullptr;

    // 7 Lane tabs (dark text on bright pastel LM[] colors for crisp contrast)
    for (int l = 0; l < mc::OVL_COUNT; ++l) {
        RECT r = LaneBtnRect(l);
        const bool active = (st.lane == l);
        const bool hasOvr = (ov && ov->HasLane(l));
        COLORREF c = LaneCol(l);
        FillR(mem, r.left, r.top, r.right, r.bottom, active ? c : (hasOvr ? RGB(240, 240, 248) : RGB(214, 216, 224)));
        FrameR(mem, r.left, r.top, r.right, r.bottom, active ? RGB(30, 30, 40) : (hasOvr ? c : RGB(130, 134, 144)));
        SetTextColor(mem, RGB(20, 22, 30));
        std::wstring lbl = LaneLabel(l);
        if (hasOvr) lbl += L"*";
        DrawTextW(mem, lbl.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    // Diff button
    RECT dr = DiffBtnRect();
    FillR(mem, dr.left, dr.top, dr.right, dr.bottom, st.showDiff ? RGB(54, 150, 96) : RGB(214, 216, 224));
    FrameR(mem, dr.left, dr.top, dr.right, dr.bottom, RGB(120, 124, 134));
    SetTextColor(mem, st.showDiff ? RGB(255, 255, 255) : RGB(25, 25, 35));
    DrawTextW(mem, L"Diff", -1, &dr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Clear button
    RECT cr = ClearBtnRect();
    const bool canClr = (ov && ov->HasLane(st.lane));
    FillR(mem, cr.left, cr.top, cr.right, cr.bottom, canClr ? RGB(230, 175, 170) : RGB(214, 216, 224));
    FrameR(mem, cr.left, cr.top, cr.right, cr.bottom, RGB(120, 124, 134));
    SetTextColor(mem, canClr ? RGB(60, 10, 10) : RGB(120, 120, 130));
    DrawTextW(mem, L"Clear", -1, &cr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Readout on the right side of header (pure ASCII separators)
    RECT infoRc = { cr.right + 12, 2, W - 8, INSPECTOR_BAR_H - 2 };
    SetTextColor(mem, RGB(45, 48, 60));
    if (track < 0) {
        DrawTextW(mem, L"Inspector: select a track to view/edit curves  (click Expand to open)", -1, &infoRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    } else if (bypassed) {
        int nPts = ov ? (int)ov->lane[st.lane].size() : 0;
        wchar_t buf[160];
        swprintf(buf, 160, L"Track %d | %ls  [FX Bypassed (A) - %d pt%ls hidden; switch A/B to B to edit]",
                 track + 1, LaneLabel(st.lane), nPts, nPts == 1 ? L"" : L"s");
        DrawTextW(mem, buf, -1, &infoRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    } else if (!st.open) {
        int nPts = ov ? (int)ov->lane[st.lane].size() : 0;
        wchar_t buf[128];
        swprintf(buf, 128, L"Track %d | %ls  (%d edited pt%ls)  - click Expand to open",
                 track + 1, LaneLabel(st.lane), nPts, nPts == 1 ? L"" : L"s");
        DrawTextW(mem, buf, -1, &infoRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    } else {
        int nPts = ov ? (int)ov->lane[st.lane].size() : 0;
        wchar_t buf[192];
        if (st.hoverTick >= 0) {
            const int ppq = std::max(1, st.host.ppq ? st.host.ppq() : 480);
            const int num = std::max(1, st.host.tsNum ? st.host.tsNum() : 4);
            const int den = std::max(1, st.host.tsDen ? st.host.tsDen() : 4);
            const int barTicks = std::max(1, ppq * 4 / den * num);
            const int beatTicks = std::max(1, ppq * 4 / den);
            int bar = (int)(st.hoverTick / barTicks) + 1;
            int beat = (int)((st.hoverTick % barTicks) / beatTicks) + 1;
            swprintf(buf, 192, L"Bar %d:%d  tk %ld  |  %ls %d  |  %d pt%ls  (Ctrl+click=new, drag=select, Alt+drag=draw, Esc=end)",
                     bar, beat, st.hoverTick, LaneLabel(st.lane), st.hoverVal, nPts, nPts == 1 ? L"" : L"s");
        } else {
            swprintf(buf, 192, L"Track %d | %ls  |  %d pt%ls  (Ctrl+click=new, drag=select, Alt+drag=draw, Ctrl+C/V, Esc=end)",
                     track + 1, LaneLabel(st.lane), nPts, nPts == 1 ? L"" : L"s");
        }
        DrawTextW(mem, buf, -1, &infoRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    if (st.open) {
        // Splitter bar
        FillR(mem, 0, INSPECTOR_BAR_H, W, INSPECTOR_BAR_H + INSPECTOR_SPLITTER_H, RGB(198, 202, 212));
        FillR(mem, W / 2 - 24, INSPECTOR_BAR_H + 2, W / 2 + 24, INSPECTOR_BAR_H + 3, RGB(120, 125, 138));

        const int cTop = CanvasTop();
        const int cBot = H;
        const int lpw = std::max(0, st.host.lpw ? st.host.lpw() : 0);
        const COLORREF canvasBg = RGB(40, 44, 54);

        // Background: light left gutter for axis labels, dark slate canvas matching main track strips
        FillR(mem, 0, cTop, lpw, cBot, RGB(236, 238, 244));
        FillR(mem, lpw, cTop, W, cBot, canvasBg);
        FillR(mem, lpw - 1, cTop, lpw, cBot, RGB(130, 134, 146));

        if (track >= 0) {
            double lo = 0, hi = 127;
            ValueRange(st.lane, track, lo, hi);

            // Horizontal value grid & left gutter labels
            HPEN gPen = CreatePen(PS_SOLID, 1, RGB(58, 63, 76));
            HGDIOBJ oldP = SelectObject(mem, gPen);
            for (int k = 0; k <= 4; ++k) {
                double val = lo + (hi - lo) * (double)k / 4.0;
                int y = DispToY(val, lo, hi, cTop, cBot);
                MoveToEx(mem, lpw, y, NULL);
                LineTo(mem, W, y);
                wchar_t lb[32];
                if (st.lane == mc::OVL_BEND) swprintf(lb, 32, L"%+.0fc", val);
                else if (st.lane == mc::OVL_INT) swprintf(lb, 32, L"%.0f%%", val);
                else swprintf(lb, 32, L"%.0f", val);
                RECT lr = { 4, y - 8, lpw - 8, y + 8 };
                SetTextColor(mem, RGB(65, 68, 82));
                DrawTextW(mem, lb, -1, &lr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            }
            SelectObject(mem, oldP);
            DeleteObject(gPen);

            // Vertical bar / beat grid aligned with main arrange view
            const int ppq = std::max(1, st.host.ppq ? st.host.ppq() : 480);
            const int num = std::max(1, st.host.tsNum ? st.host.tsNum() : 4);
            const int den = std::max(1, st.host.tsDen ? st.host.tsDen() : 4);
            const uint32_t barTicks = (uint32_t)std::max(1, ppq * 4 / den * num);
            const uint32_t beatTicks = (uint32_t)std::max(1, ppq * 4 / den);
            const uint32_t tStart = XToTick(lpw);
            const uint32_t tEnd = XToTick(W);
            uint32_t firstBar = (tStart / barTicks) * barTicks;
            HPEN bPen = CreatePen(PS_SOLID, 1, RGB(82, 88, 106));
            HPEN btPen = CreatePen(PS_SOLID, 1, RGB(52, 56, 68));
            for (uint32_t tk = firstBar; tk <= tEnd + barTicks; tk += beatTicks) {
                int x = TickToX(tk);
                if (x < lpw) continue;
                if (x > W) break;
                const bool isBar = (tk % barTicks) == 0;
                SelectObject(mem, isBar ? bPen : btPen);
                MoveToEx(mem, x, cTop, NULL);
                LineTo(mem, x, cBot);
                if (isBar) {
                    wchar_t bn[16];
                    swprintf(bn, 16, L"%u", (unsigned)(tk / barTicks + 1));
                    RECT br = { x + 3, cTop + 1, x + 36, cTop + 15 };
                    SetTextColor(mem, RGB(155, 162, 180));
                    DrawTextW(mem, bn, -1, &br, DT_LEFT | DT_TOP | DT_SINGLELINE);
                }
            }
            DeleteObject(bPen);
            DeleteObject(btPen);

            // Clip curves strictly to the timeline canvas area
            HRGN rgn = CreateRectRgn(lpw, cTop, W, cBot);
            SelectClipRgn(mem, rgn);

            // Faint piano-roll Note Overlay behind curves so gestures align to exact note start/end ticks
            if (st.host.trackNotes) {
                int minK = 60, maxK = 72;
                const auto* notes = st.host.trackNotes(track, minK, maxK);
                if (notes && !notes->empty()) {
                    const int span = std::max(1, maxK - minK);
                    const int pad = 10;
                    const int availH = std::max(12, (cBot - cTop) - 2 * pad);
                    const int barH = std::max(3, std::min(10, availH / std::max(4, span + 1)));
                    HBRUSH nBr = CreateSolidBrush(RGB(56, 66, 86));
                    HPEN nPen = CreatePen(PS_SOLID, 1, RGB(78, 92, 118));
                    HGDIOBJ onBr = SelectObject(mem, nBr);
                    HGDIOBJ onPen = SelectObject(mem, nPen);
                    for (const mc::Note& n : *notes) {
                        int x1 = TickToX(n.start);
                        int x2 = TickToX(n.end);
                        if (x2 < lpw) continue;
                        if (x1 > W) break;
                        if (x2 <= x1 + 2) x2 = x1 + 2;
                        double fk = (maxK > minK) ? (double)(n.key - minK) / (double)span : 0.5;
                        int yMid = cBot - pad - (int)std::llround(fk * (double)availH);
                        Rectangle(mem, x1, yMid - barH / 2, x2, yMid + (barH + 1) / 2);
                    }
                    SelectObject(mem, onPen);
                    SelectObject(mem, onBr);
                    DeleteObject(nPen);
                    DeleteObject(nBr);
                }
            }

            const COLORREF lc = LaneCol(st.lane);
            if (st.lane <= mc::OVL_VEL) {
                const CurvePts* cur = st.host.curCurve ? st.host.curCurve(track, st.lane) : nullptr;
                const CurvePts* gh  = st.host.ghostCurve ? st.host.ghostCurve(track, st.lane) : nullptr;

                // Diff shading (direct pre-blended FillR between Before and After — reliable on all GPUs)
                // If original track had no events on this lane, treat Before as flat neutral (8192 for PB, 0 for CC).
                if (st.showDiff && cur && !cur->empty()) {
                    const COLORREF diffCol = BlendColor(canvasBg, lc, 0.36);
                    HBRUSH dBr = CreateSolidBrush(diffCol);
                    const int stepPx = 2;
                    for (int x = lpw; x < W; x += stepPx) {
                        uint32_t tk = XToTick(x);
                        int defRaw = (st.lane == mc::OVL_BEND) ? 8192 : 0;
                        int gVal = (gh && !gh->empty()) ? SamplePtsAt(gh, tk, defRaw) : defRaw;
                        int cVal = SamplePtsAt(cur, tk, defRaw);
                        if (gVal == cVal) continue;
                        int y1 = DispToY(RawToDisp(st.lane, gVal), lo, hi, cTop, cBot);
                        int y2 = DispToY(RawToDisp(st.lane, cVal), lo, hi, cTop, cBot);
                        int top = std::min(y1, y2), bot = std::max(y1, y2);
                        if (bot > top) {
                            RECT dr2 = { x, top, x + stepPx, bot };
                            FillRect(mem, &dr2, dBr);
                        }
                    }
                    DeleteObject(dBr);
                    // Original (Before) dotted grey curve (or flat neutral baseline when raw track had no events)
                    if (gh && !gh->empty()) {
                        DrawCurvePolyline(mem, gh, st.lane, lo, hi, lpw, W, cTop, cBot, RGB(195, 200, 215), 1, PS_DOT);
                    } else {
                        const double defDisp = (st.lane == mc::OVL_BEND) ? 0.0 : 0.0;
                        const int yDef = DispToY(defDisp, lo, hi, cTop, cBot);
                        HPEN dPen = CreatePen(PS_DOT, 1, RGB(195, 200, 215));
                        HGDIOBJ odPen = SelectObject(mem, dPen);
                        MoveToEx(mem, lpw, yDef, NULL);
                        LineTo(mem, W, yDef);
                        SelectObject(mem, odPen);
                        DeleteObject(dPen);
                    }
                }

                // Processed (After) solid lane-color curve (exact LM[] color)
                DrawCurvePolyline(mem, cur, st.lane, lo, hi, lpw, W, cTop, cBot, lc, 2, PS_SOLID);
            } else {
                // OVL_INT: draw horizontal baseline for flat track intensity %
                double baseInt = st.host.trackIntensity ? st.host.trackIntensity(track) : 100.0;
                int yBase = DispToY(baseInt, lo, hi, cTop, cBot);
                HPEN bp = CreatePen(PS_DASH, 1, RGB(145, 150, 168));
                HGDIOBJ obp = SelectObject(mem, bp);
                MoveToEx(mem, lpw, yBase, NULL);
                LineTo(mem, W, yBase);
                SelectObject(mem, obp);
                DeleteObject(bp);
            }

            // User-editable control points & override polyline (hidden when track FX is bypassed via A/B = A)
            if (!bypassed && ov && ov->HasLane(st.lane)) {
                const auto& pts = ov->lane[st.lane];
                HPEN op = CreatePen(PS_SOLID, 2, RGB(240, 244, 255));
                HGDIOBJ oop = SelectObject(mem, op);
                for (size_t i = 0; i + 1 < pts.size(); ++i) {
                    if (pts[i].mode == 2 || pts[i + 1].seg != pts[i].seg) continue; // disconnected segment break
                    int x1 = TickToX(pts[i].tick);
                    int y1 = DispToY(RawToDisp(st.lane, pts[i].value), lo, hi, cTop, cBot);
                    int x2 = TickToX(pts[i + 1].tick);
                    int y2 = DispToY(RawToDisp(st.lane, pts[i + 1].value), lo, hi, cTop, cBot);
                    MoveToEx(mem, x1, y1, NULL);
                    if (pts[i].mode == 1) { LineTo(mem, x2, y1); LineTo(mem, x2, y2); }
                    else LineTo(mem, x2, y2);
                }
                SelectObject(mem, oop);
                DeleteObject(op);

                for (int i = 0; i < (int)pts.size(); ++i) {
                    const auto& pt = pts[(size_t)i];
                    int px = TickToX(pt.tick);
                    int py = DispToY(RawToDisp(st.lane, pt.value), lo, hi, cTop, cBot);
                    const bool inMarq = (std::find(st.selSet.begin(), st.selSet.end(), i) != st.selSet.end());
                    const bool isSel = (i == st.selPt) || inMarq;
                    const bool isHover = (i == st.hoverPt);
                    const int r = isSel ? 6 : (isHover ? 6 : 5);
                    HBRUSH br = CreateSolidBrush(isSel ? (inMarq ? RGB(100, 190, 255) : lc) : (isHover ? BlendColor(RGB(255, 255, 255), lc, 0.5) : RGB(255, 255, 255)));
                    HPEN hp = CreatePen(PS_SOLID, 2, isSel ? RGB(255, 255, 255) : lc);
                    HGDIOBJ obr = SelectObject(mem, br);
                    HGDIOBJ ohp = SelectObject(mem, hp);
                    // Only draw a square end-cap when the segment is explicitly ended (mode==2) or inactive
                    const bool activeOpen = (!st.pendingNewSeg && pt.seg == st.activeSeg);
                    const bool isSegLast = (i + 1 == (int)pts.size()) || (pts[(size_t)(i + 1)].seg != pt.seg);
                    const bool isEndCap = (pt.mode == 2) || (isSegLast && !activeOpen && pts.size() > 1);
                    if (isEndCap) Rectangle(mem, px - r, py - r, px + r, py + r);
                    else Ellipse(mem, px - r, py - r, px + r, py + r);
                    SelectObject(mem, ohp);
                    SelectObject(mem, obr);
                    DeleteObject(hp);
                    DeleteObject(br);
                }
            }

            // Rectangular marquee selection box (transparent fill, outline only; persists using tick/value coords)
            if (st.dragMarquee || st.hasMarqRect) {
                int ml = 0, mr = 0, mt = 0, mb = 0;
                if (st.dragMarquee) {
                    ml = std::min(st.marqStart.x, st.marqEnd.x);
                    mr = std::max(st.marqStart.x, st.marqEnd.x);
                    mt = std::min(st.marqStart.y, st.marqEnd.y);
                    mb = std::max(st.marqStart.y, st.marqEnd.y);
                } else {
                    ml = TickToX(st.marqT0);
                    mr = TickToX(st.marqT1);
                    int yA = DispToY(st.marqV0, lo, hi, cTop, cBot);
                    int yB = DispToY(st.marqV1, lo, hi, cTop, cBot);
                    mt = std::min(yA, yB);
                    mb = std::max(yA, yB);
                }
                if (mr > ml && mb > mt) {
                    const int oldBk = SetBkMode(mem, TRANSPARENT);
                    HPEN mPen = CreatePen(PS_DASH, 1, RGB(110, 200, 255));
                    HGDIOBJ omPen = SelectObject(mem, mPen);
                    HGDIOBJ omBr = SelectObject(mem, GetStockObject(NULL_BRUSH));
                    Rectangle(mem, ml, mt, mr, mb);
                    SelectObject(mem, omBr);
                    SelectObject(mem, omPen);
                    DeleteObject(mPen);
                    SetBkMode(mem, oldBk);
                }
            }

            // Live Freehand Pencil preview line (Alt + drag)
            if (st.drawingPencil && st.pencilPts.size() >= 2) {
                HPEN pPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
                HGDIOBJ opPen = SelectObject(mem, pPen);
                for (size_t i = 0; i < st.pencilPts.size(); ++i) {
                    int px = TickToX(st.pencilPts[i].tick);
                    int py = DispToY(RawToDisp(st.lane, st.pencilPts[i].value), lo, hi, cTop, cBot);
                    if (i == 0) MoveToEx(mem, px, py, NULL);
                    else LineTo(mem, px, py);
                }
                SelectObject(mem, opPen);
                DeleteObject(pPen);
            }

            // Synced start marker (blue) and live playhead (bright green) vertical line
            if (st.host.startTick) {
                const int sx = TickToX(st.host.startTick());
                if (sx >= lpw && sx <= W) {
                    HPEN sp = CreatePen(PS_SOLID, 1, RGB(105, 160, 255));
                    HGDIOBJ osp = SelectObject(mem, sp);
                    MoveToEx(mem, sx, cTop, NULL);
                    LineTo(mem, sx, cBot);
                    SelectObject(mem, osp);
                    DeleteObject(sp);
                }
            }
            if (st.host.isPlaying && st.host.isPlaying() && st.host.playTick) {
                const int px = TickToX(st.host.playTick());
                if (px >= lpw && px <= W) {
                    HPEN pp = CreatePen(PS_SOLID, 2, RGB(80, 235, 125));
                    HGDIOBJ opp = SelectObject(mem, pp);
                    MoveToEx(mem, px, cTop, NULL);
                    LineTo(mem, px, cBot);
                    SelectObject(mem, opp);
                    DeleteObject(pp);
                }
            }

            SelectClipRgn(mem, NULL);
            DeleteObject(rgn);
        } else {
            RECT er = { lpw + 12, cTop + 12, W - 12, cBot - 12 };
            SetTextColor(mem, RGB(120, 124, 138));
            DrawTextW(mem, L"Select a track above to inspect and graphically edit its expression curves.", -1, &er, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldFont);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

inline void NotifyEdit(int track) {
    State& st = S();
    if (st.host.onPointsChanged) st.host.onPointsChanged(track);
    if (st.hwnd) InvalidateRect(st.hwnd, NULL, FALSE);
}

inline int NextSegId(const std::vector<mc::CurvePoint>& pts) {
    int maxSeg = -1;
    for (const auto& q : pts) if (q.seg > maxSeg) maxSeg = q.seg;
    return maxSeg + 1;
}

inline void SimplifyRdp(const std::vector<mc::CurvePoint>& in, size_t a, size_t b, double epsNorm,
                        double valSpan, std::vector<uint8_t>& keep);

inline void CopySelection(int track) {
    State& st = S();
    if (track < 0) return;
    mc::TrackOverrides* ov = st.host.overrides ? st.host.overrides(track) : nullptr;
    std::vector<mc::CurvePoint> chosen;
    if (ov && ov->HasLane(st.lane)) {
        const auto& pts = ov->lane[st.lane];
        if (!st.selSet.empty()) {
            for (int idx : st.selSet)
                if (idx >= 0 && idx < (int)pts.size()) chosen.push_back(pts[(size_t)idx]);
        } else if (st.selPt >= 0 && st.selPt < (int)pts.size()) {
            const int segId = pts[(size_t)st.selPt].seg;
            for (const auto& q : pts) if (q.seg == segId) chosen.push_back(q);
        }
    }
    if (chosen.empty() && st.hasMarqRect && st.marqT1 > st.marqT0 && st.lane <= mc::OVL_VEL && st.host.curCurve) {
        // No manual handles inside the box -> sample underlying FX curve slice inside [marqT0, marqT1]
        const CurvePts* cur = st.host.curCurve(track, st.lane);
        if (cur && !cur->empty()) {
            const int defRaw = (st.lane == mc::OVL_BEND) ? 8192 : 0;
            std::vector<mc::CurvePoint> raw;
            raw.push_back({ st.marqT0, SamplePtsAt(cur, st.marqT0, defRaw), 0, 0 });
            for (const auto& p : *cur) {
                if (p.first > st.marqT0 && p.first < st.marqT1) {
                    raw.push_back({ p.first, p.second, 0, 0 });
                }
            }
            raw.push_back({ st.marqT1, SamplePtsAt(cur, st.marqT1, defRaw), 0, 0 });
            if (raw.size() >= 2) {
                std::vector<uint8_t> keep(raw.size(), 0);
                keep.front() = 1; keep.back() = 1;
                int lo = 0, hi = 127, defV = 0;
                mc::OverrideLaneBounds(st.lane, lo, hi, defV);
                SimplifyRdp(raw, 0, raw.size() - 1, 0.02, (double)(hi - lo), keep);
                for (size_t i = 0; i < raw.size(); ++i) if (keep[i]) chosen.push_back(raw[i]);
            } else if (raw.size() == 1) {
                chosen.push_back(raw[0]);
            }
        }
    }
    if (chosen.empty()) {
        if (st.host.onStatus) st.host.onStatus(L"Nothing selected to copy. Drag a selection box over points or a curve.");
        return;
    }
    uint32_t t0 = 0xFFFFFFFFu;
    for (const auto& q : chosen) t0 = std::min(t0, q.tick);
    st.clipSeg.clear();
    for (auto q : chosen) {
        q.tick -= t0;
        if (q.mode == 2) q.mode = 0;
        st.clipSeg.push_back(q);
    }
    st.clipLane = st.lane;
    if (st.host.onStatus) {
        wchar_t msg[160];
        swprintf(msg, 160, L"Copied %u point(s). Click a bar in the Inspector or timeline, then press Ctrl+V to paste.", (unsigned)st.clipSeg.size());
        st.host.onStatus(msg);
    }
}

inline void PasteAtTick(int track, uint32_t baseTk) {
    State& st = S();
    if (track < 0 || st.clipSeg.empty() || st.clipLane != st.lane || !st.host.overrides) return;
    mc::TrackOverrides* ov = st.host.overrides(track);
    if (!ov) return;
    if (st.host.onPushUndo) st.host.onPushUndo();
    auto& pts = ov->lane[st.lane];
    int nextSeg = NextSegId(pts);
    // Remap each copied segment ID to a brand-new unique seg ID so nothing merges into neighbors
    std::vector<std::pair<int, int> > segMap;
    auto mapSeg = [&](int oldS) {
        for (const auto& p : segMap) if (p.first == oldS) return p.second;
        int ns = nextSeg++;
        segMap.push_back({ oldS, ns });
        return ns;
    };
    for (mc::CurvePoint cp : st.clipSeg) {
        cp.tick = baseTk + cp.tick;
        cp.seg = mapSeg(cp.seg);
        pts.push_back(cp);
    }
    ov->ClampAndSort(st.lane);
    st.selPt = -1;
    st.selSet.clear();
    st.hasMarqRect = false;
    st.activeSeg = -1;
    st.pendingNewSeg = true;
    NotifyEdit(track);
    if (st.host.onStatus) {
        wchar_t msg[128];
        swprintf(msg, 128, L"Pasted %u point(s) at tick %u.", (unsigned)st.clipSeg.size(), (unsigned)baseTk);
        st.host.onStatus(msg);
    }
}

inline void DeleteSelectedPoints(int track) {
    State& st = S();
    if (track < 0 || !st.host.overrides) return;
    mc::TrackOverrides* ov = st.host.overrides(track);
    if (!ov || !ov->HasLane(st.lane)) return;
    auto& pts = ov->lane[st.lane];
    if (!st.selSet.empty()) {
        if (st.host.onPushUndo) st.host.onPushUndo();
        std::sort(st.selSet.begin(), st.selSet.end(), std::greater<int>());
        st.selSet.erase(std::unique(st.selSet.begin(), st.selSet.end()), st.selSet.end());
        for (int idx : st.selSet)
            if (idx >= 0 && idx < (int)pts.size()) pts.erase(pts.begin() + (ptrdiff_t)idx);
        st.selSet.clear();
        st.hasMarqRect = false;
        st.selPt = -1;
        st.activeSeg = -1;
        st.pendingNewSeg = true;
        NotifyEdit(track);
        if (st.host.onStatus) st.host.onStatus(L"Deleted selected points.");
    } else if (st.selPt >= 0 && st.selPt < (int)pts.size()) {
        if (st.host.onPushUndo) st.host.onPushUndo();
        pts.erase(pts.begin() + (ptrdiff_t)st.selPt);
        st.selPt = -1;
        NotifyEdit(track);
    }
}

// Fast RDP-style simplification for Alt+drag freehand pencil strokes.
inline void SimplifyRdp(const std::vector<mc::CurvePoint>& in, size_t a, size_t b, double epsNorm,
                        double valSpan, std::vector<uint8_t>& keep) {
    if (b <= a + 1) return;
    const double t0 = (double)in[a].tick, t1 = (double)in[b].tick;
    const double v0 = (double)in[a].value, v1 = (double)in[b].value;
    const double dt = std::max(1.0, t1 - t0);
    double maxErr = -1.0;
    size_t best = a;
    for (size_t i = a + 1; i < b; ++i) {
        double u = ((double)in[i].tick - t0) / dt;
        double pred = v0 + (v1 - v0) * u;
        double err = std::fabs((double)in[i].value - pred) / std::max(1.0, valSpan);
        if (err > maxErr) { maxErr = err; best = i; }
    }
    if (maxErr > epsNorm) {
        keep[best] = 1;
        SimplifyRdp(in, a, best, epsNorm, valSpan, keep);
        SimplifyRdp(in, best, b, epsNorm, valSpan, keep);
    }
}

inline std::wstring TipTextAt(int x, int y) {
    State& st = S();
    if (y < INSPECTOR_BAR_H) {
        if (PtInR(HeaderToggleRect(), x, y))
            return st.open ? L"Collapse the Inspector pane to a thin bar."
                           : L"Expand the Inspector pane to your last resized height.";
        static const wchar_t* const laneTips[mc::OVL_COUNT] = {
            L"Pitch Bend lane: inspect and draw pitch scoops, meends, and glides.",
            L"Expression (CC11) lane: inspect and draw smooth phrase volume contours.",
            L"Modulation (CC1) lane: inspect and draw vibrato/modulation depth.",
            L"Breath (CC2) lane: inspect and draw breath pressure and attack chiff.",
            L"Volume (CC7) lane: inspect and draw channel volume automation.",
            L"Velocity lane: inspect and draw Note-On velocity overrides.",
            L"Intensity % lane: draw per-bar FX intensity (0-200%) scaling across the track."
        };
        for (int l = 0; l < mc::OVL_COUNT; ++l)
            if (PtInR(LaneBtnRect(l), x, y)) return laneTips[l];
        if (PtInR(DiffBtnRect(), x, y))
            return L"Toggle Before/After diff overlay (shaded delta + dashed original curve).";
        if (PtInR(ClearBtnRect(), x, y))
            return L"Remove all edited curve points on the active lane (Undo available).";
        return L"Inspector header bar: choose a lane or toggle expand/collapse.";
    }
    if (!st.open) return L"";
    if (y <= INSPECTOR_BAR_H + INSPECTOR_SPLITTER_H + 2)
        return L"Drag up or down to resize the Inspector pane (height is remembered).";
    const int lpw = st.host.lpw ? st.host.lpw() : 0;
    if (x < lpw)
        return L"Value axis scale synced to the active lane.";
    return L"Ctrl+click=start new curve, click=continue, drag empty=select box, Alt+drag=freehand draw, Shift+drag=grid snap, Ctrl+C/V=copy/paste, Esc=end, Delete=remove.";
}

inline void UpdateTip(HWND hwnd, int x, int y) {
    State& st = S();
    if (!st.tip) return;
    std::wstring txt = TipTextAt(x, y);
    if (txt == st.lastTip) return;
    st.lastTip = txt;
    TOOLINFOW ti = {};
    ti.cbSize = sizeof(ti);
    ti.hwnd = hwnd;
    ti.uId = (UINT_PTR)hwnd;
    ti.lpszText = const_cast<LPWSTR>(st.lastTip.c_str());
    SendMessageW(st.tip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
}

inline LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    State& st = S();
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        Paint(hwnd, dc, rc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_SETCURSOR: {
        if (LOWORD(lp) == HTCLIENT && st.open) {
            POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
            if (pt.y >= INSPECTOR_BAR_H && pt.y <= INSPECTOR_BAR_H + INSPECTOR_SPLITTER_H + 2) {
                SetCursor(LoadCursorW(NULL, IDC_SIZENS));
                return TRUE;
            }
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    case WM_LBUTTONDOWN: {
        SetFocus(hwnd);
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        // Header controls
        if (y < INSPECTOR_BAR_H) {
            if (PtInR(HeaderToggleRect(), x, y)) { ToggleOpen(); return 0; }
            for (int l = 0; l < mc::OVL_COUNT; ++l) {
                if (PtInR(LaneBtnRect(l), x, y)) {
                    st.lane = l; st.selPt = -1; st.selSet.clear(); st.hasMarqRect = false; st.hoverPt = -1; st.activeSeg = -1; st.pendingNewSeg = true;
                    if (!st.open) SetOpen(true, true);
                    else {
                        InvalidateRect(hwnd, NULL, FALSE);
                        if (st.host.onPrefsChanged) st.host.onPrefsChanged();
                    }
                    return 0;
                }
            }
            if (PtInR(DiffBtnRect(), x, y)) {
                st.showDiff = !st.showDiff;
                InvalidateRect(hwnd, NULL, FALSE);
                if (st.host.onPrefsChanged) st.host.onPrefsChanged();
                return 0;
            }
            if (PtInR(ClearBtnRect(), x, y)) {
                const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
                if (trk >= 0 && st.host.overrides) {
                    mc::TrackOverrides* ov = st.host.overrides(trk);
                    if (ov && ov->HasLane(st.lane)) {
                        if (st.host.onPushUndo) st.host.onPushUndo();
                        ov->ClearLane(st.lane);
                        st.selPt = -1; st.selSet.clear(); st.hasMarqRect = false; st.hoverPt = -1; st.activeSeg = -1; st.pendingNewSeg = true;
                        NotifyEdit(trk);
                        if (st.host.onStatus) st.host.onStatus(L"Cleared edited points on the active Inspector lane.");
                    }
                }
                return 0;
            }
            return 0;
        }
        if (!st.open) return 0;
        // Top splitter drag
        if (y <= INSPECTOR_BAR_H + INSPECTOR_SPLITTER_H + 2) {
            st.dragSplit = true;
            POINT sp = { x, y }; ClientToScreen(hwnd, &sp);
            st.dragStartY = sp.y;
            st.dragStartH = st.savedH;
            SetCapture(hwnd);
            return 0;
        }
        // Canvas point hit / add
        const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
        const int lpw = st.host.lpw ? st.host.lpw() : 0;
        if (trk < 0 || x < lpw || !st.host.overrides) return 0;
        if (st.host.isBypassed && st.host.isBypassed(trk)) {
            if (st.host.onStatus) st.host.onStatus(L"Track FX is bypassed (A). Switch A/B to B to edit curve points.");
            return 0;
        }
        RECT rc; GetClientRect(hwnd, &rc);
        const int cTop = CanvasTop(), cBot = rc.bottom;
        mc::TrackOverrides* ov = st.host.overrides(trk);
        if (!ov) return 0;

        // Alt + left-drag: Freehand Pencil Draw
        if (GetKeyState(VK_MENU) < 0) {
            double lo = 0, hi = 127;
            ValueRange(st.lane, trk, lo, hi);
            st.drawingPencil = true;
            st.pencilPts.clear();
            mc::CurvePoint pt;
            pt.tick = XToTick(x);
            pt.value = DispToRaw(st.lane, YToDisp(y, lo, hi, cTop, cBot));
            pt.mode = 0;
            st.pencilPts.push_back(pt);
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        int hit = HitTestPoint(x, y, trk, st.lane, cTop, cBot);
        if (hit >= 0) {
            st.selPt = hit;
            st.selSet.clear();
            st.activeSeg = ov->lane[st.lane][(size_t)hit].seg;
            st.pendingNewSeg = false;
            st.dragPt = true;
            st.undoPushedForDrag = false;
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (st.pendingNewSeg && (GetKeyState(VK_CONTROL) >= 0)) {
            // No active editing session + plain drag on empty canvas -> rectangular marquee selection
            st.selPt = -1;
            st.selSet.clear();
            st.hasMarqRect = false;
            st.dragMarquee = true;
            st.marqStart = { x, y };
            st.marqEnd = { x, y };
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
        } else {
            // Either Ctrl+Click (starts new segment) OR continuing active segment
            if (st.host.onPushUndo) st.host.onPushUndo();
            double lo = 0, hi = 127;
            ValueRange(st.lane, trk, lo, hi);
            auto& pts = ov->lane[st.lane];
            const uint32_t newTick = XToTick(x);
            const int newVal = DispToRaw(st.lane, YToDisp(y, lo, hi, cTop, cBot));

            int useSeg = st.activeSeg;
            if (st.pendingNewSeg || useSeg < 0 || (GetKeyState(VK_CONTROL) < 0)) {
                useSeg = NextSegId(pts);
            }

            mc::CurvePoint pt;
            pt.tick = newTick;
            pt.value = newVal;
            pt.mode = st.defaultMode;
            pt.seg = useSeg;

            pts.push_back(pt);
            ov->ClampAndSort(st.lane);

            int newIdx = 0;
            for (int i = 0; i < (int)pts.size(); ++i) {
                if (pts[(size_t)i].tick == newTick && pts[(size_t)i].value == newVal && pts[(size_t)i].seg == useSeg) {
                    newIdx = i;
                    break;
                }
            }

            st.selSet.clear();
            st.selPt = newIdx;
            st.activeSeg = useSeg;
            st.pendingNewSeg = false;
            st.dragPt = true;
            st.undoPushedForDrag = true;
            SetCapture(hwnd);
            NotifyEdit(trk);
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (!st.dragPt && !st.dragSplit) UpdateTip(hwnd, x, y);
        if (st.dragSplit) {
            POINT sp = { x, y }; ClientToScreen(hwnd, &sp);
            int dy = st.dragStartY - sp.y; // dragging up grows the inspector
            st.savedH = std::max(INSPECTOR_MIN_H, std::min(INSPECTOR_MAX_H, st.dragStartH + dy));
            if (st.host.onLayoutChanged) st.host.onLayoutChanged();
            return 0;
        }
        const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
        const int lpw = st.host.lpw ? st.host.lpw() : 0;
        RECT rc; GetClientRect(hwnd, &rc);
        const int cTop = CanvasTop(), cBot = rc.bottom;
        if (st.dragMarquee && trk >= 0) {
            st.marqEnd = { std::max(lpw, x), std::max(cTop, std::min(cBot, y)) };
            st.selSet.clear();
            if (st.host.overrides) {
                mc::TrackOverrides* ov = st.host.overrides(trk);
                if (ov && ov->HasLane(st.lane)) {
                    double lo = 0, hi = 127;
                    ValueRange(st.lane, trk, lo, hi);
                    int ml = std::min(st.marqStart.x, st.marqEnd.x);
                    int mr = std::max(st.marqStart.x, st.marqEnd.x);
                    int mt = std::min(st.marqStart.y, st.marqEnd.y);
                    int mb = std::max(st.marqStart.y, st.marqEnd.y);
                    const auto& pts = ov->lane[st.lane];
                    for (int i = 0; i < (int)pts.size(); ++i) {
                        int px = TickToX(pts[(size_t)i].tick);
                        int py = DispToY(RawToDisp(st.lane, pts[(size_t)i].value), lo, hi, cTop, cBot);
                        if (px >= ml && px <= mr && py >= mt && py <= mb)
                            st.selSet.push_back(i);
                    }
                }
            }
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (st.drawingPencil && trk >= 0) {
            double lo = 0, hi = 127;
            ValueRange(st.lane, trk, lo, hi);
            mc::CurvePoint pt;
            pt.tick = XToTick(std::max(lpw, x));
            pt.value = DispToRaw(st.lane, YToDisp(y, lo, hi, cTop, cBot));
            pt.mode = 0;
            if (st.pencilPts.empty() || pt.tick > st.pencilPts.back().tick)
                st.pencilPts.push_back(pt);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (st.dragPt && trk >= 0 && st.selPt >= 0 && st.host.overrides) {
            mc::TrackOverrides* ov = st.host.overrides(trk);
            if (ov && st.selPt < (int)ov->lane[st.lane].size()) {
                if (!st.undoPushedForDrag) {
                    if (st.host.onPushUndo) st.host.onPushUndo();
                    st.undoPushedForDrag = true;
                }
                double lo = 0, hi = 127;
                ValueRange(st.lane, trk, lo, hi);
                uint32_t tk = XToTick(std::max(lpw, x));
                double disp = YToDisp(y, lo, hi, cTop, cBot);
                if (GetKeyState(VK_SHIFT) < 0) {
                    // Snap smoothly to nearest half-grid value line (e.g. -200, -150, -100, -50, 0, +50, +100, +150, +200c)
                    const double step = (hi - lo) / 8.0;
                    if (step > 0.0) {
                        disp = lo + std::llround((disp - lo) / step) * step;
                        disp = std::max(lo, std::min(hi, disp));
                    }
                }
                int val = DispToRaw(st.lane, disp);
                mc::CurvePoint moved = ov->lane[st.lane][(size_t)st.selPt];
                moved.tick = tk;
                moved.value = val;
                ov->lane[st.lane][(size_t)st.selPt] = moved;
                ov->ClampAndSort(st.lane);
                for (int i = 0; i < (int)ov->lane[st.lane].size(); ++i)
                    if (ov->lane[st.lane][(size_t)i].tick == moved.tick && ov->lane[st.lane][(size_t)i].value == moved.value && ov->lane[st.lane][(size_t)i].seg == moved.seg) { st.selPt = i; break; }
                st.hoverTick = (long)tk;
                st.hoverVal = val;
                const ULONGLONG now = GetTickCount64();
                if (st.host.onPointsChanged && now - st.lastDragRefresh >= 30) {
                    st.lastDragRefresh = now;
                    st.host.onPointsChanged(trk);
                }
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        if (st.open && trk >= 0 && x >= lpw && y >= cTop) {
            double lo = 0, hi = 127;
            ValueRange(st.lane, trk, lo, hi);
            st.hoverTick = (long)XToTick(x);
            st.hoverVal = DispToRaw(st.lane, YToDisp(y, lo, hi, cTop, cBot));
            st.hoverPt = HitTestPoint(x, y, trk, st.lane, cTop, cBot);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (st.hoverTick >= 0 || st.hoverPt >= 0) {
            st.hoverTick = -1; st.hoverPt = -1;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (st.dragSplit) {
            st.dragSplit = false;
            ReleaseCapture();
            if (st.host.onPrefsChanged) st.host.onPrefsChanged();
            return 0;
        }
        if (st.dragMarquee) {
            st.dragMarquee = false;
            ReleaseCapture();
            const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
            const int lpw = st.host.lpw ? st.host.lpw() : 0;
            RECT rc; GetClientRect(hwnd, &rc);
            const int cTop = CanvasTop(), cBot = rc.bottom;
            const int ml = std::min(st.marqStart.x, st.marqEnd.x);
            const int mr = std::max(st.marqStart.x, st.marqEnd.x);
            const int mt = std::min(st.marqStart.y, st.marqEnd.y);
            const int mb = std::max(st.marqStart.y, st.marqEnd.y);
            if (trk >= 0 && (mr - ml) >= 4 && (mb - mt) >= 4) {
                double lo = 0, hi = 127;
                ValueRange(st.lane, trk, lo, hi);
                st.hasMarqRect = true;
                st.marqT0 = XToTick(std::max(lpw, ml));
                st.marqT1 = XToTick(std::max(lpw, mr));
                st.marqV0 = YToDisp(mt, lo, hi, cTop, cBot);
                st.marqV1 = YToDisp(mb, lo, hi, cTop, cBot);
                if (st.host.onStatus) {
                    wchar_t msg[160];
                    if (!st.selSet.empty())
                        swprintf(msg, 160, L"Selected %u point(s). Ctrl+C to copy, click a bar & Ctrl+V to paste, Del to remove, Esc to clear.", (unsigned)st.selSet.size());
                    else
                        swprintf(msg, 160, L"Region selected. Press Ctrl+C to copy the underlying curve slice, or Esc to clear box.");
                    st.host.onStatus(msg);
                }
            } else if (trk >= 0) {
                // Plain click on empty canvas (no drag): select the clicked bar as the paste / start marker
                const uint32_t clickTk = XToTick(std::max(lpw, (int)st.marqStart.x));
                const int ppq = std::max(1, st.host.ppq ? st.host.ppq() : 480);
                const int num = std::max(1, st.host.tsNum ? st.host.tsNum() : 4);
                const int den = std::max(1, st.host.tsDen ? st.host.tsDen() : 4);
                const uint32_t barTicks = (uint32_t)std::max(1, ppq * 4 / den * num);
                const uint32_t barStart = (clickTk / barTicks) * barTicks;
                if (st.host.onSelectTick) st.host.onSelectTick(barStart);
                if (st.host.onStatus) {
                    wchar_t msg[160];
                    const unsigned barNum = (unsigned)(barStart / barTicks + 1);
                    if (!st.clipSeg.empty() && st.clipLane == st.lane)
                        swprintf(msg, 160, L"Selected Bar %u (tk %u). Press Ctrl+V to paste %u copied point(s) here.", barNum, (unsigned)barStart, (unsigned)st.clipSeg.size());
                    else
                        swprintf(msg, 160, L"Selected Bar %u (tk %u).", barNum, (unsigned)barStart);
                    st.host.onStatus(msg);
                }
            } else {
                st.hasMarqRect = false;
                st.selSet.clear();
            }
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (st.drawingPencil) {
            st.drawingPencil = false;
            ReleaseCapture();
            const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
            if (trk >= 0 && st.host.overrides && !st.pencilPts.empty()) {
                mc::TrackOverrides* ov = st.host.overrides(trk);
                if (ov) {
                    if (st.host.onPushUndo) st.host.onPushUndo();
                    std::vector<uint8_t> keep(st.pencilPts.size(), 0);
                    keep.front() = 1;
                    keep.back() = 1;
                    int lo = 0, hi = 127, defV = 0;
                    mc::OverrideLaneBounds(st.lane, lo, hi, defV);
                    SimplifyRdp(st.pencilPts, 0, st.pencilPts.size() - 1, 0.025, (double)(hi - lo), keep);
                    auto& pts = ov->lane[st.lane];
                    const int segId = NextSegId(pts);
                    for (size_t i = 0; i < st.pencilPts.size(); ++i) {
                        if (!keep[i]) continue;
                        mc::CurvePoint p = st.pencilPts[i];
                        p.seg = segId;
                        p.mode = 0;
                        pts.push_back(p);
                    }
                    ov->ClampAndSort(st.lane);
                    st.selPt = -1;
                    st.activeSeg = segId;
                    st.pendingNewSeg = true;
                    NotifyEdit(trk);
                    if (st.host.onStatus) st.host.onStatus(L"Freehand stroke simplified into editable curve points.");
                }
            }
            st.pencilPts.clear();
            return 0;
        }
        if (st.dragPt) {
            st.dragPt = false;
            ReleaseCapture();
            const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
            if (trk >= 0) NotifyEdit(trk);
            return 0;
        }
        return 0;
    }
    case WM_RBUTTONUP: {
        if (!st.open) return 0;
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
        if (trk < 0 || !st.host.overrides) return 0;
        mc::TrackOverrides* ov = st.host.overrides(trk);
        if (!ov) return 0;
        if (st.host.isBypassed && st.host.isBypassed(trk)) return 0;
        RECT rc; GetClientRect(hwnd, &rc);
        int hit = HitTestPoint(x, y, trk, st.lane, CanvasTop(), rc.bottom);
        if (hit < 0) {
            HMENU em = CreatePopupMenu();
            if (!st.pendingNewSeg)
                AppendMenuW(em, MF_STRING, IDM_INS_BREAK, L"End current segment (Esc)");
            if (!st.selSet.empty() || st.hasMarqRect) {
                AppendMenuW(em, MF_STRING, IDM_INS_COPYSEG, st.selSet.empty() ? L"Copy curve in box (Ctrl+C)" : L"Copy selected points (Ctrl+C)");
                if (!st.selSet.empty())
                    AppendMenuW(em, MF_STRING, IDM_INS_DELSEL, L"Delete selected points (Del)");
            }
            if (!st.clipSeg.empty() && st.clipLane == st.lane)
                AppendMenuW(em, MF_STRING, IDM_INS_PASTESEG, L"Paste copied points here (Ctrl+V)");
            if (GetMenuItemCount(em) == 0)
                AppendMenuW(em, MF_STRING | MF_GRAYED, 0, L"Ctrl+Click to start a new curve, or drag to select");
            POINT sp = { x, y }; ClientToScreen(hwnd, &sp);
            int cmd = TrackPopupMenu(em, TPM_RETURNCMD | TPM_RIGHTBUTTON, sp.x, sp.y, 0, hwnd, NULL);
            DestroyMenu(em);
            if (cmd == IDM_INS_BREAK) {
                st.selPt = -1;
                st.activeSeg = -1;
                st.pendingNewSeg = true;
                InvalidateRect(hwnd, NULL, FALSE);
                if (st.host.onStatus) st.host.onStatus(L"Segment ended. Ctrl+Click starts a new curve.");
            } else if (cmd == IDM_INS_COPYSEG) {
                CopySelection(trk);
            } else if (cmd == IDM_INS_DELSEL) {
                DeleteSelectedPoints(trk);
            } else if (cmd == IDM_INS_PASTESEG) {
                PasteAtTick(trk, XToTick(x));
            }
            return 0;
        }

        HMENU m = CreatePopupMenu();
        st.selPt = hit;
        st.activeSeg = ov->lane[st.lane][(size_t)hit].seg;
        st.pendingNewSeg = false;
        const uint8_t curMode = ov->lane[st.lane][(size_t)hit].mode;
        const uint8_t dispMode = (curMode == 2) ? st.defaultMode : curMode;
        AppendMenuW(m, MF_STRING, IDM_INS_DEL, L"Delete point");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING | (dispMode == 0 ? MF_CHECKED : 0), IDM_INS_LINEAR, L"Linear ramp");
        AppendMenuW(m, MF_STRING | (dispMode == 1 ? MF_CHECKED : 0), IDM_INS_STEP, L"Step / hold");
        AppendMenuW(m, MF_STRING | (curMode == 2 ? MF_CHECKED : 0), IDM_INS_BREAK, L"End segment here (new piece)");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_INS_COPYSEG, L"Copy segment");
        if (!st.clipSeg.empty() && st.clipLane == st.lane)
            AppendMenuW(m, MF_STRING, IDM_INS_PASTESEG, L"Paste segment here");
        AppendMenuW(m, MF_STRING, IDM_INS_SMOOTH, L"Smooth segment (cosine ease)");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING | (ov->HasLane(st.lane) ? 0 : MF_GRAYED), IDM_INS_CLEAR, L"Clear active lane");
        POINT sp = { x, y }; ClientToScreen(hwnd, &sp);
        int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, sp.x, sp.y, 0, hwnd, NULL);
        DestroyMenu(m);
        if (cmd == IDM_INS_DEL && hit >= 0 && hit < (int)ov->lane[st.lane].size()) {
            if (st.host.onPushUndo) st.host.onPushUndo();
            ov->lane[st.lane].erase(ov->lane[st.lane].begin() + (ptrdiff_t)hit);
            st.selPt = -1;
            NotifyEdit(trk);
        } else if (cmd == IDM_INS_LINEAR && hit >= 0 && hit < (int)ov->lane[st.lane].size()) {
            if (st.host.onPushUndo) st.host.onPushUndo();
            st.defaultMode = 0;
            ov->lane[st.lane][(size_t)hit].mode = 0;
            NotifyEdit(trk);
        } else if (cmd == IDM_INS_STEP && hit >= 0 && hit < (int)ov->lane[st.lane].size()) {
            if (st.host.onPushUndo) st.host.onPushUndo();
            st.defaultMode = 1;
            ov->lane[st.lane][(size_t)hit].mode = 1;
            NotifyEdit(trk);
        } else if (cmd == IDM_INS_BREAK && hit >= 0 && hit < (int)ov->lane[st.lane].size()) {
            if (st.host.onPushUndo) st.host.onPushUndo();
            ov->lane[st.lane][(size_t)hit].mode = 2;
            st.selPt = -1;
            st.activeSeg = -1;
            st.pendingNewSeg = true;
            NotifyEdit(trk);
            if (st.host.onStatus) st.host.onStatus(L"Segment ended (square cap). Next click starts a new independent piece.");
        } else if (cmd == IDM_INS_COPYSEG) {
            CopySelection(trk);
        } else if (cmd == IDM_INS_PASTESEG) {
            PasteAtTick(trk, XToTick(x));
        } else if (cmd == IDM_INS_DELSEL) {
            DeleteSelectedPoints(trk);
        } else if (cmd == IDM_INS_SMOOTH && hit >= 0 && hit < (int)ov->lane[st.lane].size()) {
            const int segId = ov->lane[st.lane][(size_t)hit].seg;
            std::vector<mc::CurvePoint> segPts;
            for (const auto& q : ov->lane[st.lane]) if (q.seg == segId) segPts.push_back(q);
            if (segPts.size() >= 2) {
                if (st.host.onPushUndo) st.host.onPushUndo();
                auto& pts = ov->lane[st.lane];
                pts.erase(std::remove_if(pts.begin(), pts.end(), [segId](const mc::CurvePoint& q) { return q.seg == segId; }), pts.end());
                for (size_t i = 0; i + 1 < segPts.size(); ++i) {
                    const auto& a = segPts[i];
                    const auto& b = segPts[i + 1];
                    pts.push_back(a);
                    if (a.mode == 0 && b.tick > a.tick + 16) {
                        const int steps = 4;
                        for (int s = 1; s < steps; ++s) {
                            double u = (double)s / (double)steps;
                            double ease = 0.5 - 0.5 * std::cos(3.141592653589793 * u);
                            mc::CurvePoint mp;
                            mp.tick = a.tick + (uint32_t)std::llround((double)(b.tick - a.tick) * u);
                            mp.value = (int)std::llround((double)a.value + ((double)b.value - (double)a.value) * ease);
                            mp.mode = 0;
                            mp.seg = segId;
                            pts.push_back(mp);
                        }
                    }
                }
                pts.push_back(segPts.back());
                ov->ClampAndSort(st.lane);
                st.selPt = -1;
                NotifyEdit(trk);
                if (st.host.onStatus) st.host.onStatus(L"Segment smoothed with cosine easing.");
            }
        } else if (cmd == IDM_INS_CLEAR && ov->HasLane(st.lane)) {
            if (st.host.onPushUndo) st.host.onPushUndo();
            ov->ClearLane(st.lane);
            st.selPt = -1;
            NotifyEdit(trk);
        }
        return 0;
    }
    case WM_MOUSEWHEEL: {
        const double notches = GET_WHEEL_DELTA_WPARAM(wp) / 120.0;
        const WORD keys = GET_KEYSTATE_WPARAM(wp);
        if (keys & MK_CONTROL) {
            if (st.host.onZoom) st.host.onZoom(std::pow(1.25, notches));
        } else {
            if (st.host.onScrollTime) st.host.onScrollTime(-notches);
        }
        return 0;
    }
    case WM_MOUSEHWHEEL: {
        const double notches = GET_WHEEL_DELTA_WPARAM(wp) / 120.0;
        if (st.host.onScrollTime) st.host.onScrollTime(notches);
        return 0;
    }
    case WM_KEYDOWN: {
        if (wp == VK_ESCAPE) {
            const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
            if (trk >= 0 && st.selPt >= 0 && st.host.overrides) {
                mc::TrackOverrides* ov = st.host.overrides(trk);
                if (ov && st.selPt < (int)ov->lane[st.lane].size()) {
                    if (st.host.onPushUndo) st.host.onPushUndo();
                    ov->lane[st.lane][(size_t)st.selPt].mode = 2;
                    if (st.host.onPointsChanged) st.host.onPointsChanged(trk);
                }
            }
            st.selPt = -1;
            st.selSet.clear();
            st.hasMarqRect = false;
            st.activeSeg = -1;
            st.pendingNewSeg = true;
            InvalidateRect(hwnd, NULL, FALSE);
            if (st.host.onStatus) st.host.onStatus(L"Segment ended (square cap). Ctrl+Click starts a new curve.");
            return 0;
        }
        if ((wp == 'C' || wp == 'c') && GetKeyState(VK_CONTROL) < 0) {
            const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
            CopySelection(trk);
            return 0;
        }
        if ((wp == 'V' || wp == 'v') && GetKeyState(VK_CONTROL) < 0) {
            const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
            uint32_t tk = st.host.startTick ? st.host.startTick() : (st.hoverTick >= 0 ? (uint32_t)st.hoverTick : 0);
            PasteAtTick(trk, tk);
            return 0;
        }
        if (wp == VK_DELETE) {
            const int trk = (st.host.isLoaded && st.host.isLoaded() && st.host.selectedTrack) ? st.host.selectedTrack() : -1;
            DeleteSelectedPoints(trk);
            return 0;
        }
        break;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

inline HWND Create(HINSTANCE hi, const Host& host) {
    State& st = S();
    st.host = host;
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"RubatoInspectorPane";
    RegisterClassW(&wc);
    st.hwnd = CreateWindowExW(0, L"RubatoInspectorPane", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                              0, 0, 100, INSPECTOR_BAR_H, host.hwndParent, NULL, hi, NULL);
    if (st.hwnd) {
        st.tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                                 WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                 CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                 st.hwnd, NULL, hi, NULL);
        if (st.tip) {
            TOOLINFOW ti = {};
            ti.cbSize = sizeof(ti);
            ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
            ti.hwnd = st.hwnd;
            ti.uId = (UINT_PTR)st.hwnd;
            ti.lpszText = const_cast<LPWSTR>(L"");
            SendMessageW(st.tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
            SendMessageW(st.tip, TTM_SETMAXTIPWIDTH, 0, 360);
            SendMessageW(st.tip, TTM_SETDELAYTIME, TTDT_INITIAL, 450);
        }
    }
    return st.hwnd;
}

} // namespace RubatoInspector
