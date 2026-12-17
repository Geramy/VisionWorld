#include <VWDesktop/Window/DesktopWindow.hpp>

#ifdef _WIN32
#include <windows.h>
#elif defined(VW_DESKTOP_HAS_X11)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#endif

#include <vector>

namespace vw::desktop {

#ifdef _WIN32

struct DesktopWindow::Impl {
    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    int width = 0;
    int height = 0;
    bool open = false;
    bool dragging = false;
    int last_x = 0;
    int last_y = 0;
    float yaw_delta = 0.0F;
    float pitch_delta = 0.0F;
    std::vector<std::uint32_t> bgra;

    static LRESULT CALLBACK wnd_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
        auto* self = reinterpret_cast<Impl*>(GetWindowLongPtrA(w, GWLP_USERDATA));
        if (msg == WM_CLOSE || msg == WM_DESTROY) {
            if (self) { self->open = false; }
            PostQuitMessage(0);
            return 0;
        }
        if (msg == WM_RBUTTONDOWN && self) {
            self->dragging = true;
            self->last_x = static_cast<short>(LOWORD(lp));
            self->last_y = static_cast<short>(HIWORD(lp));
            SetCapture(w);
        } else if (msg == WM_RBUTTONUP && self) {
            self->dragging = false;
            ReleaseCapture();
        } else if (msg == WM_MOUSEMOVE && self && self->dragging) {
            const int x = static_cast<short>(LOWORD(lp)), y = static_cast<short>(HIWORD(lp));
            self->yaw_delta += static_cast<float>(x - self->last_x) * 0.004F;
            self->pitch_delta -= static_cast<float>(y - self->last_y) * 0.004F;
            self->last_x = x; self->last_y = y;
        }
        return DefWindowProcA(w, msg, wp, lp);
    }
};

DesktopWindow::DesktopWindow() : impl_(std::make_unique<Impl>()) {}
DesktopWindow::~DesktopWindow() {
    if (impl_->hdc && impl_->hwnd) { ReleaseDC(impl_->hwnd, impl_->hdc); }
    if (impl_->hwnd) { DestroyWindow(impl_->hwnd); }
}

bool DesktopWindow::open(int width, int height, const std::string& title) {
    WNDCLASSA wc{};
    wc.lpfnWndProc = &Impl::wnd_proc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "VisionWorldDesktopWindow";
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    RegisterClassA(&wc);
    RECT rc{0, 0, width, height};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    impl_->hwnd = CreateWindowExA(0, wc.lpszClassName, title.c_str(), WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                  CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                  nullptr, nullptr, wc.hInstance, nullptr);
    if (!impl_->hwnd) { return false; }
    SetWindowLongPtrA(impl_->hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(impl_.get()));
    impl_->hdc = GetDC(impl_->hwnd);
    impl_->width = width; impl_->height = height; impl_->open = true;
    return true;
}

void DesktopWindow::set_title(const std::string& title) {
    if (impl_->hwnd) { SetWindowTextA(impl_->hwnd, title.c_str()); }
}

DesktopInput DesktopWindow::poll_input() {
    MSG msg{};
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) { impl_->open = false; }
        TranslateMessage(&msg); DispatchMessageA(&msg);
    }
    DesktopInput in{};
    in.quit = !impl_->open || (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
    in.forward = (GetAsyncKeyState('W') & 0x8000) != 0;
    in.back = (GetAsyncKeyState('S') & 0x8000) != 0;
    in.left = (GetAsyncKeyState('A') & 0x8000) != 0;
    in.right = (GetAsyncKeyState('D') & 0x8000) != 0;
    in.up = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
    in.down = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) != 0) { in.yaw_delta -= 0.03F; }
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0) { in.yaw_delta += 0.03F; }
    if ((GetAsyncKeyState(VK_UP) & 0x8000) != 0) { in.pitch_delta += 0.025F; }
    if ((GetAsyncKeyState(VK_DOWN) & 0x8000) != 0) { in.pitch_delta -= 0.025F; }
    in.yaw_delta += impl_->yaw_delta; in.pitch_delta += impl_->pitch_delta;
    impl_->yaw_delta = 0.0F; impl_->pitch_delta = 0.0F;
    return in;
}

