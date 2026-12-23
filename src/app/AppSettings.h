#pragma once

#include "recording/RecorderController.h"
#include "transcription/TranscriptionModel.h"

#include <filesystem>
#include <string>

namespace fastrecord {

struct AppSettings {
    recording::EncoderEngine engine{recording::EncoderEngine::Automatic};
    recording::VideoCodec codec{recording::VideoCodec::H264};
    std::wstring captureArea{L"monitor"};
    // Identifier from platform::listMonitors(); empty until the user picks one.
    std::wstring captureMonitor;
    std::wstring resolution{L"1920x1080"};
    int framesPerSecond{30};
    int bitrateMbps{20};
    bool microphoneEnabled{true};
    bool systemAudioEnabled{true};
    bool alwaysOnTop{false};
    bool startWithWindows{false};
    transcription::Model transcriptionModel{transcription::Model::Base};
#ifndef _WIN32
    // Lets the desktop portal reuse the last screen without asking again.
    std::string screenRestoreToken;
#endif
};

#ifdef _WIN32
// The optional registry path keeps the production key stable while allowing
// isolated round-trip tests to use their own temporary key.
AppSettings loadAppSettings(const std::wstring& registryPath = L"Software\\Fast Record");
bool saveAppSettings(
    const AppSettings& settings,
    const std::wstring& registryPath = L"Software\\Fast Record");
#else
std::filesystem::path defaultSettingsFile();
AppSettings loadAppSettings(const std::filesystem::path& file = defaultSettingsFile());
bool saveAppSettings(
    const AppSettings& settings,
    const std::filesystem::path& file = defaultSettingsFile());
#endif

} // namespace fastrecord
