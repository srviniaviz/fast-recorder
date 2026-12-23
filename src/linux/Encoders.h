#pragma once

#include "recording/RecordingBackend.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

typedef struct _GstElement GstElement;

namespace fastrecord::linux_desktop {

struct VideoEncoder {
    // GStreamer element, such as "vaav1enc".
    std::string element;
    // Name shown to the user.
    std::string label;
    bool hardware{false};
};

using EncoderCheck = std::function<bool(const std::string& element)>;

// Encoders that can serve the request, best first.
std::vector<VideoEncoder> encoderCandidates(
    recording::EncoderEngine engine,
    recording::VideoCodec codec);

// True when the element is installed and its device opens.
bool encoderWorks(const std::string& element);

std::optional<VideoEncoder> selectEncoder(
    recording::EncoderEngine engine,
    recording::VideoCodec codec,
    const EncoderCheck& works = encoderWorks);

// What to install or change when selectEncoder() finds nothing.
std::string missingEncoderHelp(recording::EncoderEngine engine, recording::VideoCodec codec);

void configureEncoder(
    GstElement* encoder,
    const std::string& element,
    std::uint32_t bitrateMbps,
    std::uint32_t framesPerSecond);

} // namespace fastrecord::linux_desktop
