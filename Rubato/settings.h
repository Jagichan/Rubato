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
// settings.h - Portable Rubato.ini persistence with one-time HKCU migration and APPDATA fallback.
// (c) 2026, O.Jagannatha Rao (JagiChan)
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <cwchar>
#include <string>
#include <vector>
#include "favorites.h"

namespace RubatoSettings {

struct ViewPrefs {
    bool inspectorOpen     = false;   // starts collapsed by default
    int  inspectorHeight   = 180;     // remembered user-resized height when expanded
    int  inspectorLane     = 1;       // 0=PB, 1=EXP(11), 2=MOD(1), 3=BREATH(2), 4=VOL(7), 5=VEL, 6=INT%
    bool inspectorDiff     = true;    // Before/After delta shading on by default
};

inline bool IsDirWritable(const std::wstring& dir) {
    if (dir.empty()) return false;
    std::wstring probe = dir + L"\\.rubato_write_probe.tmp";
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

inline std::wstring GetExeDirLocal() {
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD n = GetModuleFileNameW(NULL, buf, MAX_PATH * 2);
    if (n == 0) return L".";
    std::wstring p(buf, n);
    size_t s = p.find_last_of(L"\\/");
    return (s == std::wstring::npos) ? L"." : p.substr(0, s);
}

inline std::wstring GetAppDataDir() {
    wchar_t buf[MAX_PATH * 2] = {};
    if (GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH * 2) > 0 && buf[0]) {
        std::wstring d = std::wstring(buf) + L"\\Rubato";
        CreateDirectoryW(d.c_str(), NULL);
        return d;
    }
    return GetExeDirLocal();
}

// Prefers <exe_dir>\Rubato.ini for portability; falls back to %APPDATA%\Rubato\Rubato.ini if read-only.
inline std::wstring ResolveIniPath() {
    static std::wstring cached;
    if (!cached.empty()) return cached;
    std::wstring exeDir = GetExeDirLocal();
    std::wstring localIni = exeDir + L"\\Rubato.ini";
    if (GetFileAttributesW(localIni.c_str()) != INVALID_FILE_ATTRIBUTES &&
        (GetFileAttributesW(localIni.c_str()) & FILE_ATTRIBUTE_READONLY) == 0) {
        cached = localIni;
        return cached;
    }
    if (IsDirWritable(exeDir)) {
        cached = localIni;
        return cached;
    }
    cached = GetAppDataDir() + L"\\Rubato.ini";
    return cached;
}

inline bool LoadRecentFromRegistry(std::vector<std::wstring>& out, int maxRecent = 10) {
    out.clear();
    HKEY k = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Rubato", 0, KEY_READ, &k) != ERROR_SUCCESS)
        return false;
    for (int i = 0; i < maxRecent; ++i) {
        wchar_t name[16], buf[MAX_PATH * 2] = {};
        DWORD sz = sizeof(buf), type = 0;
        swprintf(name, 16, L"Recent%d", i);
        if (RegQueryValueExW(k, name, NULL, &type, (LPBYTE)buf, &sz) == ERROR_SUCCESS &&
            type == REG_SZ && buf[0]) {
            buf[MAX_PATH * 2 - 1] = 0;
            out.push_back(buf);
        }
    }
    RegCloseKey(k);
    return !out.empty();
}

inline bool LoadRecent(std::vector<std::wstring>& out, const std::wstring& iniPath, int maxRecent = 10) {
    out.clear();
    if (GetFileAttributesW(iniPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        wchar_t buf[MAX_PATH * 2];
        for (int i = 0; i < maxRecent; ++i) {
            wchar_t name[16];
            swprintf(name, 16, L"Recent%d", i);
            buf[0] = 0;
            GetPrivateProfileStringW(L"Recent", name, L"", buf, MAX_PATH * 2, iniPath.c_str());
            if (buf[0]) out.push_back(buf);
        }
        return true;
    }
    // One-time migration from HKCU when Rubato.ini does not exist yet
    return LoadRecentFromRegistry(out, maxRecent);
}

inline bool SaveRecent(const std::vector<std::wstring>& recent, const std::wstring& iniPath, int maxRecent = 10) {
    WritePrivateProfileSectionW(L"Recent", L"", iniPath.c_str());
    bool ok = true;
    const int n = std::min<int>((int)recent.size(), maxRecent);
    for (int i = 0; i < n; ++i) {
        wchar_t name[16];
        swprintf(name, 16, L"Recent%d", i);
        if (!WritePrivateProfileStringW(L"Recent", name, recent[(size_t)i].c_str(), iniPath.c_str()))
            ok = false;
    }
    return ok;
}

inline bool LoadFavorites(FavoriteStore& store, const std::wstring& iniPath) {
    if (GetFileAttributesW(iniPath.c_str()) != INVALID_FILE_ATTRIBUTES)
        return store.LoadFromIni(iniPath.c_str());
    // One-time migration from HKCU\Software\Rubato\Favorites
    return store.LoadFromRegistry();
}

inline bool SaveFavorites(const FavoriteStore& store, const std::wstring& iniPath) {
    return store.SaveToIni(iniPath.c_str());
}

inline void LoadViewPrefs(ViewPrefs& vp, const std::wstring& iniPath) {
    if (GetFileAttributesW(iniPath.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    vp.inspectorOpen   = GetPrivateProfileIntW(L"View", L"InspectorOpen", 0, iniPath.c_str()) != 0;
    vp.inspectorHeight = std::max(110, std::min(600, (int)GetPrivateProfileIntW(L"View", L"InspectorHeight", 180, iniPath.c_str())));
    vp.inspectorLane   = std::max(0, std::min(6, (int)GetPrivateProfileIntW(L"View", L"InspectorLane", 1, iniPath.c_str())));
    vp.inspectorDiff   = GetPrivateProfileIntW(L"View", L"InspectorDiff", 1, iniPath.c_str()) != 0;
}

inline void SaveViewPrefs(const ViewPrefs& vp, const std::wstring& iniPath) {
    wchar_t b[32];
    swprintf(b, 32, L"%d", vp.inspectorOpen ? 1 : 0);
    WritePrivateProfileStringW(L"View", L"InspectorOpen", b, iniPath.c_str());
    swprintf(b, 32, L"%d", std::max(110, std::min(600, vp.inspectorHeight)));
    WritePrivateProfileStringW(L"View", L"InspectorHeight", b, iniPath.c_str());
    swprintf(b, 32, L"%d", std::max(0, std::min(6, vp.inspectorLane)));
    WritePrivateProfileStringW(L"View", L"InspectorLane", b, iniPath.c_str());
    swprintf(b, 32, L"%d", vp.inspectorDiff ? 1 : 0);
    WritePrivateProfileStringW(L"View", L"InspectorDiff", b, iniPath.c_str());
}

} // namespace RubatoSettings
