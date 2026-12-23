#pragma once

#include "linux/CaptureStream.h"
#include "linux/ScreenCastPortal.h"

#include <gst/gst.h>

#include <functional>
#include <optional>

namespace fastrecord::linux_desktop {

struct Point {
    double x{0};
    double y{0};
};

// Converts a drag over a frame drawn centered in the view to frame pixels.
// Returns nothing for a drag too small to be intentional.
std::optional<CaptureRegion> regionFromDrag(
    Point start, Point end, int viewWidth, int viewHeight, int frameWidth, int frameHeight);

// Shows the captured screen in full screen for the user to mark a region.
// Wayland apps cannot see global coordinates, but over a picture of the monitor
// the marked rectangle already is in the pixels that will be recorded.
// Returns false, without calling back, when the frame cannot be shown.
bool selectRegion(
    GstSample* frame,
    const SharedScreen& screen,
    std::function<void(std::optional<CaptureRegion>)> finished);

} // namespace fastrecord::linux_desktop
