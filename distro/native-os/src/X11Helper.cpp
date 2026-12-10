#include "X11Helper.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>

namespace chapri {

void setX11WindowType(std::uintptr_t winId, WmWindowType type) {
    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) return;

    Atom wmType = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    const char* atomName = "_NET_WM_WINDOW_TYPE_NORMAL";
    if (type == WmWindowType::Desktop) atomName = "_NET_WM_WINDOW_TYPE_DESKTOP";
    if (type == WmWindowType::Dock) atomName = "_NET_WM_WINDOW_TYPE_DOCK";

    Atom targetAtom = XInternAtom(dpy, atomName, False);
    XChangeProperty(
        dpy,
        static_cast<Window>(winId),
        wmType,
        XA_ATOM,
        32,
        PropModeReplace,
        reinterpret_cast<unsigned char*>(&targetAtom),
        1
    );

    if (type == WmWindowType::Desktop || type == WmWindowType::Dock) {
        Atom sticky = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
        unsigned long allDesktops = 0xFFFFFFFFUL;
        XChangeProperty(
            dpy,
            static_cast<Window>(winId),
            sticky,
            XA_CARDINAL,
            32,
            PropModeReplace,
            reinterpret_cast<unsigned char*>(&allDesktops),
            1
        );
    }

    XFlush(dpy);
    XCloseDisplay(dpy);
}

void setX11DockStrut(std::uintptr_t winId, int topPx, int bottomPx) {
    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) return;

    Atom strut = XInternAtom(dpy, "_NET_WM_STRUT", False);
    unsigned long values[4] = {
        0,
        0,
        static_cast<unsigned long>(topPx > 0 ? topPx : 0),
        static_cast<unsigned long>(bottomPx > 0 ? bottomPx : 0)
    };
    XChangeProperty(
        dpy,
        static_cast<Window>(winId),
        strut,
        XA_CARDINAL,
        32,
        PropModeReplace,
        reinterpret_cast<unsigned char*>(values),
        4
    );

    XFlush(dpy);
    XCloseDisplay(dpy);
}

} // namespace chapri
