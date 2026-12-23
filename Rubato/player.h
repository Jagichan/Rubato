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
// player.h - Real-time MIDI playback through the Windows winmm MIDI output API.
// (c) 2026, O.Jagannatha Rao (JagiChan)
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include "midi_core.h"

constexpr UINT WM_PLAYER_DONE = WM_APP + 1;

struct PEv {
    double ms = 0.0;
    int prio = 0;
    uint32_t msg = 0;              // packed short message (0 + empty sysex == dead)
    std::vector<uint8_t> sysex;    // complete sysex bytes if non-empty
};

struct PlaybackSchedule {
    double startMs = 0.0;
    double endMs = 0.0;
    double selEndMs = -1.0;
    std::vector<PEv> pre;          // chased events sent immediately on seek/start
    std::vector<PEv> sched;        // events with tick >= startTick (ms relative to startMs)
};

// MMA RP-015: controllers cleared by CC 121 (Reset All Controllers).
// Preserves Program Change, Bank Select (0, 32), Volume (7, 39), Pan (10, 42),
// Balance (8, 40), Portamento Time (5, 37), Sound Controllers (70..79),
// Effects Depth (91..95), and already-configured Pitch Bend Sensitivity.
inline bool IsResettableCC(uint8_t cc) {
    switch (cc) {
    case 1: case 33:   // Modulation (MSB/LSB)
    case 2: case 34:   // Breath Controller (MSB/LSB)
    case 4: case 36:   // Foot Controller (MSB/LSB)
    case 11: case 43:  // Expression (MSB/LSB)
    case 64:           // Damper Pedal / Sustain
    case 65:           // Portamento On/Off
    case 66:           // Sostenuto
    case 67:           // Soft Pedal
    case 68:           // Legato Footswitch
    case 69:           // Hold 2
    case 88:           // High Resolution Velocity Prefix
        return true;
    default:
        return false;
    }
}

