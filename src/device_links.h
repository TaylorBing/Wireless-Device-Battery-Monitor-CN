#pragma once
#include <map>
#include <string>
#include <vector>
#include "devices.h"

// User-confirmed links between cable and receiver entries. Shared receiver IDs are not
// globally assigned to one model; settings are local to this user's installation.
using DeviceLinks = std::map<std::wstring, std::wstring>;
DeviceLinks LoadDeviceLinks();
std::wstring LinkedDeviceKey(const std::wstring& key, const DeviceLinks& links);
void MergeLinkedDevices(std::vector<DeviceStatus>& devices, const DeviceLinks& links);
