#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>

#include "../platform.h"

#include <cstdio>
#include <cstdlib>

struct PlatformWindow {
    HWND hwnd;
    HDC hdc;
    HGLRC glContext;
    bool shouldClose;
    int width;
    int height;
    InputState input;
    bool shiftHeld;
};

static LRESULT CALLBACK platform_window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    PlatformWindow* pw = (PlatformWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    if (!pw) {
        if (msg == WM_CREATE) {
            CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
            SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return 0;
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    switch (msg) {
        case WM_CLOSE:
            pw->shouldClose = true;
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_SIZE: {
            int w = (int)LOWORD(lParam);
            int h = (int)HIWORD(lParam);
            if (w > 0 && h > 0) {
                pw->width = w;
                pw->height = h;
            }
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEMOVE:
            pw->input.mouseX = (float)(short)LOWORD(lParam);
            pw->input.mouseY = (float)(short)HIWORD(lParam);
            return 0;
        case WM_LBUTTONDOWN:
            pw->input.mouseX = (float)(short)LOWORD(lParam);
            pw->input.mouseY = (float)(short)HIWORD(lParam);
            pw->input.firePressed = true;
            pw->input.fireHeld = true;
            SetCapture(hwnd);
            return 0;
        case WM_LBUTTONUP:
            pw->input.fireHeld = false;
            ReleaseCapture();
            return 0;
        case WM_KILLFOCUS:
            pw->input.moveLeft = false;
            pw->input.moveRight = false;
            pw->input.jump = false;
            pw->input.fireHeld = false;
            pw->shiftHeld = false;
            return 0;
        case WM_KEYDOWN:
        case WM_KEYUP: {
            bool isPressed = (msg == WM_KEYDOWN);
            bool isRepeat = isPressed && ((lParam & (1 << 30)) != 0);

            switch (wParam) {
                case 'A':
                case VK_LEFT:
                    pw->input.moveLeft = isPressed;
                    break;
                case 'D':
                case VK_RIGHT:
                    pw->input.moveRight = isPressed;
                    break;
                case VK_SPACE:
                    if (isPressed && !pw->input.jump && !isRepeat) {
                        pw->input.jumpPressed = true;
                    }
                    pw->input.jump = isPressed;
                    break;
                case 'E':
                    if (isPressed && !isRepeat) pw->input.weaponCyclePressed = true;
                    break;
                case 'Q':
                    if (isPressed && !isRepeat) pw->input.upgradeCyclePressed = true;
                    break;
                case 'G':
                    if (isPressed && !isRepeat) pw->input.abilityPressed = true;
                    break;
                case VK_SHIFT:
                case VK_LSHIFT:
                case VK_RSHIFT:
                    if (isPressed && !isRepeat && !pw->shiftHeld) pw->input.rollPressed = true;
                    pw->shiftHeld = isPressed;
                    break;
                case 'P':
                case VK_ESCAPE:
                    if (isPressed && !isRepeat) pw->input.pausePressed = true;
                    break;
                case 'R':
                    if (isPressed && !isRepeat) pw->input.restartPressed = true;
                    break;
                case '1': case VK_NUMPAD1:
                    if (isPressed && !isRepeat) pw->input.numberPressed = 1;
                    break;
                case '2': case VK_NUMPAD2:
                    if (isPressed && !isRepeat) pw->input.numberPressed = 2;
                    break;
                case '3': case VK_NUMPAD3:
                    if (isPressed && !isRepeat) pw->input.numberPressed = 3;
                    break;
                case '4': case VK_NUMPAD4:
                    if (isPressed && !isRepeat) pw->input.numberPressed = 4;
                    break;
                case '5': case VK_NUMPAD5:
                    if (isPressed && !isRepeat) pw->input.numberPressed = 5;
                    break;
                case '6': case VK_NUMPAD6:
                    if (isPressed && !isRepeat) pw->input.numberPressed = 6;
                    break;
                case '7': case VK_NUMPAD7:
                    if (isPressed && !isRepeat) pw->input.numberPressed = 7;
                    break;
                default:
                    break;
            }
            return 0;
        }
        default:
            break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

PlatformWindow* platform_create_window(const char* title, int width, int height) {
    PlatformWindow* pw = new PlatformWindow();
    pw->shouldClose = false;
    pw->width = width;
    pw->height = height;
    pw->input = {};
    pw->shiftHeld = false;
    pw->glContext = nullptr;

    HINSTANCE instance = GetModuleHandle(nullptr);

    static bool classRegistered = false;
    static const char* className = "PrintfallWindowClass";
    if (!classRegistered) {
        WNDCLASSA wc = {};
        wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = platform_window_proc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = className;
        if (!RegisterClassA(&wc)) {
            fprintf(stderr, "Failed to register window class\n");
        }
        classRegistered = true;
    }

    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT rect = { 0, 0, width, height };
    AdjustWindowRect(&rect, style, FALSE);
    int outerW = rect.right - rect.left;
    int outerH = rect.bottom - rect.top;

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    if (outerH > screenH - 48) outerH = screenH - 48;
    if (outerW > screenW) outerW = screenW;
    int posX = (screenW - outerW) / 2;
    int posY = (screenH - outerH) / 2;
    if (posX < 0) posX = 0;
    if (posY < 0) posY = 0;

    pw->hwnd = CreateWindowExA(
        0, className, title, style,
        posX, posY, outerW, outerH,
        nullptr, nullptr, instance, pw);
    if (!pw->hwnd) {
        fprintf(stderr, "Failed to create window\n");
        delete pw;
        exit(1);
    }

    pw->hdc = GetDC(pw->hwnd);

    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.iLayerType = PFD_MAIN_PLANE;

    int pixelFormat = ChoosePixelFormat(pw->hdc, &pfd);
    if (pixelFormat == 0) {
        fprintf(stderr, "No appropriate pixel format found\n");
        exit(1);
    }
    SetPixelFormat(pw->hdc, pixelFormat, &pfd);

    pw->glContext = wglCreateContext(pw->hdc);
    if (!pw->glContext) {
        fprintf(stderr, "Failed to create OpenGL context\n");
        exit(1);
    }
    wglMakeCurrent(pw->hdc, pw->glContext);

    RECT clientRect;
    GetClientRect(pw->hwnd, &clientRect);
    pw->width = clientRect.right - clientRect.left;
    pw->height = clientRect.bottom - clientRect.top;

    ShowWindow(pw->hwnd, SW_SHOW);
    UpdateWindow(pw->hwnd);

    return pw;
}

void platform_destroy_window(PlatformWindow* pw) {
    if (!pw) return;
    if (pw->glContext) {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(pw->glContext);
    }
    if (pw->hdc && pw->hwnd) ReleaseDC(pw->hwnd, pw->hdc);
    if (pw->hwnd) DestroyWindow(pw->hwnd);
    delete pw;
}

bool platform_pump_events(PlatformWindow* pw) {
    pw->input.jumpPressed = false;
    pw->input.firePressed = false;
    pw->input.weaponCyclePressed = false;
    pw->input.upgradeCyclePressed = false;
    pw->input.abilityPressed = false;
    pw->input.rollPressed = false;
    pw->input.pausePressed = false;
    pw->input.restartPressed = false;
    pw->input.numberPressed = 0;

    MSG msg;
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            pw->shouldClose = true;
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return !pw->shouldClose;
}

void platform_swap_buffers(PlatformWindow* pw) {
    SwapBuffers(pw->hdc);
}

void platform_get_window_size(PlatformWindow* pw, int* outWidth, int* outHeight) {
    *outWidth = pw->width;
    *outHeight = pw->height;
}

const InputState& platform_get_input(PlatformWindow* pw) {
    return pw->input;
}

double platform_get_time_seconds() {
    static LARGE_INTEGER frequency;
    static bool initialized = false;
    if (!initialized) {
        QueryPerformanceFrequency(&frequency);
        initialized = true;
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)frequency.QuadPart;
}
