#include "linux/Encoders.h"

#include <gst/gst.h>

#include <algorithm>

namespace fastrecord::linux_desktop {

using recording::EncoderEngine;
using recording::VideoCodec;

std::vector<VideoEncoder> encoderCandidates(EncoderEngine engine, VideoCodec codec) {
    std::vector<VideoEncoder> vaapi;
    std::vector<VideoEncoder> nvenc;
    std::vector<VideoEncoder> software;
    if (codec == VideoCodec::Av1) {
        vaapi = {{"vaav1enc", "VA-API", true}, {"vaav1lpenc", "VA-API", true}};
        nvenc = {{"nvav1enc", "NVENC", true}};
        software = {{"svtav1enc", "SVT-AV1", false}};
    } else {
        vaapi = {{"vah264enc", "VA-API", true}, {"vah264lpenc", "VA-API", true}};
        nvenc = {{"nvh264enc", "NVENC", true}};
        software = {{"x264enc", "x264", false}, {"openh264enc", "OpenH264", false}};
    }

    switch (engine) {
    case EncoderEngine::Vaapi:
        return vaapi;
    case EncoderEngine::Nvenc:
        return nvenc;
    case EncoderEngine::Software:
        return software;
    default: {
        std::vector<VideoEncoder> all = nvenc;
        all.insert(all.end(), vaapi.begin(), vaapi.end());
        all.insert(all.end(), software.begin(), software.end());
        return all;
    }
    }
}

bool encoderWorks(const std::string& element) {
    GstElement* encoder = gst_element_factory_make(element.c_str(), nullptr);
    if (encoder == nullptr) {
        return false;
    }
    gst_object_ref_sink(encoder);
    const bool opened =
        gst_element_set_state(encoder, GST_STATE_READY) != GST_STATE_CHANGE_FAILURE;
    gst_element_set_state(encoder, GST_STATE_NULL);
    gst_object_unref(encoder);
    return opened;
}

std::optional<VideoEncoder> selectEncoder(
    EncoderEngine engine,
    VideoCodec codec,
    const EncoderCheck& works) {
    for (const auto& candidate : encoderCandidates(engine, codec)) {
        if (works(candidate.element)) {
            return candidate;
        }
    }
    return std::nullopt;
}

std::string missingEncoderHelp(EncoderEngine engine, VideoCodec codec) {
    const bool av1 = codec == VideoCodec::Av1;
    switch (engine) {
    case EncoderEngine::Vaapi:
        return av1
            ? "Esta GPU ou driver não oferece AV1 por VA-API. Selecione H.264 ou outro encoder."
            : "Esta GPU ou driver não oferece H.264 por VA-API. No Fedora, o pacote "
              "mesa-va-drivers-freeworld (RPM Fusion) habilita o H.264 em GPUs AMD. "
              "Selecione AV1 ou Software para continuar sem ele.";
    case EncoderEngine::Nvenc:
        return "O NVENC não está disponível. Ele exige uma GPU NVIDIA com o driver proprietário "
               "e o plugin nvcodec do GStreamer. Selecione Automático ou Software para continuar.";
    default:
        return av1
            ? "Nenhum encoder AV1 foi encontrado. Selecione H.264 ou instale o plugin SVT-AV1 do GStreamer."
            : "Nenhum encoder H.264 foi encontrado. Selecione AV1 ou instale o pacote "
              "gstreamer1-plugin-openh264.";
    }
}

void configureEncoder(
    GstElement* encoder,
    const std::string& element,
    std::uint32_t bitrateMbps,
    std::uint32_t framesPerSecond) {
    const guint kbps = bitrateMbps * 1000;
    // A key frame every two seconds keeps seeking quick, as on Windows.
    const int keyInterval = static_cast<int>(framesPerSecond * 2);

    // Properties vary with the GStreamer version and the GPU, so skip unknown ones.
    const auto set = [encoder](const char* name, const std::string& value) {
        if (g_object_class_find_property(G_OBJECT_GET_CLASS(encoder), name) != nullptr) {
            gst_util_set_object_arg(G_OBJECT(encoder), name, value.c_str());
        }
    };

    if (element.starts_with("va")) {
        set("rate-control", "cbr");
        set("bitrate", std::to_string(kbps));
        set("key-int-max", std::to_string(keyInterval));
    } else if (element.starts_with("nv")) {
        set("rc-mode", "cbr");
        set("bitrate", std::to_string(kbps));
        set("gop-size", std::to_string(keyInterval));
    } else if (element == "x264enc") {
        set("speed-preset", "veryfast");
        set("bitrate", std::to_string(kbps));
        set("key-int-max", std::to_string(keyInterval));
    } else if (element == "openh264enc") {
        set("usage-type", "screen");
        set("complexity", "low");
        set("rate-control", "bitrate");
        set("bitrate", std::to_string(kbps * 1000));
        set("max-bitrate", std::to_string(kbps * 1500));
        set("gop-size", std::to_string(keyInterval));
        // One slice per core; a single slice cannot keep up above 1080p30.
        set("multi-thread", "0");
        set("slice-mode", "auto");
    } else if (element == "svtav1enc") {
        set("preset", "11");
        set("target-bitrate", std::to_string(kbps));
        set("intra-period-length", std::to_string(keyInterval));
    }
}

} // namespace fastrecord::linux_desktop
