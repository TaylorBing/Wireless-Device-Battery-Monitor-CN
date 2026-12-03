// Exercises independent device overrides, persistence, fallbacks and the real Win32 menus.
#include "../src/appearance.h"
#include "../src/i18n.h"
#include <cassert>
#include <cstdio>
#include <set>

using namespace appearance;

static void Collect(HMENU menu, std::set<UINT>& ids) {
    for (int i = 0; i < GetMenuItemCount(menu); ++i) {
        if (HMENU sub = GetSubMenu(menu, i)) { Collect(sub, ids); continue; }
        UINT id = GetMenuItemID(menu, i);
        if (id && id != (UINT)-1) assert(ids.insert(id).second);
    }
}

int main() {
    std::wstring path = L"Software\\WirelessBattery-Tests\\Appearance-" + std::to_wstring(GetCurrentProcessId());
    DeviceStatus mouse, keyboard;
    mouse.key = L"kysona:373B:11D9"; mouse.name = L"Wireless mouse 8k dongle-L";
    mouse.kind = DeviceKind::Keyboard;  // reproduce the original composite-receiver misclassification
    keyboard.key = L"aula:3554:FA09"; keyboard.kind = DeviceKind::Keyboard;
    Options m = Load(mouse.key, path.c_str()), k = Load(keyboard.key, path.c_str());
    assert(Kind(mouse, m) == DeviceKind::Keyboard);
    assert(!ResolveColor(mouse, m, true, false).accented);  // unknown brand
    assert(ApplyCommand(m, KindFirst + 1 + (UINT)DeviceKind::Mouse));
    assert(ApplyCommand(m, PresetFirst));  // blue, independent of brand
    assert(ApplyCommand(k, PresetFirst + 6));  // purple for the keyboard
    assert(Save(mouse.key, m, path.c_str()) && Save(keyboard.key, k, path.c_str()));
    m = Load(mouse.key, path.c_str()); k = Load(keyboard.key, path.c_str());
    assert(Kind(mouse, m) == DeviceKind::Mouse && Kind(keyboard, k) == DeviceKind::Keyboard);
    assert(mouse.kind == DeviceKind::Keyboard);  // appearance does not rewrite driver data
    assert(m.color != k.color);
    for (bool global : {false, true}) for (bool light : {false, true}) {
        auto mc = ResolveColor(mouse, m, global, light), kc = ResolveColor(keyboard, k, global, light);
        assert(mc.accented && kc.accented && mc.rgb.b == 215 && kc.rgb.r == 155);
    }
    m.color = RGB(0, 0, 0);  // black is a valid custom colour, not an unset sentinel
    assert(Save(mouse.key, m, path.c_str()));
    m = Load(mouse.key, path.c_str());
    assert(ResolveColor(mouse, m, false, false).accented && m.color == 0);
    assert(Load(keyboard.key, path.c_str()).color == k.color);
    assert(ApplyCommand(m, KindFirst) && Kind(mouse, m) == mouse.kind);
    DeviceStatus branded = mouse; branded.key = L"logi:example";
    assert(ApplyCommand(m, ColorFirst + 1));
    assert(ResolveColor(branded, m, false, false).accented);
    assert(ApplyCommand(m, ColorFirst + 2));
    assert(!ResolveColor(branded, m, true, false).accented);
    assert(ApplyCommand(m, ColorFirst));
    assert(!ResolveColor(branded, m, false, false).accented);
    assert(ResolveColor(branded, m, true, false).accented);
    assert(!ApplyCommand(m, CommandStride - 1));
    assert(Save(mouse.key, m, path.c_str()));
    assert(Load(mouse.key, path.c_str()).kind == -1);
    assert(Load(mouse.key, path.c_str()).mode == ColorMode::Inherit);

    HKEY root = nullptr;
    assert(RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, KEY_SET_VALUE, &root) == ERROR_SUCCESS);
    DWORD invalid = 9999;
    assert(RegSetValueExW(root, (mouse.key + L"|Kind").c_str(), 0, REG_DWORD, (BYTE*)&invalid, sizeof(invalid)) == ERROR_SUCCESS);
    assert(RegSetValueExW(root, (mouse.key + L"|ColorMode").c_str(), 0, REG_DWORD, (BYTE*)&invalid, sizeof(invalid)) == ERROR_SUCCESS);
    RegCloseKey(root);
    assert(Load(mouse.key, path.c_str()).kind == -1);
    assert(Load(mouse.key, path.c_str()).mode == ColorMode::Inherit);

    i18n::Init();
    HMENU menu = CreatePopupMenu(), a = CreatePopupMenu(), b = CreatePopupMenu();
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)a, L"Mouse");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)b, L"Keyboard");
    AppendMenus(a, 1000, m); AppendMenus(b, 1000 + CommandStride, k);
    std::set<UINT> ids;
    Collect(menu, ids);
    assert(ids.count(1000 + CustomColor) && ids.count(1000 + CommandStride + CustomColor));
    assert(GetMenuState(GetSubMenu(a, 1), 1000 + KindFirst, MF_BYCOMMAND) & MF_CHECKED);
    assert(GetMenuState(GetSubMenu(b, 2), 1000 + CommandStride + PresetFirst + 6, MF_BYCOMMAND) & MF_CHECKED);
    HRSRC resource = FindResourceW(nullptr, L"LANGS", MAKEINTRESOURCEW(10));
    assert(resource);
    const char* text = (const char*)LockResource(LoadResource(nullptr, resource));
    assert(text && std::string(text, SizeofResource(nullptr, resource)).find(
        u8"Device type (icon) = 设备类型（图标）") != std::string::npos);
    DestroyMenu(menu);
    assert(RegDeleteTreeW(HKEY_CURRENT_USER, path.c_str()) == ERROR_SUCCESS);
    puts("PASS: per-device type/color, unknown brands, theme/global independence, persistence, reset, invalid data, native menu IDs and Chinese labels");
    return 0;
}
