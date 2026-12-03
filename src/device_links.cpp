#include "device_links.h"
#include <windows.h>
#include <set>

DeviceLinks LoadDeviceLinks() {
    DeviceLinks links;
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\WirelessBattery\\DeviceLinks", 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return links;
    for (DWORD index = 0; index < 64; ++index) {
        wchar_t source[1024]{}, target[1024]{};
        DWORD sourceChars = 1023, targetBytes = sizeof(target), type = 0;
        LONG result = RegEnumValueW(key, index, source, &sourceChars, nullptr, &type, (BYTE*)target, &targetBytes);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS || type != REG_SZ || targetBytes < sizeof(wchar_t)) continue;
        target[1023] = 0;
        if (source[0] && target[0]) links[source] = target;
    }
    RegCloseKey(key);
    return links;
}

std::wstring LinkedDeviceKey(const std::wstring& key, const DeviceLinks& links) {
    std::wstring current = key;
    std::set<std::wstring> seen;
    while (seen.insert(current).second) {
        auto next = links.find(current);
        if (next == links.end() || next->second.empty()) return current;
        current = next->second;
    }
    return key;  // Invalid cycles must not collapse unrelated devices.
}

void MergeLinkedDevices(std::vector<DeviceStatus>& devices, const DeviceLinks& links) {
    if (links.empty()) return;
    auto score = [](const DeviceStatus& s) {
        return (s.connected ? 8 : 0) + (s.percent >= 0 ? 4 : 0) + (!s.asleep ? 2 : 0) + (s.via == L"USB cable" ? 1 : 0);
    };
    std::vector<DeviceStatus> merged;
    std::map<std::wstring, size_t> positions;
    for (auto& device : devices) {
        device.key = LinkedDeviceKey(device.key, links);
        auto found = positions.find(device.key);
        if (found == positions.end()) {
            positions[device.key] = merged.size();
            merged.push_back(std::move(device));
        } else if (score(device) > score(merged[found->second])) {
            merged[found->second] = std::move(device);
        }
    }
    devices = std::move(merged);
}
