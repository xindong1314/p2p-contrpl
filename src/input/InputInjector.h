#pragma once
#include <cstdint>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

// Injects mouse and keyboard input via SendInput.
// Coordinates are in screen pixels; internally scaled to 0-65535 for MOUSEEVENTF_ABSOLUTE.
class InputInjector {
public:
    InputInjector();

    // Set the screen resolution (needed for absolute mouse scaling)
    void setScreenSize(int width, int height);

    // Mouse move (absolute screen coords)
    void mouseMove(int x, int y);

    // Mouse button press/release using Java button mask:
    //   BUTTON1=1024 (left), BUTTON2=2048 (middle), BUTTON3=4096 (right)
    void mousePressed(int mask);
    void mouseReleased(int mask);

    // Mouse wheel: Java positive=down, Win32 negative=down
    void mouseWheel(int javaDelta);

    // Key press/release using Java VK codes
    void keyPressed(int javaVk);
    void keyReleased(int javaVk);

private:
    int screenW_ = 1920;
    int screenH_ = 1080;

    // Convert Java VK to Win32 VK
    static WORD javaVkToWin32(int javaVk);

    void sendMouseEvent(DWORD flags, int x = 0, int y = 0, DWORD data = 0);
    void sendKeyEvent(WORD vk, bool keyUp);
};
