#include "InputInjector.h"
#include <unordered_map>

InputInjector::InputInjector() {
    // Get actual screen size
    screenW_ = GetSystemMetrics(SM_CXSCREEN);
    screenH_ = GetSystemMetrics(SM_CYSCREEN);
}

void InputInjector::setScreenSize(int width, int height) {
    screenW_ = width;
    screenH_ = height;
}

void InputInjector::sendMouseEvent(DWORD flags, int x, int y, DWORD data) {
    INPUT inp{};
    inp.type = INPUT_MOUSE;
    inp.mi.dwFlags = flags;
    inp.mi.mouseData = data;
    if (flags & MOUSEEVENTF_ABSOLUTE) {
        // Scale to 0-65535
        inp.mi.dx = (LONG)((x * 65535L) / (screenW_ - 1));
        inp.mi.dy = (LONG)((y * 65535L) / (screenH_ - 1));
    }
    SendInput(1, &inp, sizeof(INPUT));
}

void InputInjector::mouseMove(int x, int y) {
    sendMouseEvent(MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE, x, y);
}

void InputInjector::mousePressed(int mask) {
    if (mask & 1024) sendMouseEvent(MOUSEEVENTF_LEFTDOWN);
    if (mask & 2048) sendMouseEvent(MOUSEEVENTF_MIDDLEDOWN);
    if (mask & 4096) sendMouseEvent(MOUSEEVENTF_RIGHTDOWN);
}

void InputInjector::mouseReleased(int mask) {
    if (mask & 1024) sendMouseEvent(MOUSEEVENTF_LEFTUP);
    if (mask & 2048) sendMouseEvent(MOUSEEVENTF_MIDDLEUP);
    if (mask & 4096) sendMouseEvent(MOUSEEVENTF_RIGHTUP);
}

void InputInjector::mouseWheel(int javaDelta) {
    // Java positive = scroll down; Win32 WHEEL_DELTA positive = up
    DWORD data = (DWORD)(LONG)(-javaDelta * WHEEL_DELTA);
    sendMouseEvent(MOUSEEVENTF_WHEEL, 0, 0, data);
}

void InputInjector::sendKeyEvent(WORD vk, bool keyUp) {
    INPUT inp{};
    inp.type = INPUT_KEYBOARD;
    inp.ki.wVk = vk;
    inp.ki.dwFlags = keyUp ? KEYEVENTF_KEYUP : 0;
    SendInput(1, &inp, sizeof(INPUT));
}
void InputInjector::keyPressed(int javaVk) {
    sendKeyEvent(javaVkToWin32(javaVk), false);
}

void InputInjector::keyReleased(int javaVk) {
    sendKeyEvent(javaVkToWin32(javaVk), true);
}

// Java VK -> Win32 VK mapping table
// Java uses java.awt.event.KeyEvent VK_ constants.
// Most values match Win32 directly; exceptions listed here.
WORD InputInjector::javaVkToWin32(int javaVk) {
    static const std::unordered_map<int, WORD> table = {
        // Java VK_ENTER = 10, Win32 VK_RETURN = 0x0D
        {10,  VK_RETURN},
        // Java VK_BACK_SPACE = 8
        {8,   VK_BACK},
        // Java VK_TAB = 9
        {9,   VK_TAB},
        // Java VK_ESCAPE = 27
        {27,  VK_ESCAPE},
        // Java VK_DELETE = 127, Win32 VK_DELETE = 0x2E
        {127, VK_DELETE},
        // Java VK_SPACE = 32
        {32,  VK_SPACE},
        // Function keys: Java VK_F1=112 ... VK_F12=123
        {112, VK_F1},  {113, VK_F2},  {114, VK_F3},  {115, VK_F4},
        {116, VK_F5},  {117, VK_F6},  {118, VK_F7},  {119, VK_F8},
        {120, VK_F9},  {121, VK_F10}, {122, VK_F11}, {123, VK_F12},
        // Navigation
        {36,  VK_HOME},   {35,  VK_END},
        {33,  VK_PRIOR},  {34,  VK_NEXT},  // PAGE_UP / PAGE_DOWN
        {37,  VK_LEFT},   {39,  VK_RIGHT},
        {38,  VK_UP},     {40,  VK_DOWN},
        {45,  VK_INSERT},
        // Modifiers
        {16,  VK_SHIFT},  {17,  VK_CONTROL}, {18,  VK_MENU},
        // Windows key: Java VK_WINDOWS = 524
        {524, VK_LWIN},
        // Numpad
        {96,  VK_NUMPAD0}, {97,  VK_NUMPAD1}, {98,  VK_NUMPAD2},
        {99,  VK_NUMPAD3}, {100, VK_NUMPAD4}, {101, VK_NUMPAD5},
        {102, VK_NUMPAD6}, {103, VK_NUMPAD7}, {104, VK_NUMPAD8},
        {105, VK_NUMPAD9},
        {110, VK_DECIMAL}, {107, VK_ADD},     {109, VK_SUBTRACT},
        {106, VK_MULTIPLY},{111, VK_DIVIDE},
        // Printscreen, Scroll Lock, Pause
        {154, VK_SNAPSHOT}, {145, VK_SCROLL}, {19, VK_PAUSE},
        // Caps Lock, Num Lock
        {20,  VK_CAPITAL}, {144, VK_NUMLOCK},
    };

    auto it = table.find(javaVk);
    if (it != table.end()) return it->second;

    // For ASCII range (letters/digits/symbols), Java VK == Win32 VK
    if (javaVk >= 0x20 && javaVk <= 0x7E)
        return (WORD)javaVk;

    return (WORD)javaVk;
}

