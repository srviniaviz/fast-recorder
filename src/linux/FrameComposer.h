#pragma once

#include "linux/CaptureStream.h"

#include <gst/gst.h>
#include <gst/video/video.h>

#include <optional>

namespace fastrecord::linux_desktop {

// Largest rectangle with the source proportion centered in the target. Uses
// even coordinates because the encoders subsample the color planes.
CaptureRegion fitInside(int sourceWidth, int sourceHeight, int targetWidth, int targetHeight);

// Turns captured frames of any size into frames of the video size: applies the
// region, keeps the proportion with black borders and converts the colors.
class FrameComposer final {
public:
    FrameComposer(GstVideoFormat format, int width, int height, int framesPerSecond);
    ~FrameComposer();
    FrameComposer(const FrameComposer&) = delete;
    FrameComposer& operator=(const FrameComposer&) = delete;

    GstCaps* caps() const noexcept { return m_caps; }

    // Returns a new buffer without timestamps, or null for an unreadable frame.
    GstBuffer* compose(GstSample* sample, const std::optional<CaptureRegion>& region);

private:
    GstVideoInfo m_output{};
    GstCaps* m_caps{nullptr};
    GstBufferPool* m_pool{nullptr};
    GstVideoInfo m_input{};
    CaptureRegion m_source{};
    GstVideoConverter* m_converter{nullptr};
};

} // namespace fastrecord::linux_desktop