inline PlaybackSchedule BuildPlaybackSchedule(
    const mc::Song& song,
    const std::vector<bool>& audible,
    uint32_t startTick,
    uint32_t endTick = 0)
{
    PlaybackSchedule out;
    const std::vector<mc::TempoSeg> tempo = mc::BuildTempoMap(song);

    struct Raw { uint32_t tick; int prio; size_t seq; const mc::Event* e; };
    std::vector<Raw> raw;
    size_t seq = 0;
    for (size_t ti = 0; ti < song.tracks.size(); ti++) {
        if (ti < audible.size() && !audible[ti]) continue;
        for (const mc::Event& e : song.tracks[ti].events) {
            if (e.IsChannel() || e.IsSysex()) {
                // Everything at/after startTick is scheduled, even behind a selection end:
                // Run() stops at selEndMs - or, when loop is switched off, plays to song end.
                raw.push_back({ e.tick, mc::Priority(e), seq++, &e });
            }
        }
    }
    std::sort(raw.begin(), raw.end(), [](const Raw& a, const Raw& b) {
        if (a.tick != b.tick) return a.tick < b.tick;
        if (a.prio != b.prio) return a.prio < b.prio;
        return a.seq < b.seq;
    });

    out.startMs = mc::TickToMs(tempo, song.ppq, startTick);

    struct ChanChase {
        bool hasCc0 = false;
        uint8_t cc0Val = 0;
        size_t cc0Order = 0;

        bool hasCc32 = false;
        uint8_t cc32Val = 0;
        size_t cc32Order = 0;

        bool hasPc = false;
        uint8_t pcVal = 0;
        size_t pcOrder = 0;

        uint8_t rpnMsb = 127;
        uint8_t rpnLsb = 127;
        bool hasPbRange = false;
        uint8_t pbRangeMsb = 2;
        bool hasPbRangeLsb = false;
        uint8_t pbRangeLsb = 0;

        std::map<uint8_t, uint8_t> activeCC;

        bool hasChPress = false;
        uint8_t chPressVal = 0;

        bool hasPb = false;
        uint8_t pbD1 = 0;
        uint8_t pbD2 = 64;
    };

    ChanChase chState[16];
    std::vector<PEv> preSysex;
    size_t order = 0;

    for (const Raw& r : raw) {
        const mc::Event& e = *r.e;
        if (r.tick < startTick) {
            if (e.IsSysex()) {
                PEv p;
                p.ms = 0.0;
                p.prio = r.prio;
                if (e.status == 0xF0) p.sysex.push_back(0xF0);
                p.sysex.insert(p.sysex.end(), e.data.begin(), e.data.end());
                if (!p.sysex.empty()) preSysex.push_back(std::move(p));
                ++order;
                continue;
            }
            if (!e.IsChannel()) continue;

            const int ch = e.status & 0x0F;
            const int hi = e.status & 0xF0;
            ChanChase& st = chState[ch];

            // Ignore notes and polyphonic key pressure before startTick
            if (hi == 0x80 || hi == 0x90 || hi == 0xA0) {
                ++order;
                continue;
            }

            if (hi == 0xC0) {
                st.hasPc = true;
                st.pcVal = e.d1;
                st.pcOrder = order++;
                continue;
            }
            if (hi == 0xD0) {
                st.hasChPress = true;
                st.chPressVal = e.d1;
                ++order;
                continue;
            }
            if (hi == 0xE0) {
                st.hasPb = true;
                st.pbD1 = e.d1;
                st.pbD2 = e.d2;
                ++order;
                continue;
            }

            if (hi == 0xB0) {
                const uint8_t cc = e.d1;
                // Ignore Channel Mode messages (120, 122..127)
                if (cc == 120 || cc == 122 || (cc >= 123 && cc <= 127)) {
                    ++order;
                    continue;
                }
                // CC 121: Reset All Controllers (MMA RP-015)
                if (cc == 121) {
                    st.hasPb = false;
                    st.hasChPress = false;
                    st.rpnMsb = 127;
                    st.rpnLsb = 127;
                    for (auto it = st.activeCC.begin(); it != st.activeCC.end(); ) {
                        if (IsResettableCC(it->first)) it = st.activeCC.erase(it);
                        else ++it;
                    }
                    ++order;
                    continue;
                }
                // Bank Select MSB / LSB
                if (cc == 0) {
                    st.hasCc0 = true;
                    st.cc0Val = e.d2;
                    st.cc0Order = order++;
                    continue;
                }
                if (cc == 32) {
                    st.hasCc32 = true;
                    st.cc32Val = e.d2;
                    st.cc32Order = order++;
                    continue;
                }
                // RPN / NRPN protocol CCs (excluded from generic active-CC map)
                if (cc == 101) {
                    st.rpnMsb = e.d2;
                    ++order;
                    continue;
                }
                if (cc == 100) {
                    st.rpnLsb = e.d2;
                    ++order;
                    continue;
                }
                if (cc == 99 || cc == 98) {
                    st.rpnMsb = 127;
                    st.rpnLsb = 127;
                    ++order;
                    continue;
                }
                if (cc == 6) {
                    if (st.rpnMsb == 0 && st.rpnLsb == 0) {
                        st.hasPbRange = true;
                        st.pbRangeMsb = e.d2;
                    }
                    ++order;
                    continue;
                }
                if (cc == 38) {
                    if (st.rpnMsb == 0 && st.rpnLsb == 0) {
                        if (!st.hasPbRange) {
                            st.hasPbRange = true;
                            st.pbRangeMsb = 2;
                        }
                        st.hasPbRangeLsb = true;
                        st.pbRangeLsb = e.d2;
                    }
                    ++order;
                    continue;
                }
                if (cc == 96 || cc == 97) {
                    ++order;
                    continue;
                }

                // Generic continuous/switch CC
                st.activeCC[cc] = e.d2;
                ++order;
                continue;
            }
            ++order;
        } else {
            PEv p;
            p.prio = r.prio;
            p.ms = mc::TickToMs(tempo, song.ppq, r.tick) - out.startMs;
            if (e.IsSysex()) {
                if (e.status == 0xF0) p.sysex.push_back(0xF0);
                p.sysex.insert(p.sysex.end(), e.data.begin(), e.data.end());
                if (p.sysex.empty()) continue;
            } else {
                p.msg = (uint32_t)e.status | ((uint32_t)e.d1 << 8) | ((uint32_t)e.d2 << 16);
            }
            out.sched.push_back(std::move(p));
        }
    }

    auto makeShort = [](uint8_t status, uint8_t d1, uint8_t d2) -> PEv {
        PEv p;
        p.ms = 0.0;
        p.prio = 2;
        p.msg = (uint32_t)status | ((uint32_t)d1 << 8) | ((uint32_t)d2 << 16);
        return p;
    };

    // Deterministic MIDI-safe pre emission order:
    // 1. SysEx events chronologically
    for (PEv& sx : preSysex) out.pre.push_back(std::move(sx));

    // 2. Per channel (0..15)
    for (int ch = 0; ch < 16; ch++) {
        const ChanChase& st = chState[ch];
        const uint8_t ccStatus = (uint8_t)(0xB0 | ch);

        // Bank Select (pre-PC) -> Program Change -> Bank Select (post-PC)
        if (st.hasCc0 && (!st.hasPc || st.cc0Order <= st.pcOrder))
            out.pre.push_back(makeShort(ccStatus, 0, st.cc0Val));
        if (st.hasCc32 && (!st.hasPc || st.cc32Order <= st.pcOrder))
            out.pre.push_back(makeShort(ccStatus, 32, st.cc32Val));
        if (st.hasPc)
            out.pre.push_back(makeShort((uint8_t)(0xC0 | ch), st.pcVal, 0));
        if (st.hasCc0 && st.hasPc && st.cc0Order > st.pcOrder)
            out.pre.push_back(makeShort(ccStatus, 0, st.cc0Val));
        if (st.hasCc32 && st.hasPc && st.cc32Order > st.pcOrder)
            out.pre.push_back(makeShort(ccStatus, 32, st.cc32Val));

        // Pitch Bend Sensitivity RPN (0,0)
        if (st.hasPbRange) {
            out.pre.push_back(makeShort(ccStatus, 101, 0));
            out.pre.push_back(makeShort(ccStatus, 100, 0));
            out.pre.push_back(makeShort(ccStatus, 6, st.pbRangeMsb));
            if (st.hasPbRangeLsb)
                out.pre.push_back(makeShort(ccStatus, 38, st.pbRangeLsb));
            out.pre.push_back(makeShort(ccStatus, 101, 127));
            out.pre.push_back(makeShort(ccStatus, 100, 127));
        }

        // Volume (CC 7), Pan (CC 10), Expression (CC 11), then other active CCs sorted by CC number
        auto emitIfPresent = [&](uint8_t ccNum) {
            auto it = st.activeCC.find(ccNum);
            if (it != st.activeCC.end())
                out.pre.push_back(makeShort(ccStatus, ccNum, it->second));
        };
        emitIfPresent(7);
        emitIfPresent(10);
        emitIfPresent(11);
        for (const auto& kv : st.activeCC) {
            if (kv.first == 7 || kv.first == 10 || kv.first == 11) continue;
            out.pre.push_back(makeShort(ccStatus, kv.first, kv.second));
        }

        // Channel Aftertouch (0xD0)
        if (st.hasChPress)
            out.pre.push_back(makeShort((uint8_t)(0xD0 | ch), st.chPressVal, 0));

        // Pitch Bend (0xE0)
        if (st.hasPb)
            out.pre.push_back(makeShort((uint8_t)(0xE0 | ch), st.pbD1, st.pbD2));
    }

    out.selEndMs = (endTick > 0) ? mc::TickToMs(tempo, song.ppq, endTick) - out.startMs : -1.0;
    out.endMs = mc::TickToMs(tempo, song.ppq, song.EndTick()) - out.startMs;
    if (out.endMs < 0) out.endMs = 0;
    if (!out.sched.empty()) out.endMs = std::max(out.endMs, out.sched.back().ms);
    return out;
}

