#include "linux/ScreenSource.h"

#include <gst/app/gstappsink.h>

namespace fastrecord::linux_desktop {

ScreenSource::~ScreenSource() {
    if (m_sink != nullptr) {
        gst_object_unref(m_sink);
    }
    if (m_pipeline != nullptr) {
        gst_element_set_state(m_pipeline, GST_STATE_NULL);
        gst_object_unref(m_pipeline);
    }
}

bool ScreenSource::start(const std::string& sourceDescription) {
    const std::string description = sourceDescription +
        " ! appsink name=frames caps=video/x-raw max-buffers=1 drop=true sync=false";
    m_pipeline = gst_parse_launch_full(
        description.c_str(), nullptr, GST_PARSE_FLAG_FATAL_ERRORS, nullptr);
    if (m_pipeline == nullptr) {
        return false;
    }
    m_sink = gst_bin_get_by_name(GST_BIN(m_pipeline), "frames");
    return m_sink != nullptr &&
        gst_element_set_state(m_pipeline, GST_STATE_PLAYING) != GST_STATE_CHANGE_FAILURE;
}

GstSample* ScreenSource::pull(std::chrono::milliseconds timeout) {
    return gst_app_sink_try_pull_sample(
        GST_APP_SINK(m_sink), static_cast<GstClockTime>(timeout.count()) * GST_MSECOND);
}

bool ScreenSource::ended() const {
    GstBus* bus = gst_element_get_bus(m_pipeline);
    GstMessage* message = gst_bus_pop_filtered(
        bus, static_cast<GstMessageType>(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
    gst_object_unref(bus);
    if (message == nullptr) {
        return false;
    }
    gst_message_unref(message);
    return true;
}

} // namespace fastrecord::linux_desktop
