#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace vw::desktop {

/// Per-frame keyboard & pointer input snapshot from the native desktop window.
struct DesktopInput {
    bool forward = false;
    bool back = false;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool quit = false;
    float yaw_delta = 0.0F;
    float pitch_delta = 0.0F;
};

/// Native zero-dependency desktop window (Win32 GDI on Windows, X11 on Ubuntu Linux).
class DesktopWindow {
public:
    DesktopWindow();
    ~DesktopWindow();
    DesktopWindow(const DesktopWindow&) = delete;
    DesktopWindow& operator=(const DesktopWindow&) = delete;

    [[nodiscard]] bool open(int width, int height, const std::string& title);
    void set_title(const std::string& title);
    [[nodiscard]] DesktopInput poll_input();
    void present_rgba(const std::uint32_t* rgba, int width, int height);
    [[nodiscard]] bool is_open() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace vw::desktop
