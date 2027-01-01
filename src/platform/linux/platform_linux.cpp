#include "../platform.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <GL/glx.h>
#include <ctime>
#include <cstdio>
#include <cstdlib>

struct PlatformWindow {
    Display* display;
    Window window;
    GLXContext glContext;
    Atom wmDeleteMessage;
    bool shouldClose;
    int width;
    int height;
    InputState input;
    bool shiftHeld;
};

PlatformWindow* platform_create_window(const char* title, int width, int height) {
    PlatformWindow* pw = new PlatformWindow();
    pw->shouldClose = false;
    pw->width = width;
    pw->height = height;
    pw->input = {};
    pw->shiftHeld = false;

    pw->display = XOpenDisplay(nullptr);
    if (!pw->display) {
        fprintf(stderr, "Failed to open X display\n");
        exit(1);
    }

    int screen = DefaultScreen(pw->display);

    static int visualAttribs[] = {
        GLX_RGBA,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER,
        None
    };

    XVisualInfo* visualInfo = glXChooseVisual(pw->display, screen, visualAttribs);
    if (!visualInfo) {
        fprintf(stderr, "No appropriate visual found\n");
        exit(1);
    }

    Window root = RootWindow(pw->display, screen);
    Colormap colormap = XCreateColormap(pw->display, root, visualInfo->visual, AllocNone);

    XSetWindowAttributes windowAttribs;
    windowAttribs.colormap = colormap;
    windowAttribs.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | StructureNotifyMask |
                                PointerMotionMask | ButtonPressMask | ButtonReleaseMask;

    pw->window = XCreateWindow(
        pw->display, root,
        0, 0, width, height,
        0, visualInfo->depth, InputOutput, visualInfo->visual,
        CWColormap | CWEventMask, &windowAttribs
    );

    XStoreName(pw->display, pw->window, title);

    pw->wmDeleteMessage = XInternAtom(pw->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(pw->display, pw->window, &pw->wmDeleteMessage, 1);

    XMapWindow(pw->display, pw->window);

    pw->glContext = glXCreateContext(pw->display, visualInfo, nullptr, GL_TRUE);
    glXMakeCurrent(pw->display, pw->window, pw->glContext);

    XFree(visualInfo);

    return pw;
}

void platform_destroy_window(PlatformWindow* pw) {
    if (!pw) return;
    glXMakeCurrent(pw->display, None, nullptr);
    glXDestroyContext(pw->display, pw->glContext);
    XDestroyWindow(pw->display, pw->window);
    XCloseDisplay(pw->display);
    delete pw;
}

bool platform_pump_events(PlatformWindow* pw) {
    // One-frame pulse flags are reset each call, then set below if the
    // corresponding event occurs during this frame's event pump.
    pw->input.jumpPressed = false;
    pw->input.firePressed = false;
    pw->input.weaponCyclePressed = false;
    pw->input.upgradeCyclePressed = false;
    pw->input.abilityPressed = false;
    pw->input.rollPressed = false;
    pw->input.pausePressed = false;
    pw->input.restartPressed = false;
    pw->input.numberPressed = 0;

    while (XPending(pw->display) > 0) {
        XEvent event;
        XNextEvent(pw->display, &event);

        switch (event.type) {
            case ClientMessage:
                if ((Atom)event.xclient.data.l[0] == pw->wmDeleteMessage) {
                    pw->shouldClose = true;
                }
                break;
            case ConfigureNotify:
                pw->width = event.xconfigure.width;
                pw->height = event.xconfigure.height;
                break;
            case KeyPress:
            case KeyRelease: {
                // Filter X11 key-repeat: a release immediately followed by a
                // press of the same key at the same timestamp is a repeat,
                // not an actual key-up.
                if (event.type == KeyRelease && XPending(pw->display) > 0) {
                    XEvent next;
                    XPeekEvent(pw->display, &next);
                    if (next.type == KeyPress &&
                        next.xkey.keycode == event.xkey.keycode &&
                        next.xkey.time == event.xkey.time) {
                        XNextEvent(pw->display, &next);
                        break;
                    }
                }

                bool isPressed = (event.type == KeyPress);
                KeySym keysym = XLookupKeysym(&event.xkey, 0);

                switch (keysym) {
                    case XK_a:
                    case XK_Left:
                        pw->input.moveLeft = isPressed;
                        break;
                    case XK_d:
                    case XK_Right:
                        pw->input.moveRight = isPressed;
                        break;
                    case XK_space:
                        if (isPressed && !pw->input.jump) {
                            pw->input.jumpPressed = true;
                        }
                        pw->input.jump = isPressed;
                        break;
                    case XK_e:
                        if (isPressed) {
                            pw->input.weaponCyclePressed = true;
                        }
                        break;
                    case XK_Shift_L:
                    case XK_Shift_R:
                        if (isPressed && !pw->shiftHeld) {
                            pw->input.rollPressed = true;
                        }
                        pw->shiftHeld = isPressed;
                        break;
                    case XK_q:
                        if (isPressed) {
                            pw->input.upgradeCyclePressed = true;
                        }
                        break;
                    case XK_g:
                        if (isPressed) {
                            pw->input.abilityPressed = true;
                        }
                        break;
                    case XK_p:
                    case XK_Escape:
                        if (isPressed) {
                            pw->input.pausePressed = true;
                        }
                        break;
                    case XK_r:
                        if (isPressed) {
                            pw->input.restartPressed = true;
                        }
                        break;
                    case XK_1:
                    case XK_2:
                    case XK_3:
                    case XK_4:
                    case XK_5:
                    case XK_6:
                    case XK_7:
                        if (isPressed) {
                            pw->input.numberPressed = (int)(keysym - XK_1) + 1;
                        }
                        break;
                    default:
                        break;
                }
                break;
            }
            case MotionNotify:
                pw->input.mouseX = (float)event.xmotion.x;
                pw->input.mouseY = (float)event.xmotion.y;
                break;
            case ButtonPress:
                if (event.xbutton.button == Button1) {
                    pw->input.firePressed = true;
                    pw->input.fireHeld = true;
                }
                break;
            case ButtonRelease:
                if (event.xbutton.button == Button1) {
                    pw->input.fireHeld = false;
                }
                break;
            default:
                break;
        }
    }

    return !pw->shouldClose;
}

void platform_swap_buffers(PlatformWindow* pw) {
    glXSwapBuffers(pw->display, pw->window);
}

void platform_get_window_size(PlatformWindow* pw, int* outWidth, int* outHeight) {
    *outWidth = pw->width;
    *outHeight = pw->height;
}

const InputState& platform_get_input(PlatformWindow* pw) {
    return pw->input;
}

double platform_get_time_seconds() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}
