#include "linux/FrameComposer.h"

#include <algorithm>
#include <cstdint>
#include <thread>

namespace fastrecord::linux_desktop {

namespace {

bool operator==(const CaptureRegion& left, const CaptureRegion& right) {
    return left.x == right.x && left.y == right.y &&
        left.width == right.width && left.height == right.height;
}

CaptureRegion intersect(const CaptureRegion& region, const CaptureRegion& bounds) {
    const int left = std::clamp(region.x, bounds.x, bounds.x + bounds.width);
    const int top = std::clamp(region.y, bounds.y, bounds.y + bounds.height);
    const int right = std::clamp(region.x + region.width, left, bounds.x + bounds.width);
    const int bottom = std::clamp(region.y + region.height, top, bounds.y + bounds.height);
    return {left, top, right - left, bottom - top};
}

} // namespace

CaptureRegion fitInside(int sourceWidth, int sourceHeight, int targetWidth, int targetHeight) {
    const auto scaled = [](std::int64_t value, std::int64_t numerator, std::int64_t denominator) {
        const auto result = (value * numerator + denominator / 2) / denominator;
        return std::max(2, static_cast<int>(result) & ~1);
    };
    int width = targetWidth;
    int height = targetHeight;
    if (static_cast<std::int64_t>(sourceWidth) * targetHeight >
        static_cast<std::int64_t>(sourceHeight) * targetWidth) {
        height = std::min(targetHeight, scaled(targetWidth, sourceHeight, sourceWidth));
    } else {
        width = std::min(targetWidth, scaled(targetHeight, sourceWidth, sourceHeight));
    }
    return {((targetWidth - width) / 2) & ~1, ((targetHeight - height) / 2) & ~1, width, height};
}

FrameComposer::FrameComposer(GstVideoFormat format, int width, int height, int framesPerSecond) {
    gst_video_info_set_format(
        &m_output, format, static_cast<guint>(width), static_cast<guint>(height));
    gst_video_colorimetry_from_string(&m_output.colorimetry, GST_VIDEO_COLORIMETRY_BT709);
    m_output.fps_n = framesPerSecond;
    m_output.fps_d = 1;
    m_caps = gst_video_info_to_caps(&m_output);

    m_pool = gst_video_buffer_pool_new();
    GstStructure* config = gst_buffer_pool_get_config(m_pool);
    gst_buffer_pool_config_set_params(
        config, m_caps, static_cast<guint>(GST_VIDEO_INFO_SIZE(&m_output)), 2, 0);
    gst_buffer_pool_set_config(m_pool, config);
    gst_buffer_pool_set_active(m_pool, TRUE);
}

FrameComposer::~FrameComposer() {
    if (m_converter != nullptr) {
        gst_video_converter_free(m_converter);
    }
    gst_buffer_pool_set_active(m_pool, FALSE);
    gst_object_unref(m_pool);
    gst_caps_unref(m_caps);
}

GstBuffer* FrameComposer::compose(
    GstSample* sample,
    const std::optional<CaptureRegion>& region) {
    GstCaps* caps = gst_sample_get_caps(sample);
    GstBuffer* buffer = gst_sample_get_buffer(sample);
    GstVideoInfo input{};
    if (caps == nullptr || buffer == nullptr || !gst_video_info_from_caps(&input, caps)) {
        return nullptr;
    }
    // Screens report a variable rate, which the converter refuses.
    input.fps_n = m_output.fps_n;
    input.fps_d = m_output.fps_d;

    // Compositors may share a window inside a larger buffer.
    CaptureRegion source{0, 0, GST_VIDEO_INFO_WIDTH(&input), GST_VIDEO_INFO_HEIGHT(&input)};
    if (const GstVideoCropMeta* crop = gst_buffer_get_video_crop_meta(buffer)) {
        const CaptureRegion visible = intersect(
            {static_cast<int>(crop->x), static_cast<int>(crop->y),
             static_cast<int>(crop->width), static_cast<int>(crop->height)},
            source);
        if (visible.width > 0 && visible.height > 0) {
            source = visible;
        }
    }
    if (region) {
        source = intersect(
            {source.x + region->x, source.y + region->y, region->width, region->height}, source);
    }
    if (source.width < 1 || source.height < 1) {
        return nullptr;
    }

    if (m_converter == nullptr || !gst_video_info_is_equal(&input, &m_input) ||
        !(source == m_source)) {
        if (m_converter != nullptr) {
            gst_video_converter_free(m_converter);
        }
        const CaptureRegion target = fitInside(
            source.width, source.height,
            GST_VIDEO_INFO_WIDTH(&m_output), GST_VIDEO_INFO_HEIGHT(&m_output));
        const guint threads = std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u);
        m_converter = gst_video_converter_new(
            &input,
            &m_output,
            gst_structure_new(
                "options",
                GST_VIDEO_CONVERTER_OPT_SRC_X, G_TYPE_INT, source.x,
                GST_VIDEO_CONVERTER_OPT_SRC_Y, G_TYPE_INT, source.y,
                GST_VIDEO_CONVERTER_OPT_SRC_WIDTH, G_TYPE_INT, source.width,
                GST_VIDEO_CONVERTER_OPT_SRC_HEIGHT, G_TYPE_INT, source.height,
                GST_VIDEO_CONVERTER_OPT_DEST_X, G_TYPE_INT, target.x,
                GST_VIDEO_CONVERTER_OPT_DEST_Y, G_TYPE_INT, target.y,
                GST_VIDEO_CONVERTER_OPT_DEST_WIDTH, G_TYPE_INT, target.width,
                GST_VIDEO_CONVERTER_OPT_DEST_HEIGHT, G_TYPE_INT, target.height,
                GST_VIDEO_CONVERTER_OPT_RESAMPLER_METHOD, GST_TYPE_VIDEO_RESAMPLER_METHOD,
                GST_VIDEO_RESAMPLER_METHOD_LINEAR,
                GST_VIDEO_CONVERTER_OPT_THREADS, G_TYPE_UINT, threads,
                nullptr));
        m_input = input;
        m_source = source;
        if (m_converter == nullptr) {
            return nullptr;
        }
    }

    GstBuffer* result = nullptr;
    if (gst_buffer_pool_acquire_buffer(m_pool, &result, nullptr) != GST_FLOW_OK) {
        return nullptr;
    }
    GstVideoFrame inputFrame{};
    GstVideoFrame outputFrame{};
    bool composed = false;
    if (gst_video_frame_map(&inputFrame, &input, buffer, GST_MAP_READ)) {
        if (gst_video_frame_map(&outputFrame, &m_output, result, GST_MAP_WRITE)) {
            gst_video_converter_frame(m_converter, &inputFrame, &outputFrame);
            gst_video_frame_unmap(&outputFrame);
            composed = true;
        }
        gst_video_frame_unmap(&inputFrame);
    }
    if (!composed) {
        gst_buffer_unref(result);
        return nullptr;
    }
    return result;
}

} // namespace fastrecord::linux_desktop
