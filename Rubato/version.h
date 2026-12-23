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
// version.h - Application version and compile-time build stamp.
#pragma once

#define RUBATO_W2(x) L##x
#define RUBATO_W(x)  RUBATO_W2(x)

// Rubato version
constexpr const wchar_t* APP_VERSION      = L"2.0.0";
constexpr const wchar_t* APP_BUILD_DATE   = RUBATO_W(__DATE__);
constexpr const wchar_t* APP_BUILD_TIME   = RUBATO_W(__TIME__);
constexpr const wchar_t* APP_VERSION_FULL = L"2.0.0 (Build " RUBATO_W(__DATE__) L" " RUBATO_W(__TIME__) L")";

// Feature flags for next version (uncomment to enable)
// #define RUBATO_ENABLE_NEXT_ETHNIC_PRESETS