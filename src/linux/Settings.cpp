#include "app/AppSettings.h"

#include "transcription/TranscriptFormat.h"

#include <glib.h>

#include <algorithm>
#include <system_error>

// Linux counterpart of app/AppSettings.cpp: the same values in an INI file.
namespace fastrecord {

namespace {

constexpr char kGroup[] = "Fast Record";

int readInteger(GKeyFile* file, const char* name, int fallback) {
    GError* error = nullptr;
    const int value = g_key_file_get_integer(file, kGroup, name, &error);
    if (error != nullptr) {
        g_error_free(error);
        return fallback;
    }
    return value;
}

bool readBoolean(GKeyFile* file, const char* name, bool fallback) {
    GError* error = nullptr;
    const bool value = g_key_file_get_boolean(file, kGroup, name, &error) != FALSE;
    if (error != nullptr) {
        g_error_free(error);
        return fallback;
    }
    return value;
}

std::string readString(GKeyFile* file, const char* name) {
    gchar* raw = g_key_file_get_string(file, kGroup, name, nullptr);
    const std::string value = raw != nullptr ? raw : "";
    g_free(raw);
    return value;
}

template <std::size_t Size>
std::wstring readChoice(
    GKeyFile* file,
    const char* name,
    const std::wstring& fallback,
    const wchar_t* const (&choices)[Size]) {
    const std::wstring value = transcription::decodeUtf8(readString(file, name));
    return std::find(std::begin(choices), std::end(choices), value) != std::end(choices)
        ? value
        : fallback;
}

} // namespace

std::filesystem::path defaultSettingsFile() {
    return std::filesystem::path(g_get_user_config_dir()) / "fast-record" / "settings.ini";
}

AppSettings loadAppSettings(const std::filesystem::path& path) {
    AppSettings settings;
    GKeyFile* file = g_key_file_new();
    if (!g_key_file_load_from_file(file, path.c_str(), G_KEY_FILE_NONE, nullptr)) {
        g_key_file_free(file);
        return settings;
    }

    switch (const auto engine =
                static_cast<recording::EncoderEngine>(readInteger(file, "Encoder", 0))) {
    case recording::EncoderEngine::Vaapi:
    case recording::EncoderEngine::Nvenc:
    case recording::EncoderEngine::Software:
        settings.engine = engine;
        break;
    default:
        break;
    }
    if (readInteger(file, "Codec", 0) == static_cast<int>(recording::VideoCodec::Av1)) {
        settings.codec = recording::VideoCodec::Av1;
    }
    settings.captureArea = readChoice(
        file, "CaptureArea", settings.captureArea, {L"monitor", L"window", L"region"});
    settings.resolution = readChoice(
        file, "Resolution", settings.resolution,
        {L"1280x720", L"1920x1080", L"2560x1440", L"3840x2160"});
    const int framesPerSecond = readInteger(file, "FramesPerSecond", settings.framesPerSecond);
    if (framesPerSecond == 24 || framesPerSecond == 30 ||
        framesPerSecond == 60 || framesPerSecond == 120) {
        settings.framesPerSecond = framesPerSecond;
    }
    settings.bitrateMbps =
        std::clamp(readInteger(file, "BitrateMbps", settings.bitrateMbps), 4, 80);
    settings.microphoneEnabled = readBoolean(file, "MicrophoneEnabled", true);
    settings.systemAudioEnabled = readBoolean(file, "SystemAudioEnabled", true);
    settings.alwaysOnTop = readBoolean(file, "AlwaysOnTop", false);
    settings.startWithWindows = readBoolean(file, "StartWithSystem", false);
    settings.transcriptionModel = transcription::modelFromPersistedValue(
        static_cast<std::uint32_t>(readInteger(
            file, "TranscriptionModel", static_cast<int>(transcription::Model::Base))));
    settings.screenRestoreToken = readString(file, "ScreenRestoreToken");

    g_key_file_free(file);
    return settings;
}

bool saveAppSettings(const AppSettings& settings, const std::filesystem::path& path) {
    std::error_code directoryError;
    std::filesystem::create_directories(path.parent_path(), directoryError);
    if (directoryError) {
        return false;
    }

    GKeyFile* file = g_key_file_new();
    const auto setInteger = [file](const char* name, int value) {
        g_key_file_set_integer(file, kGroup, name, value);
    };
    const auto setBoolean = [file](const char* name, bool value) {
        g_key_file_set_boolean(file, kGroup, name, value);
    };
    const auto setString = [file](const char* name, const std::string& value) {
        g_key_file_set_string(file, kGroup, name, value.c_str());
    };
    setInteger("Encoder", static_cast<int>(settings.engine));
    setInteger("Codec", static_cast<int>(settings.codec));
    setString("CaptureArea", transcription::encodeUtf8(settings.captureArea));
    setString("Resolution", transcription::encodeUtf8(settings.resolution));
    setInteger("FramesPerSecond", settings.framesPerSecond);
    setInteger("BitrateMbps", settings.bitrateMbps);
    setBoolean("MicrophoneEnabled", settings.microphoneEnabled);
    setBoolean("SystemAudioEnabled", settings.systemAudioEnabled);
    setBoolean("AlwaysOnTop", settings.alwaysOnTop);
    setBoolean("StartWithSystem", settings.startWithWindows);
    setInteger("TranscriptionModel", static_cast<int>(settings.transcriptionModel));
    setString("ScreenRestoreToken", settings.screenRestoreToken);

    const bool saved = g_key_file_save_to_file(file, path.c_str(), nullptr) != FALSE;
    g_key_file_free(file);
    return saved;
}

} // namespace fastrecord
