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
// favorites.h - Preset Favorites store, registry persistence, and Presets popup menu builder.
// (c) 2026, O.Jagannatha Rao (JagiChan)
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cwchar>
#include <string>
#include <utility>
#include <vector>

// Command IDs for the Presets Favorites submenu (non-overlapping with main.cpp IDs:
// ID_ADSR0=450, ID_PRESET_LEARN=498, ID_PRESET_BROWSE=499, ID_PRESETMENU0=500,
// ID_PATCH0=1001..1128, ID_KORG_*=1500..1532, IDC_BYPASSOFF=9110).
constexpr int ID_FAV_MANAGE     = 5000;
constexpr int ID_FAV_TOGGLE_CUR = 5001;
constexpr int ID_FAVMENU0       = 5100; // 5100 .. 5999
constexpr int FAV_MENU_MAX      = 900;
constexpr int ID_FAV_ADD0       = 6000; // 6000 .. 7499
constexpr int FAV_ADD_MAX       = 1500;
constexpr int ID_FAV_REM0       = 7500; // 7500 .. 8399
constexpr int FAV_REM_MAX       = 900;

// Escape single '&' to '&&' so Win32 menus do not swallow it as an accelerator mnemonic.
inline std::wstring EscapeMenuText(std::wstring s) {
    for (size_t i = s.find(L'&'); i != std::wstring::npos; i = s.find(L'&', i + 2))
        s.insert(i, L"&");
    return s;
}

// Canonical key identifying a preset across factory and user categories.
inline std::wstring MakePresetKey(const std::wstring& category, const std::wstring& label) {
    return category + L"|" + label;
}

