// version.h - Application version and compile-time build stamp.
#pragma once

#define RUBATO_W2(x) L##x
#define RUBATO_W(x)  RUBATO_W2(x)

// Change to L"1.8.0" in your v1.8.0 branch
constexpr const wchar_t* APP_VERSION      = L"1.7.0";
constexpr const wchar_t* APP_BUILD_DATE   = RUBATO_W(__DATE__);
constexpr const wchar_t* APP_BUILD_TIME   = RUBATO_W(__TIME__);
constexpr const wchar_t* APP_VERSION_FULL = L"1.7.0 (Build " RUBATO_W(__DATE__) L" " RUBATO_W(__TIME__) L")";