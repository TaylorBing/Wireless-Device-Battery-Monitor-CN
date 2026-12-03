#pragma once
#include <windows.h>
#include "brands.h"

namespace appearance {
enum class ColorMode { Inherit, Brand, System, Custom };
struct Options {
    int kind = -1;  // -1: use the driver's classification
    ColorMode mode = ColorMode::Inherit;
    COLORREF color = RGB(0, 120, 215);
};
struct Color {
    bool accented;
    BrandColor rgb;
};
struct Preset { const wchar_t* name; COLORREF color; };
constexpr const wchar_t* SettingsPath = L"Software\\WirelessBattery\\DeviceAppearance";
const Preset* Presets(int& count);
Options Load(const std::wstring& key, const wchar_t* path = SettingsPath);
bool Save(const std::wstring& key, const Options& options, const wchar_t* path = SettingsPath);
DeviceKind Kind(const DeviceStatus& device, const Options& options);
Color ResolveColor(const DeviceStatus& device, const Options& options, bool globalBrandColors, bool light);
// Command offsets fit in one device's block; the first three remain show/move left/move right.
constexpr UINT KindFirst = 8, KindCount = 7;  // automatic, then the six DeviceKind values
constexpr UINT ColorFirst = 16, CustomColor = 19, PresetFirst = 24, CommandStride = 64;
// Applies a type / preset / mode command. CustomColor is handled by the native colour picker.
bool ApplyCommand(Options& options, UINT command);
void AppendMenus(HMENU deviceMenu, UINT base, const Options& options);
}  // namespace appearance