inline bool EqualPresetKey(const std::wstring& a, const std::wstring& b) {
    return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

class FavoriteStore {
public:
    bool IsFavorite(const std::wstring& key) const {
        if (key.empty()) return false;
        for (const std::wstring& k : keys_) {
            if (EqualPresetKey(k, key)) return true;
        }
        return false;
    }

    // Idempotent add: returns true iff newly added.
    bool Add(const std::wstring& key) {
        if (key.empty() || IsFavorite(key)) return false;
        keys_.push_back(key);
        return true;
    }

    // Idempotent remove: returns true iff at least one matching entry was removed.
    bool Remove(const std::wstring& key) {
        if (key.empty()) return false;
        bool removed = false;
        for (size_t i = 0; i < keys_.size();) {
            if (EqualPresetKey(keys_[i], key)) {
                keys_.erase(keys_.begin() + (ptrdiff_t)i);
                removed = true;
            } else {
                ++i;
            }
        }
        return removed;
    }

    // Toggles membership: returns true if now favorited, false if removed (or empty key).
    bool Toggle(const std::wstring& key) {
        if (key.empty()) return false;
        if (IsFavorite(key)) {
            Remove(key);
            return false;
        }
        Add(key);
        return true;
    }

    void Clear() { keys_.clear(); }

    const std::vector<std::wstring>& Keys() const { return keys_; }

    // Replaces keys, deduplicating case-insensitively while preserving first-seen order.
    void SetKeys(std::vector<std::wstring> keys) {
        keys_.clear();
        keys_.reserve(keys.size());
        for (std::wstring& k : keys) {
            if (!k.empty() && !IsFavorite(k))
                keys_.push_back(std::move(k));
        }
    }

    // Resolves favorite keys to indices in `presets`, sorted alphabetically by label then category.
    // Missing presets (e.g. deleted user .rps files) are gracefully ignored.
    template <typename Entry>
    std::vector<size_t> ResolveIndices(const std::vector<Entry>& presets) const {
        std::vector<size_t> idx;
        for (size_t i = 0; i < presets.size(); ++i) {
            if (IsFavorite(MakePresetKey(presets[i].category, presets[i].label)))
                idx.push_back(i);
        }
        std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) {
            const int cmpLabel = _wcsicmp(presets[a].label.c_str(), presets[b].label.c_str());
            if (cmpLabel != 0) return cmpLabel < 0;
            const int cmpCat = _wcsicmp(presets[a].category.c_str(), presets[b].category.c_str());
            if (cmpCat != 0) return cmpCat < 0;
            return a < b;
        });
        return idx;
    }

    bool LoadFromRegistry(const wchar_t* subkey = L"Software\\Rubato\\Favorites") {
        keys_.clear();
        if (!subkey || !*subkey) return false;
        HKEY k = NULL;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, subkey, 0, KEY_READ, &k) != ERROR_SUCCESS)
            return false;

        DWORD count = 0, type = 0, sz = sizeof(count);
        if (RegQueryValueExW(k, L"Count", NULL, &type, (LPBYTE)&count, &sz) == ERROR_SUCCESS &&
            type == REG_DWORD) {
            const DWORD maxLoad = 4096;
            const DWORD n = count < maxLoad ? count : maxLoad;
            std::vector<std::wstring> loaded;
            loaded.reserve(n);
            for (DWORD i = 0; i < n; ++i) {
                wchar_t name[32];
                swprintf(name, 32, L"Item%u", (unsigned)i);
                DWORD bytes = 0, vtype = 0;
                if (RegQueryValueExW(k, name, NULL, &vtype, NULL, &bytes) == ERROR_SUCCESS &&
                    vtype == REG_SZ && bytes >= sizeof(wchar_t)) {
                    std::vector<wchar_t> buf(bytes / sizeof(wchar_t) + 1, L'\0');
                    DWORD readBytes = (DWORD)(buf.size() * sizeof(wchar_t));
                    if (RegQueryValueExW(k, name, NULL, &vtype, (LPBYTE)buf.data(), &readBytes) == ERROR_SUCCESS &&
                        vtype == REG_SZ) {
                        buf.back() = L'\0';
                        if (buf[0]) loaded.emplace_back(buf.data());
                    }
                }
            }
            SetKeys(std::move(loaded));
        }

        RegCloseKey(k);
        return true;
    }

    bool SaveToRegistry(const wchar_t* subkey = L"Software\\Rubato\\Favorites") const {
        if (!subkey || !*subkey) return false;
        HKEY k = NULL;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, subkey, 0, NULL, 0,
                            KEY_READ | KEY_WRITE, NULL, &k, NULL) != ERROR_SUCCESS) {
            return false;
        }

        DWORD prevCount = 0, type = 0, sz = sizeof(prevCount);
        if (RegQueryValueExW(k, L"Count", NULL, &type, (LPBYTE)&prevCount, &sz) != ERROR_SUCCESS ||
            type != REG_DWORD) {
            prevCount = 0;
        }

        bool ok = true;
        const DWORD count = (DWORD)keys_.size();
        if (RegSetValueExW(k, L"Count", 0, REG_DWORD, (const BYTE*)&count, sizeof(count)) != ERROR_SUCCESS)
            ok = false;

        for (DWORD i = 0; i < count; ++i) {
            wchar_t name[32];
            swprintf(name, 32, L"Item%u", (unsigned)i);
            const std::wstring& val = keys_[(size_t)i];
            if (RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)val.c_str(),
                               (DWORD)((val.size() + 1) * sizeof(wchar_t))) != ERROR_SUCCESS) {
                ok = false;
            }
        }

        // Remove any stale ItemK entries beyond the new count.
        const DWORD maxClean = prevCount < 8192 ? prevCount : 8192;
        for (DWORD i = count; ; ++i) {
            wchar_t name[32];
            swprintf(name, 32, L"Item%u", (unsigned)i);
            const LONG rc = RegDeleteValueW(k, name);
            if (rc == ERROR_FILE_NOT_FOUND && i >= maxClean) break;
            if (i >= 8192) break;
        }

        RegCloseKey(k);
        return ok;
    }

    // Portable INI persistence: [Favorites] Count=N, Item0=..., Item1=...
    static std::wstring ResolveFullIniPath(const wchar_t* iniPath) {
        if (!iniPath || !*iniPath) return L"";
        wchar_t full[MAX_PATH * 2] = {};
        DWORD n = GetFullPathNameW(iniPath, MAX_PATH * 2, full, NULL);
        return (n > 0 && n < MAX_PATH * 2) ? std::wstring(full, n) : std::wstring(iniPath);
    }

    bool LoadFromIni(const wchar_t* iniPath) {
        keys_.clear();
        std::wstring full = ResolveFullIniPath(iniPath);
        if (full.empty()) return false;
        if (GetFileAttributesW(full.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
        const UINT count = GetPrivateProfileIntW(L"Favorites", L"Count", 0, full.c_str());
        const UINT n = count < 4096 ? count : 4096;
        std::vector<std::wstring> loaded;
        loaded.reserve(n);
        wchar_t buf[1024];
        for (UINT i = 0; i < n; ++i) {
            wchar_t name[32];
            swprintf(name, 32, L"Item%u", (unsigned)i);
            buf[0] = L'\0';
            GetPrivateProfileStringW(L"Favorites", name, L"", buf, 1024, full.c_str());
            if (buf[0]) loaded.emplace_back(buf);
        }
        SetKeys(std::move(loaded));
        return true;
    }

    bool SaveToIni(const wchar_t* iniPath) const {
        std::wstring full = ResolveFullIniPath(iniPath);
        if (full.empty()) return false;
        // Clear previous [Favorites] section cleanly before writing current list.
        WritePrivateProfileSectionW(L"Favorites", L"", full.c_str());
        wchar_t num[32];
        swprintf(num, 32, L"%u", (unsigned)keys_.size());
        bool ok = WritePrivateProfileStringW(L"Favorites", L"Count", num, full.c_str()) != FALSE;
        for (size_t i = 0; i < keys_.size(); ++i) {
            wchar_t name[32];
            swprintf(name, 32, L"Item%u", (unsigned)i);
            if (!WritePrivateProfileStringW(L"Favorites", name, keys_[i].c_str(), full.c_str()))
                ok = false;
        }
        return ok;
    }

private:
    std::vector<std::wstring> keys_;
};

struct PresetsMenuAdsrItem {
    int styleIndex = 0;
    std::wstring name;
};

struct PresetsMenuOptions {
    std::wstring currentPresetLabel;
    bool includeAdsrSubmenu = false;
    std::vector<PresetsMenuAdsrItem> adsrStyles;
    int idAdsr0 = 450;
    int idPresetMenu0 = 500;
    int idPresetLearn = 498;
    int idPresetBrowse = 499;
    bool includeLearnAndBrowse = true;
};

struct PresetsMenuMap {
    std::vector<size_t> favPresetIndices;
    std::vector<size_t> remPresetIndices;
    std::wstring currentPresetKey;
    bool currentIsFavorite = false;
    size_t presetCount = 0;
    int idPresetMenu0 = 500;

    int ResolveFavCommand(int cmd) const {
        if (cmd < ID_FAVMENU0) return -1;
        const size_t k = (size_t)(cmd - ID_FAVMENU0);
        if (k >= favPresetIndices.size()) return -1;
        return (int)favPresetIndices[k];
    }

    int ResolveAddCommand(int cmd) const {
        if (cmd < ID_FAV_ADD0 || cmd >= ID_FAV_ADD0 + FAV_ADD_MAX) return -1;
        const size_t idx = (size_t)(cmd - ID_FAV_ADD0);
        if (idx >= presetCount) return -1;
        return (int)idx;
    }

    int ResolveRemCommand(int cmd) const {
        if (cmd < ID_FAV_REM0) return -1;
        const size_t k = (size_t)(cmd - ID_FAV_REM0);
        if (k >= remPresetIndices.size()) return -1;
        return (int)remPresetIndices[k];
    }

    int ResolveCategoryPresetCommand(int cmd) const {
        if (cmd < idPresetMenu0 || cmd >= ID_FAV_MANAGE) return -1;
        const size_t idx = (size_t)(cmd - idPresetMenu0);
        if (idx >= presetCount) return -1;
        return (int)idx;
    }
};

// Builds the Presets popup menu with:
//   Position 0: "Favorites" submenu (resolved favorites, current-preset toggle, Add/Remove, Manage)
//   Position 1: separator
//   Positions 2+: alphabetically sorted category submenus (+ optional ADSR, Learn, Open file)
template <typename Entry>
inline HMENU BuildPresetsPopupMenu(
    const std::vector<Entry>& presets,
    const FavoriteStore& store,
    PresetsMenuMap& outMap,
    const PresetsMenuOptions& opts = PresetsMenuOptions())
{
    outMap = PresetsMenuMap();
    outMap.presetCount = presets.size();
    outMap.idPresetMenu0 = opts.idPresetMenu0;

    HMENU root = CreatePopupMenu();
    if (!root) return NULL;

    // 1. Resolve favorites and detect duplicate labels across categories among favorites.
    const std::vector<size_t> favIdx = store.ResolveIndices(presets);
    auto isDuplicateFavLabel = [&](size_t targetPos) -> bool {
        const std::wstring& lbl = presets[favIdx[targetPos]].label;
        int count = 0;
        for (size_t j = 0; j < favIdx.size(); ++j) {
            if (_wcsicmp(presets[favIdx[j]].label.c_str(), lbl.c_str()) == 0) {
                ++count;
                if (count > 1) return true;
            }
        }
        return false;
    };

    auto favDisplayLabel = [&](size_t pos) -> std::wstring {
        const Entry& e = presets[favIdx[pos]];
        if (isDuplicateFavLabel(pos))
            return e.label + L"  (" + e.category + L")";
        return e.label;
    };

    // 2. Position 0: "Favorites" submenu.
    HMENU favMenu = CreatePopupMenu();
    if (favIdx.empty()) {
        AppendMenuW(favMenu, MF_STRING | MF_GRAYED, 0, L"(empty)");
    } else {
        const size_t limit = favIdx.size() < (size_t)FAV_MENU_MAX ? favIdx.size() : (size_t)FAV_MENU_MAX;
        outMap.favPresetIndices.reserve(limit);
        for (size_t k = 0; k < limit; ++k) {
            outMap.favPresetIndices.push_back(favIdx[k]);
            AppendMenuW(favMenu, MF_STRING, (UINT_PTR)(ID_FAVMENU0 + (int)k),
                        EscapeMenuText(favDisplayLabel(k)).c_str());
        }
    }

    AppendMenuW(favMenu, MF_SEPARATOR, 0, NULL);

    // Optional current-preset quick toggle when currentPresetLabel matches an entry.
    if (!opts.currentPresetLabel.empty()) {
        size_t matchedIdx = presets.size();
        for (size_t i = 0; i < presets.size(); ++i) {
            if (_wcsicmp(presets[i].label.c_str(), opts.currentPresetLabel.c_str()) == 0) {
                if (matchedIdx == presets.size() ||
                    store.IsFavorite(MakePresetKey(presets[i].category, presets[i].label))) {
                    matchedIdx = i;
                    if (store.IsFavorite(MakePresetKey(presets[i].category, presets[i].label)))
                        break;
                }
            }
        }
        if (matchedIdx < presets.size()) {
            const Entry& cur = presets[matchedIdx];
            outMap.currentPresetKey = MakePresetKey(cur.category, cur.label);
            outMap.currentIsFavorite = store.IsFavorite(outMap.currentPresetKey);
            const std::wstring escaped = EscapeMenuText(cur.label);
            const std::wstring toggleText = outMap.currentIsFavorite
                ? (L"Remove \"" + escaped + L"\" from Favorites")
                : (L"Add \"" + escaped + L"\" to Favorites");
            AppendMenuW(favMenu, MF_STRING, ID_FAV_TOGGLE_CUR, toggleText.c_str());
        }
    }

    // Group presets by category for both "Add to Favorites" and main category submenus.
    std::vector<std::wstring> cats;
    std::vector<std::vector<size_t> > catPresetIndices;
    for (size_t i = 0; i < presets.size(); ++i) {
        size_t c = 0;
        while (c < cats.size() && cats[c] != presets[i].category) ++c;
        if (c == cats.size()) {
            cats.push_back(presets[i].category);
            catPresetIndices.emplace_back();
        }
        catPresetIndices[c].push_back(i);
    }

    std::vector<size_t> catOrd(cats.size());
    for (size_t c = 0; c < cats.size(); ++c) catOrd[c] = c;
    std::sort(catOrd.begin(), catOrd.end(), [&](size_t a, size_t b) {
        return _wcsicmp(cats[a].c_str(), cats[b].c_str()) < 0;
    });

    // "Add to Favorites" popup grouped by category (strictly idempotent add-only).
    HMENU addMenu = CreatePopupMenu();
    bool anyAddCat = false;
    for (size_t c : catOrd) {
        std::vector<size_t> items = catPresetIndices[c];
        std::sort(items.begin(), items.end(), [&](size_t a, size_t b) {
            const int cmp = _wcsicmp(presets[a].label.c_str(), presets[b].label.c_str());
            return cmp != 0 ? cmp < 0 : a < b;
        });
        HMENU catAddSub = CreatePopupMenu();
        bool anyItem = false;
        for (size_t presetIdx : items) {
            if (presetIdx >= (size_t)FAV_ADD_MAX) continue;
            const Entry& e = presets[presetIdx];
            const bool alreadyFav = store.IsFavorite(MakePresetKey(e.category, e.label));
            const UINT flags = MF_STRING | (alreadyFav ? (MF_CHECKED | MF_GRAYED) : 0);
            AppendMenuW(catAddSub, flags, (UINT_PTR)(ID_FAV_ADD0 + (int)presetIdx),
                        EscapeMenuText(e.label).c_str());
            anyItem = true;
        }
        if (anyItem) {
            AppendMenuW(addMenu, MF_POPUP, (UINT_PTR)catAddSub, EscapeMenuText(cats[c]).c_str());
            anyAddCat = true;
        } else {
            DestroyMenu(catAddSub);
        }
    }
    if (!anyAddCat)
        AppendMenuW(addMenu, MF_STRING | MF_GRAYED, 0, L"(empty)");
    AppendMenuW(favMenu, MF_POPUP, (UINT_PTR)addMenu, L"Add to Favorites");

    // "Remove from Favorites" popup.
    HMENU remMenu = CreatePopupMenu();
    if (favIdx.empty()) {
        AppendMenuW(remMenu, MF_STRING | MF_GRAYED, 0, L"(empty)");
    } else {
        const size_t limit = favIdx.size() < (size_t)FAV_REM_MAX ? favIdx.size() : (size_t)FAV_REM_MAX;
        outMap.remPresetIndices.reserve(limit);
        for (size_t k = 0; k < limit; ++k) {
            outMap.remPresetIndices.push_back(favIdx[k]);
            AppendMenuW(remMenu, MF_STRING, (UINT_PTR)(ID_FAV_REM0 + (int)k),
                        EscapeMenuText(favDisplayLabel(k)).c_str());
        }
    }
    AppendMenuW(favMenu, MF_POPUP, (UINT_PTR)remMenu, L"Remove from Favorites");

    AppendMenuW(favMenu, MF_STRING, ID_FAV_MANAGE, L"Manage Favorites...");

    AppendMenuW(root, MF_POPUP, (UINT_PTR)favMenu, L"Favorites");

    // 3. Position 1: Separator between Favorites and preset categories.
    AppendMenuW(root, MF_SEPARATOR, 0, NULL);

    // 4. Positions 2+: Category submenus (+ optional ADSR envelope styles), sorted alphabetically.
    std::vector<std::wstring> allCatNames;
    std::vector<HMENU> allCatMenus;
    const size_t maxCatPresetIdx = opts.idPresetMenu0 < ID_FAV_MANAGE
        ? (size_t)(ID_FAV_MANAGE - opts.idPresetMenu0) : 0;

    for (size_t c = 0; c < cats.size(); ++c) {
        std::vector<size_t> items = catPresetIndices[c];
        std::sort(items.begin(), items.end(), [&](size_t a, size_t b) {
            const int cmp = _wcsicmp(presets[a].label.c_str(), presets[b].label.c_str());
            return cmp != 0 ? cmp < 0 : a < b;
        });
        HMENU sub = CreatePopupMenu();
        for (size_t presetIdx : items) {
            if (presetIdx >= maxCatPresetIdx) continue;
            AppendMenuW(sub, MF_STRING, (UINT_PTR)(opts.idPresetMenu0 + (int)presetIdx),
                        EscapeMenuText(presets[presetIdx].label).c_str());
        }
        allCatNames.push_back(cats[c]);
        allCatMenus.push_back(sub);
    }

    if (opts.includeAdsrSubmenu) {
        HMENU adsr = CreatePopupMenu();
        std::vector<PresetsMenuAdsrItem> styles = opts.adsrStyles;
        std::sort(styles.begin(), styles.end(), [](const PresetsMenuAdsrItem& a, const PresetsMenuAdsrItem& b) {
            return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
        });
        for (const PresetsMenuAdsrItem& st : styles) {
            AppendMenuW(adsr, MF_STRING, (UINT_PTR)(opts.idAdsr0 + st.styleIndex),
                        EscapeMenuText(st.name).c_str());
        }
        allCatNames.push_back(L"ADSR envelope styles (added to the chain)");
        allCatMenus.push_back(adsr);
    }

    std::vector<size_t> allOrd(allCatNames.size());
    for (size_t c = 0; c < allCatNames.size(); ++c) allOrd[c] = c;
    std::sort(allOrd.begin(), allOrd.end(), [&](size_t a, size_t b) {
        return _wcsicmp(allCatNames[a].c_str(), allCatNames[b].c_str()) < 0;
    });

    for (size_t c : allOrd) {
        const std::wstring& cat = allCatNames[c];
        const std::wstring title = (cat == L"Tuning")
            ? L"Tuning (added to the chain)"
            : (cat == L"Synth compatibility" ? L"Synth compatibility (added to the chain)" : cat);
        AppendMenuW(root, MF_POPUP, (UINT_PTR)allCatMenus[c], EscapeMenuText(title).c_str());
    }

    if (opts.includeLearnAndBrowse) {
        AppendMenuW(root, MF_SEPARATOR, 0, NULL);
        AppendMenuW(root, MF_STRING, (UINT_PTR)opts.idPresetLearn, L"Learn preset from human MIDI...");
        AppendMenuW(root, MF_STRING, (UINT_PTR)opts.idPresetBrowse, L"Open preset file...");
    }

    return root;
}
