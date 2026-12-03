// Regression cases for a receiver whose cached online bit still says offline after mouse movement.
#include "../src/drivers/drivers.h"
#include "../src/mouse_wake.h"
#include <cassert>
#include <cstdio>
#include <map>

namespace {
std::map<BYTE, std::vector<BYTE>> replies;
std::vector<BYTE> pending, commands;
std::vector<BYTE> Reply(BYTE command, BYTE value) {
    std::vector<BYTE> r(17, 0);
    r[0] = 8; r[1] = command; r[6] = value;
    if (command == 4) { r[8] = 0x0F; r[9] = 0x70; }
    unsigned sum = 0;
    for (int i = 0; i < 16; ++i) sum += r[i];
    r[16] = (BYTE)(0x55 - sum);
    return r;
}
PollContext Poll(bool input, std::map<BYTE, std::vector<BYTE>> script, USHORT pid = 0x11D9) {
    replies = std::move(script); pending.clear(); commands.clear();
    PollContext ctx;
    HidColl c;
    c.vid = 0x373B; c.pid = pid;
    c.caps.UsagePage = 0xFF02; c.caps.Usage = 2;
    c.caps.InputReportByteLength = c.caps.OutputReportByteLength = 17;
    ctx.colls.push_back(c);
    if (input) PollKysonaOnInput(ctx); else PollKysona(ctx);
    return ctx;
}
}
bool HidDev::Open(const HidColl& c) { c_ = c; h_ = (HANDLE)1; return true; }
void HidDev::Close() { h_ = INVALID_HANDLE_VALUE; }
void HidDev::Flush() { pending.clear(); }
bool HidDev::Write(const std::vector<BYTE>& data, int) {
    assert(data.size() == 17 && data[0] == 8);
    commands.push_back(data[1]);
    auto it = replies.find(data[1]);
    if (it != replies.end()) pending = it->second;
    return true;
}
int HidDev::Read(std::vector<BYTE>& out, int) {
    if (pending.empty()) return -1;
    out.swap(pending); pending.clear();
    return (int)out.size();
}
std::wstring HidProduct(const HidColl&) { return L"Wireless mouse 8k dongle-L"; }
std::wstring Hex4(USHORT value) { wchar_t s[8]; swprintf(s, 8, L"%04X", value); return s; }
DeviceKind KindFromCollections(const std::vector<HidColl>&, USHORT, USHORT) { return DeviceKind::Keyboard; }
const wchar_t* GWolvesModelName(USHORT) { return L"Test"; }
bool GWolvesIsCable(USHORT) { return false; }

int main() {
    assert(KnownWakeReceiver(0x373B, 0x11D9));
    assert(KnownWakeReceiver(0x373B, 0x11CF));
    assert(!KnownWakeReceiver(0x373B, 0x1234) && !KnownWakeReceiver(0x3554, 0xFA09));
    auto asleep = Poll(false, {{3, Reply(3, 1)}});
    assert(asleep.out.size() == 1 && asleep.out[0].asleep && asleep.out[0].percent == -1);
    auto waking = Poll(true, {{3, Reply(3, 0)}, {4, Reply(4, 50)}});
    assert(waking.out.size() == 1 && waking.out[0].connected && !waking.out[0].asleep);
    assert(waking.out[0].percent == 50 && waking.out[0].kind == DeviceKind::Mouse);
    assert((commands == std::vector<BYTE>{3, 4}));
    auto missed = Poll(true, {{3, Reply(3, 0)}});
    assert(missed.out.size() == 1 && !missed.out[0].asleep && missed.out[0].percent == -1);
    auto offline = Poll(false, {{3, Reply(3, 0)}, {4, Reply(4, 50)}});
    assert(offline.out.empty() && commands.size() == 1);  // don't promote cached battery on an idle/offline device
    auto wired = Poll(false, {{3, Reply(3, 1)}, {4, Reply(4, 80)}}, 0x11CF);
    assert(wired.out.size() == 1 && wired.out[0].kind == DeviceKind::Mouse && wired.out[0].via == L"USB cable");

    MouseWakeState mouse, otherMouse;
    DeviceStatus state; state.asleep = true; state.percent = -1;
    assert(mouse.Input(0, true));
    mouse.Apply(state, 0);
    assert(!state.asleep && state.percent == -1);  // no invented fresh battery reading
    assert(!mouse.Input(100, true));
    assert(!mouse.Input(1999, true));
    assert(mouse.Input(2000, true));
    assert(!mouse.Input(2100, false));  // fresh readings need no extra polling
    assert(mouse.Recent(5099) && !mouse.Recent(5100));
    state.asleep = true; otherMouse.Apply(state, 2200);
    assert(state.asleep);  // activity on this mouse doesn't wake a different device
    puts("PASS: wake battery retry, stale offline status, missing battery, idle offline, activity freshness and throttling");
}
