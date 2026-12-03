#include "../src/device_links.h"
#include <cassert>
#include <cstdio>

int main() {
    const std::wstring radio = L"kysona:373B:11D9", cable = L"kysona:373B:11CF";
    DeviceLinks links{{cable, radio}};
    DeviceStatus wireless, usb, keyboard;
    wireless.key = radio; wireless.kind = DeviceKind::Mouse; wireless.percent = 50; wireless.via = L"2.4 GHz receiver";
    usb.key = cable; usb.kind = DeviceKind::Mouse; usb.percent = 80; usb.charging = true; usb.via = L"USB cable";
    keyboard.key = L"aula:3554:FA09"; keyboard.kind = DeviceKind::Keyboard; keyboard.percent = 100;
    std::vector<DeviceStatus> devices{wireless, keyboard, usb};
    MergeLinkedDevices(devices, links);
    assert(devices.size() == 2 && devices[0].key == radio && devices[0].percent == 80 && devices[0].charging);
    assert(devices[0].via == L"USB cable" && devices[1].key == keyboard.key);
    devices = {usb, wireless}; MergeLinkedDevices(devices, links);
    assert(devices.size() == 1 && devices[0].percent == 80);
    devices = {usb}; MergeLinkedDevices(devices, links);
    assert(devices[0].key == radio);  // same key, so the receiver's icon and colour settings are retained
    devices = {wireless}; MergeLinkedDevices(devices, links);
    assert(devices[0].percent == 50 && devices[0].via == wireless.via);
    devices = {usb, wireless}; MergeLinkedDevices(devices, {});
    assert(devices.size() == 2);  // no global pairing based on a shared receiver VID/PID
    usb.percent = -1; usb.asleep = true;
    devices = {usb, wireless}; MergeLinkedDevices(devices, links);
    assert(devices.size() == 1 && devices[0].percent == 50);  // prefer a fresh numeric reply over a missing cable sample
    assert(LinkedDeviceKey(cable, {{cable, radio}, {radio, cable}}) == cable);
    puts("PASS: linked cable/receiver merge, USB preference, fresh readings, independent devices, stable settings key and cycle fallback");
}