struct RulerMouseUpResult {
    uint32_t startTick = 0;
    uint32_t selStart = 0;
    uint32_t selEnd = 0;
    bool     plainClick = false;
    bool     shouldPlay = false;
};

inline RulerMouseUpResult ComputeRulerMouseUp(
    uint32_t anchorTick, uint32_t selStart, uint32_t selEnd,
    uint32_t beatTicks, uint32_t lenTicks, bool loaded)
{
    RulerMouseUpResult r;
    const uint32_t beat = beatTicks > 0 ? beatTicks : 1u;
    r.plainClick = (selEnd <= selStart) || (selEnd - selStart < beat);
    if (r.plainClick) {
        r.startTick = (lenTicks > 0 && anchorTick > lenTicks) ? lenTicks : anchorTick;
        r.selStart = 0;
        r.selEnd = 0;
        r.shouldPlay = loaded;
    } else {
        r.startTick = selStart;
        r.selStart = selStart;
        r.selEnd = selEnd;
        r.shouldPlay = false;
    }
    return r;
}

class Player {
public:
    using PEv = ::PEv;

    Player() : hThread_(NULL), hOut_(NULL), stop_(false), running_(false), pos_(0.0),
               notify_(NULL), loopStart_(0), end_(0) {
        InitializeCriticalSection(&cs_);
    }
    ~Player() { Stop(); DeleteCriticalSection(&cs_); }