void DesktopWindow::present_rgba(const std::uint32_t* rgba, int width, int height) {
    if (!impl_->open || !impl_->hdc || rgba == nullptr) { return; }
    const auto n = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    impl_->bgra.resize(n);
    for (std::size_t i = 0U; i < n; ++i) {
        const std::uint32_t p = rgba[i];
        impl_->bgra[i] = ((p & 0xFFU) << 16U) | (p & 0xFF00U) | ((p >> 16U) & 0xFFU) | 0xFF00'0000U;
    }
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;  // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    RECT rc{}; GetClientRect(impl_->hwnd, &rc);
    StretchDIBits(impl_->hdc, 0, 0, rc.right, rc.bottom, 0, 0, width, height,
                  impl_->bgra.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
}

bool DesktopWindow::is_open() const { return impl_->open; }

#elif defined(VW_DESKTOP_HAS_X11)

struct DesktopWindow::Impl {
    Display* dpy = nullptr;
    Window win = 0;
    GC gc = nullptr;
    Atom wm_delete = 0;
    bool open = false;
    bool dragging = false;
    int last_x = 0, last_y = 0;
    DesktopInput held{};
    std::vector<std::uint32_t> bgra;
};

DesktopWindow::DesktopWindow() : impl_(std::make_unique<Impl>()) {}
DesktopWindow::~DesktopWindow() {
    if (impl_->dpy) {
        if (impl_->gc) { XFreeGC(impl_->dpy, impl_->gc); }
        if (impl_->win) { XDestroyWindow(impl_->dpy, impl_->win); }
        XCloseDisplay(impl_->dpy);
    }
}

bool DesktopWindow::open(int width, int height, const std::string& title) {
    impl_->dpy = XOpenDisplay(nullptr);
    if (!impl_->dpy) { return false; }
    const int scr = DefaultScreen(impl_->dpy);
    impl_->win = XCreateSimpleWindow(impl_->dpy, RootWindow(impl_->dpy, scr), 0, 0,
                                     static_cast<unsigned>(width), static_cast<unsigned>(height), 0, 0, 0);
    XStoreName(impl_->dpy, impl_->win, title.c_str());
    impl_->wm_delete = XInternAtom(impl_->dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(impl_->dpy, impl_->win, &impl_->wm_delete, 1);
    XSelectInput(impl_->dpy, impl_->win, ExposureMask | KeyPressMask | KeyReleaseMask |
                                         ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
    impl_->gc = XCreateGC(impl_->dpy, impl_->win, 0, nullptr);
    XMapWindow(impl_->dpy, impl_->win);
    XFlush(impl_->dpy);
    impl_->open = true;
    return true;
}

void DesktopWindow::set_title(const std::string& title) {
    if (impl_->dpy && impl_->win) { XStoreName(impl_->dpy, impl_->win, title.c_str()); }
}

DesktopInput DesktopWindow::poll_input() {
    impl_->held.yaw_delta = 0.0F; impl_->held.pitch_delta = 0.0F;
    while (impl_->dpy && XPending(impl_->dpy) > 0) {
        XEvent ev{}; XNextEvent(impl_->dpy, &ev);
        if (ev.type == ClientMessage && static_cast<Atom>(ev.xclient.data.l[0]) == impl_->wm_delete) {
            impl_->open = false; impl_->held.quit = true;
        } else if (ev.type == KeyPress || ev.type == KeyRelease) {
            const bool down = (ev.type == KeyPress);
            const KeySym ks = XLookupKeysym(&ev.xkey, 0);
            if (ks == XK_Escape && down) { impl_->held.quit = true; }
            if (ks == XK_w || ks == XK_W) { impl_->held.forward = down; }
            if (ks == XK_s || ks == XK_S) { impl_->held.back = down; }
            if (ks == XK_a || ks == XK_A) { impl_->held.left = down; }
            if (ks == XK_d || ks == XK_D) { impl_->held.right = down; }
            if (ks == XK_space) { impl_->held.up = down; }
            if (ks == XK_Shift_L || ks == XK_Shift_R) { impl_->held.down = down; }
            if (ks == XK_Left && down) { impl_->held.yaw_delta -= 0.05F; }
            if (ks == XK_Right && down) { impl_->held.yaw_delta += 0.05F; }
            if (ks == XK_Up && down) { impl_->held.pitch_delta += 0.04F; }
            if (ks == XK_Down && down) { impl_->held.pitch_delta -= 0.04F; }
        } else if (ev.type == ButtonPress && ev.xbutton.button == Button3) {
            impl_->dragging = true; impl_->last_x = ev.xbutton.x; impl_->last_y = ev.xbutton.y;
        } else if (ev.type == ButtonRelease && ev.xbutton.button == Button3) {
            impl_->dragging = false;
        } else if (ev.type == MotionNotify && impl_->dragging) {
            impl_->held.yaw_delta += static_cast<float>(ev.xmotion.x - impl_->last_x) * 0.004F;
            impl_->held.pitch_delta -= static_cast<float>(ev.xmotion.y - impl_->last_y) * 0.004F;
            impl_->last_x = ev.xmotion.x; impl_->last_y = ev.xmotion.y;
        }
    }
    return impl_->held;
}

void DesktopWindow::present_rgba(const std::uint32_t* rgba, int width, int height) {
    if (!impl_->open || !impl_->dpy || rgba == nullptr) { return; }
    const auto n = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    impl_->bgra.resize(n);
    for (std::size_t i = 0U; i < n; ++i) {
        const std::uint32_t p = rgba[i];
        impl_->bgra[i] = ((p & 0xFFU) << 16U) | (p & 0xFF00U) | ((p >> 16U) & 0xFFU) | 0xFF00'0000U;
    }
    const int scr = DefaultScreen(impl_->dpy);
    XImage* img = XCreateImage(impl_->dpy, DefaultVisual(impl_->dpy, scr),
                               static_cast<unsigned>(DefaultDepth(impl_->dpy, scr)), ZPixmap, 0,
                               reinterpret_cast<char*>(impl_->bgra.data()),
                               static_cast<unsigned>(width), static_cast<unsigned>(height), 32, 0);
    if (img) {
        XPutImage(impl_->dpy, impl_->win, impl_->gc, img, 0, 0, 0, 0,
                  static_cast<unsigned>(width), static_cast<unsigned>(height));
        img->data = nullptr;
        XDestroyImage(img);
        XFlush(impl_->dpy);
    }
}

bool DesktopWindow::is_open() const { return impl_->open; }

#else

struct DesktopWindow::Impl {};
DesktopWindow::DesktopWindow() : impl_(std::make_unique<Impl>()) {}
DesktopWindow::~DesktopWindow() = default;
bool DesktopWindow::open(int, int, const std::string&) { return false; }
void DesktopWindow::set_title(const std::string&) {}
DesktopInput DesktopWindow::poll_input() { return DesktopInput{.quit = true}; }
void DesktopWindow::present_rgba(const std::uint32_t*, int, int) {}
bool DesktopWindow::is_open() const { return false; }

#endif

}  // namespace vw::desktop
