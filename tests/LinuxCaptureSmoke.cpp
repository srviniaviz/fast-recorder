// Records the real desktop, or a generated screen, through the Linux backend.
// Needs a graphical session for the portal, so it is not part of the CI build.
#include "linux/Desktop.h"
#include "linux/GstBackend.h"
#include "linux/ScreenCastPortal.h"
#include "transcription/TranscriptFormat.h"

#include <gio/gio.h>
#include <gst/gst.h>

#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

using namespace fastrecord;
using namespace fastrecord::linux_desktop;

namespace {

std::shared_ptr<ScreenCastSession> shareScreen(SharedSource source) {
    GDBusConnection* bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
    if (bus == nullptr) {
        std::cerr << "Sem D-Bus de sessão.\n";
        return nullptr;
    }
    GMainLoop* loop = g_main_loop_new(nullptr, FALSE);
    auto session = std::make_shared<ScreenCastSession>(bus);
    bool shared = false;
    session->open(source, {}, [&](ScreenCastSession::Outcome outcome, const std::string& error) {
        shared = outcome == ScreenCastSession::Outcome::Shared;
        if (!shared) {
            std::cerr << (error.empty() ? "Seleção cancelada." : error) << "\n";
        }
        g_main_loop_quit(loop);
    });
    std::cout << "Escolha o que gravar na janela do sistema...\n";
    g_main_loop_run(loop);
    g_main_loop_unref(loop);
    g_object_unref(bus);
    return shared ? session : nullptr;
}

} // namespace

int main(int argc, char** argv) {
    gst_init(nullptr, nullptr);
    recording::RecordingSettings settings;
    settings.captureMicrophone = false;
    settings.captureSystemAudio = true;
    std::string source = "monitor";
    int seconds = 5;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        const auto value = [&](const std::string& name) {
            return argument.starts_with(name) ? argument.substr(name.size()) : std::string{};
        };
        if (const auto engine = value("--engine="); !engine.empty()) {
            settings.engine = engine == "vaapi" ? recording::EncoderEngine::Vaapi
                : engine == "nvenc" ? recording::EncoderEngine::Nvenc
                : engine == "software" ? recording::EncoderEngine::Software
                : recording::EncoderEngine::Automatic;
        } else if (const auto codec = value("--codec="); !codec.empty()) {
            settings.codec =
                codec == "av1" ? recording::VideoCodec::Av1 : recording::VideoCodec::H264;
        } else if (const auto size = value("--size="); !size.empty()) {
            std::sscanf(size.c_str(), "%ux%u", &settings.width, &settings.height);
        } else if (const auto rate = value("--fps="); !rate.empty()) {
            settings.framesPerSecond = static_cast<std::uint32_t>(std::stoul(rate));
        } else if (const auto length = value("--seconds="); !length.empty()) {
            seconds = std::stoi(length);
        } else if (const auto input = value("--source="); !input.empty()) {
            source = input;
        } else if (argument == "--mic") {
            settings.captureMicrophone = true;
        } else if (argument == "--no-system-audio") {
            settings.captureSystemAudio = false;
        } else if (!argument.starts_with("--")) {
            settings.outputDirectory = argument;
        }
    }
    if (settings.outputDirectory.empty()) {
        std::cerr << "Uso: capture-smoke PASTA [--source=monitor|window|generated] "
                     "[--engine=auto|vaapi|nvenc|software] [--codec=h264|av1] [--size=LxA] "
                     "[--fps=N] [--seconds=N] [--mic] [--no-system-audio]\n";
        return 2;
    }

    CaptureInputs inputs = CaptureInputs::desktop();
    std::shared_ptr<ScreenCastSession> session;
    if (source == "generated") {
        inputs.video = [&settings](const CaptureStream&) {
            return "videotestsrc is-live=true pattern=ball ! video/x-raw,format=BGRx,width=2560,"
                   "height=1440,framerate=" + std::to_string(settings.framesPerSecond) + "/1";
        };
    } else {
        session = shareScreen(source == "window" ? SharedSource::Window : SharedSource::Monitor);
        std::string error;
        if (session == nullptr) {
            return 3;
        }
        settings.target.stream = session->openStream(error);
    }

    GstBackend backend(inputs);
    std::wstring error;
    if (!backend.start(settings, error)) {
        std::cerr << transcription::encodeUtf8(error) << "\n";
        return 4;
    }
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    const bool stopped = backend.stop(error);
    std::cout << backend.encoderElement() << " · "
              << formatSize(std::filesystem::file_size(backend.outputPath())) << " · "
              << backend.outputPath().string() << "\n";
    if (!stopped) {
        std::cerr << transcription::encodeUtf8(error) << "\n";
        return 5;
    }
    return 0;
}