    // dev: device id, or MIDI_MAPPER.  audible[i] == false mutes track i.
    // Plays from startTick to endTick (0 = end of the song).  With loop, playback jumps back to loopStartTick.
    // While a loop is running, SetLoop(false) leaves the loop: the music then simply continues to the end of the song.
    bool Start(const mc::Song& song, UINT dev, const std::vector<bool>& audible,
               uint32_t startTick, uint32_t loopStartTick, uint32_t endTick,
               bool loop, HWND notify, std::wstring& err)
    {
        Stop();
        song_ = song; aud_ = audible; loopStart_ = loopStartTick; end_ = endTick;
        loop_ = loop; contToEnd_ = false; notify_ = notify;
        BuildSchedule(startTick);

        MMRESULT rc = midiOutOpen(&hOut_, dev, 0, 0, CALLBACK_NULL);
        if (rc != MMSYSERR_NOERROR) {
            wchar_t buf[256] = L"";
            midiOutGetErrorTextW(rc, buf, 256);
            err = std::wstring(L"Cannot open MIDI output: ") + buf;
            hOut_ = NULL;
            return false;
        }
        stop_ = false; running_ = true; pos_ = schedule_.startMs;
        hThread_ = CreateThread(NULL, 0, ThreadProc, this, 0, NULL);
        if (!hThread_) {
            midiOutClose(hOut_); hOut_ = NULL; running_ = false;
            err = L"Cannot create playback thread.";
            return false;
        }
        return true;
    }

    void Stop() {
        if (hThread_) {
            stop_ = true;
            WaitForSingleObject(hThread_, 3000);
            CloseHandle(hThread_);
            hThread_ = NULL;
        }
    }

    // Sends a short message immediately (used to change pan / volume while playing).
    void SendLive(DWORD msg) {
        EnterCriticalSection(&cs_);
        if (hOut_ && running_.load()) midiOutShortMsg(hOut_, msg);
        LeaveCriticalSection(&cs_);
    }

