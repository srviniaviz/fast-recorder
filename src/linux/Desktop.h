#pragma once

#include <gio/gio.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace fastrecord::linux_desktop {

inline constexpr char kApplicationId[] = "io.github.srviniaviz.FastRecord";

// Autostart follows the XDG specification: one .desktop file per user.
std::filesystem::path autostartFile();
bool setAutostart(
    bool enabled,
    const std::string& executable,
    const std::filesystem::path& file = autostartFile());

// Program to launch at login.
std::string currentExecutable();

struct RecordingFile {
    std::filesystem::path path;
    std::int64_t modified{0};
    std::uintmax_t size{0};
    std::uint64_t durationSeconds{0};
};

std::filesystem::path recordingsDirectory();

// The most recent MP4 files, newest first.
std::vector<RecordingFile> listRecordings(
    const std::filesystem::path& directory, std::size_t limit = 50);

// Reads the duration from the MP4 header; zero when the file is incomplete.
std::uint64_t mp4DurationSeconds(const std::filesystem::path& file);

std::string formatSize(std::uintmax_t bytes);
std::string formatDuration(std::uint64_t seconds);
std::string formatDate(std::int64_t unixTime);

// Opens the default app, or the file manager with the file selected. The
// context carries the permission to take focus; without it the desktop may leave
// the new window behind the others. onFailure also runs, on the main loop, when
// the other app takes too long to answer.
void openPath(
    const std::filesystem::path& path, GAppLaunchContext* context,
    std::function<void()> onFailure);
void revealFile(
    const std::filesystem::path& file, GAppLaunchContext* context,
    std::function<void()> onFailure);

} // namespace fastrecord::linux_desktop
