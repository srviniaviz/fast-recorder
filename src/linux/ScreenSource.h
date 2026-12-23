#pragma once

#include <gst/gst.h>

#include <chrono>
#include <string>

namespace fastrecord::linux_desktop {

// Receives the frames of one shared screen or window. Compositors only send a
// frame when something changes, so the newest one stays valid until the next.
class ScreenSource final {
public:
    ScreenSource() = default;
    ~ScreenSource();
    ScreenSource(const ScreenSource&) = delete;
    ScreenSource& operator=(const ScreenSource&) = delete;

    bool start(const std::string& sourceDescription);

    // Newest frame not returned yet, or null when nothing arrived in time.
    GstSample* pull(std::chrono::milliseconds timeout);

    // True after the compositor stopped sharing or the stream failed.
    bool ended() const;

private:
    GstElement* m_pipeline{nullptr};
    GstElement* m_sink{nullptr};
};

} // namespace fastrecord::linux_desktop