    // Switches looping on / off while playing.  Switching it off while the loop is running makes playback
    // continue past the loop end to the end of the song instead of stopping or jumping back.
    void SetLoop(bool on) {
        if (!on && loop_.load() && running_.load()) contToEnd_ = true;
        loop_ = on;
    }

    bool   IsPlaying() const { return running_.load(); }
    double PosMs() const     { return pos_.load(); }

    const PlaybackSchedule& LastSchedule() const { return schedule_; }
    const std::vector<PEv>& pre() const { return schedule_.pre; }
    const std::vector<PEv>& sched() const { return schedule_.sched; }

private:
    void BuildSchedule(uint32_t startTick) {
        schedule_ = BuildPlaybackSchedule(song_, aud_, startTick, end_);
    }

    static DWORD WINAPI ThreadProc(LPVOID p) { static_cast<Player*>(p)->Run(); return 0; }

    void Send(const PEv& e) {
        if (!e.sysex.empty()) {
            std::vector<uint8_t> buf = e.sysex;
            MIDIHDR h; memset(&h, 0, sizeof h);
            h.lpData = (LPSTR)buf.data();
            h.dwBufferLength = (DWORD)buf.size();
            h.dwBytesRecorded = (DWORD)buf.size();
            EnterCriticalSection(&cs_);
            if (hOut_ && midiOutPrepareHeader(hOut_, &h, sizeof h) == MMSYSERR_NOERROR) {
                if (midiOutLongMsg(hOut_, &h, sizeof h) == MMSYSERR_NOERROR) {
                    LeaveCriticalSection(&cs_);
                    for (int i = 0; i < 500 && (h.dwFlags & MHDR_DONE) == 0; i++) Sleep(1);
                    EnterCriticalSection(&cs_);
                }
                if (hOut_) midiOutUnprepareHeader(hOut_, &h, sizeof h);
            }
            LeaveCriticalSection(&cs_);
        } else if (e.msg) {
            EnterCriticalSection(&cs_);
            if (hOut_) midiOutShortMsg(hOut_, e.msg);
            LeaveCriticalSection(&cs_);
        }
    }

public:
    static void SendPanicMessages(HMIDIOUT h) {
        if (!h) return;
        for (int ch = 0; ch < 16; ch++) {
            midiOutShortMsg(h, (DWORD)(0xB0 | ch) | (64u << 8));                  // sustain off
            midiOutShortMsg(h, (DWORD)(0xB0 | ch) | (123u << 8));                 // all notes off
            midiOutShortMsg(h, (DWORD)(0xB0 | ch) | (120u << 8));                 // all sound off
            midiOutShortMsg(h, (DWORD)(0xB0 | ch) | (121u << 8));                 // reset all controllers
            midiOutShortMsg(h, (DWORD)(0xE0 | ch) | (0u << 8) | (64u << 16));     // pitch bend center
            midiOutShortMsg(h, (DWORD)(0xB0 | ch) | (1u << 8));                   // modulation 0
            midiOutShortMsg(h, (DWORD)(0xB0 | ch) | (2u << 8) | (127u << 16));    // breath neutral/full
            midiOutShortMsg(h, (DWORD)(0xB0 | ch) | (11u << 8) | (127u << 16));   // expression neutral/full
        }
        midiOutReset(h);
    }

