#include "appearance.h"
#include "i18n.h"
#include <cwchar>

namespace appearance {
namespace {
const Preset kPresets[] = {
    { L"Blue", RGB(0, 120, 215) }, { L"Cyan", RGB(0, 170, 190) },
    { L"Green", RGB(35, 170, 75) }, { L"Orange", RGB(235, 120, 20) },
    { L"Yellow", RGB(210, 170, 0) }, { L"Red", RGB(225, 55, 65) },
    { L"Purple", RGB(155, 95, 230) }, { L"Pink", RGB(225, 80, 155) },
    { L"Silver grey", RGB(145, 150, 160) },
};
bool Read(HKEY h, const wchar_t* name, DWORD& value) {
    DWORD size = sizeof(value);
    return RegGetValueW(h, nullptr, name, RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS;
}
}

const Preset* Presets(int& count) {
    count = (int)(sizeof(kPresets) / sizeof(kPresets[0]));
    return kPresets;
}

Options Load(const std::wstring& key, const wchar_t* path) {
    Options out;
    HKEY root = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, path, 0, KEY_QUERY_VALUE, &root) != ERROR_SUCCESS) return out;
    DWORD value = 0;
    if (Read(root, (key + L"|Kind").c_str(), value) && value <= (DWORD)DeviceKind::Phone) out.kind = (int)value;
    if (Read(root, (key + L"|ColorMode").c_str(), value) && value <= (DWORD)ColorMode::Custom)
        out.mode = (ColorMode)value;
    if (Read(root, (key + L"|Color").c_str(), value) && value <= 0xFFFFFF) out.color = value;
    RegCloseKey(root);
    return out;
}

bool Save(const std::wstring& key, const Options& options, const wchar_t* path) {
    if (options.kind < -1 || options.kind > (int)DeviceKind::Phone ||
        (unsigned)options.mode > (unsigned)ColorMode::Custom || options.color > 0xFFFFFF) return false;
    HKEY root = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &root, nullptr) != ERROR_SUCCESS)
        return false;
    DWORD kind = (DWORD)options.kind, mode = (DWORD)options.mode, color = options.color;
    auto write = [&](const wchar_t* suffix, DWORD value) {
        return RegSetValueExW(root, (key + suffix).c_str(), 0, REG_DWORD, (const BYTE*)&value, sizeof(value)) == ERROR_SUCCESS;
    };
    bool ok = write(L"|Kind", kind) && write(L"|ColorMode", mode) && write(L"|Color", color);
    RegCloseKey(root);
    return ok;
}

DeviceKind Kind(const DeviceStatus& device, const Options& options) {
    return options.kind >= 0 && options.kind <= (int)DeviceKind::Phone ? (DeviceKind)options.kind : device.kind;
}

Color ResolveColor(const DeviceStatus& device, const Options& options, bool globalBrandColors, bool light) {
    if (options.mode == ColorMode::Custom)
        return { true, { GetRValue(options.color), GetGValue(options.color), GetBValue(options.color) } };
    bool branded = options.mode == ColorMode::Brand || (options.mode == ColorMode::Inherit && globalBrandColors);
    Accent accent = branded ? BrandOf(device) : Accent::None;
    return { accent != Accent::None, AccentColor(accent, light) };
}

bool ApplyCommand(Options& options, UINT command) {
    if (command >= KindFirst && command < KindFirst + KindCount) {
        options.kind = (int)(command - KindFirst) - 1;
        return true;
    }
    if (command >= ColorFirst && command < CustomColor) {
        options.mode = (ColorMode)(command - ColorFirst);
        return true;
    }
    int count = 0;
    const Preset* presets = Presets(count);
    if (command >= PresetFirst && command < PresetFirst + (UINT)count) {
        options.mode = ColorMode::Custom;
        options.color = presets[command - PresetFirst].color;
        return true;
    }
    return false;
}

void AppendMenus(HMENU deviceMenu, UINT base, const Options& options) {
    HMENU kinds = CreatePopupMenu(), colors = CreatePopupMenu();
    const wchar_t* kindNames[] = { L"Automatic detection", L"other", L"mouse", L"headset", L"keyboard", L"controller", L"Phone" };
    for (UINT i = 0; i < KindCount; ++i)
        AppendMenuW(kinds, MF_STRING, base + KindFirst + i, T(kindNames[i]));
    CheckMenuRadioItem(kinds, base + KindFirst, base + KindFirst + KindCount - 1,
                       base + KindFirst + options.kind + 1, MF_BYCOMMAND);
    const wchar_t* colorNames[] = { L"Follow global color setting", L"Automatic brand color", L"System monochrome" };
    for (UINT i = 0; i < 3; ++i) AppendMenuW(colors, MF_STRING, base + ColorFirst + i, T(colorNames[i]));
    AppendMenuW(colors, MF_SEPARATOR, 0, nullptr);
    int count = 0;
    const Preset* presets = Presets(count);
    UINT checked = base + ColorFirst + (UINT)options.mode;
    for (int i = 0; i < count; ++i) {
        AppendMenuW(colors, MF_STRING, base + PresetFirst + i, T(presets[i].name));
        if (options.mode == ColorMode::Custom && options.color == presets[i].color) checked = base + PresetFirst + i;
    }
    AppendMenuW(colors, MF_SEPARATOR, 0, nullptr);
    std::wstring custom = T(L"Custom color...");
    if (options.mode == ColorMode::Custom) {
        wchar_t hex[16];
        std::swprintf(hex, sizeof(hex) / sizeof(hex[0]), L"  #%02X%02X%02X", GetRValue(options.color), GetGValue(options.color), GetBValue(options.color));
        custom += hex;
    }
    AppendMenuW(colors, MF_STRING, base + CustomColor, custom.c_str());
    CheckMenuRadioItem(colors, base + ColorFirst, base + PresetFirst + count - 1, checked, MF_BYCOMMAND);
    AppendMenuW(deviceMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(deviceMenu, MF_POPUP, (UINT_PTR)kinds, T(L"Device type (icon)"));
    AppendMenuW(deviceMenu, MF_POPUP, (UINT_PTR)colors, T(L"Device color"));
}
}  // namespace appearance