    static bool PanicResetDevice(UINT dev) {
        HMIDIOUT h = NULL;
        if (midiOutOpen(&h, dev, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR || !h) return false;
        SendPanicMessages(h);
        midiOutClose(h);
        return true;
    }

    // Panic reset: immediately silences stuck notes and resets controllers on all 16 channels.
    // Works both while playing (reuses the open handle) and when stopped (opens/resets/closes device).
    bool Panic(UINT dev) {
        EnterCriticalSection(&cs_);
        HMIDIOUT h = hOut_;
        if (h) {
            SendPanicMessages(h);
            LeaveCriticalSection(&cs_);
            return true;
        }
        LeaveCriticalSection(&cs_);
        return PanicResetDevice(dev);
    }

private:
    void AllNotesOff() {
        EnterCriticalSection(&cs_);                  // SendLive() (UI thread) uses the same handle under this lock
        if (hOut_) {
            for (int ch = 0; ch < 16; ch++) {
                midiOutShortMsg(hOut_, (DWORD)(0xB0 | ch) | (64u << 8));    // sustain off
                midiOutShortMsg(hOut_, (DWORD)(0xB0 | ch) | (123u << 8));   // all notes off
                // leave the channel neutral: a stop in the middle of a scoop or a release tail must not leave the next
                // pass (loop, restart, live audition) out of tune or nearly silent
                midiOutShortMsg(hOut_, (DWORD)(0xE0 | ch) | (0u << 8) | (64u << 16));   // pitch bend centre
                midiOutShortMsg(hOut_, (DWORD)(0xB0 | ch) | (1u << 8));                  // modulation 0
                midiOutShortMsg(hOut_, (DWORD)(0xB0 | ch) | (2u << 8) | (127u << 16));   // breath full
                midiOutShortMsg(hOut_, (DWORD)(0xB0 | ch) | (11u << 8) | (127u << 16));  // expression full
            }
        }
        LeaveCriticalSection(&cs_);
    }

    void Run() {
        timeBeginPeriod(1);
        LARGE_INTEGER freq = {}; QueryPerformanceFrequency(&freq);
        bool firstPass = true, again = false;
        do {
            if (!firstPass) BuildSchedule(loopStart_);               // later passes start at the loop start
            firstPass = false;
            bool hitSelEnd = false;
            for (const PEv& e : schedule_.pre) Send(e);
            LARGE_INTEGER t0 = {}; QueryPerformanceCounter(&t0);
            auto nowMs = [&]() {
                LARGE_INTEGER t = {}; QueryPerformanceCounter(&t);
                return (double)(t.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart;
            };
            size_t i = 0;
            while (!stop_ && i < schedule_.sched.size()) {
                double now = nowMs();
                pos_ = schedule_.startMs + now;
                // end of the selection reached: stop / loop here - unless the loop was left, then play on
                if (schedule_.selEndMs >= 0 && now >= schedule_.selEndMs && !contToEnd_) { hitSelEnd = true; break; }
                double due = schedule_.sched[i].ms;
                if (now >= due) { Send(schedule_.sched[i]); ++i; }
                else if (due - now > 2.0) Sleep(1);
                else SwitchToThread();
            }
            while (!stop_ && !hitSelEnd) {      // wait for the end of the song / selection
                double now = nowMs();
                pos_ = schedule_.startMs + now;
                if (schedule_.selEndMs >= 0 && now >= schedule_.selEndMs && !contToEnd_) { hitSelEnd = true; break; }
                if (now >= schedule_.endMs) break;
                Sleep(1);
            }
            AllNotesOff();
            again = !stop_ && loop_.load();     // a selection that is not looped is played once
        } while (again);

        EnterCriticalSection(&cs_);
        HMIDIOUT h = hOut_; hOut_ = NULL;
        LeaveCriticalSection(&cs_);
        midiOutReset(h);
        midiOutClose(h);
        timeEndPeriod(1);
        running_ = false;
        if (notify_) PostMessage(notify_, WM_PLAYER_DONE, 0, 0);
    }

    HANDLE   hThread_;
    HMIDIOUT hOut_;
    std::atomic<bool>   stop_, running_;
    std::atomic<double> pos_;
    std::atomic<bool> loop_{ false }, contToEnd_{ false };
    HWND   notify_;
    uint32_t loopStart_, end_;
    mc::Song song_;
    std::vector<bool> aud_;
    CRITICAL_SECTION cs_;
    PlaybackSchedule schedule_;
};
