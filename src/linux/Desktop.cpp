#include "linux/Desktop.h"

#include <gio/gio.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <memory>
#include <optional>
#include <system_error>
#include <utility>

namespace fastrecord::linux_desktop {

namespace {

bool isMp4(const std::filesystem::path& path) {
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return extension == ".mp4";
}

std::uint64_t readBigEndian(std::istream& input, int bytes) {
    std::uint64_t value = 0;
    for (int index = 0; index < bytes; ++index) {
        value = (value << 8) | static_cast<std::uint8_t>(input.get());
    }
    return value;
}

// Moves to the contents of the first box of this type before the limit and
// returns where the box ends.
std::optional<std::uint64_t> enterBox(
    std::istream& input, const std::string& type, std::uint64_t limit) {
    std::uint64_t position = static_cast<std::uint64_t>(input.tellg());
    while (position + 8 <= limit) {
        input.seekg(static_cast<std::streamoff>(position));
        std::uint64_t size = readBigEndian(input, 4);
        std::string name(4, '\0');
        input.read(name.data(), 4);
        std::uint64_t header = 8;
        if (size == 1) {
            size = readBigEndian(input, 8);
            header = 16;
        } else if (size == 0) {
            size = limit - position;
        }
        if (!input || size < header || size > limit - position) {
            return std::nullopt;
        }
        if (name == type) {
            return position + size;
        }
        position += size;
    }
    return std::nullopt;
}

} // namespace

std::filesystem::path autostartFile() {
    return std::filesystem::path(g_get_user_config_dir()) / "autostart" /
        (std::string(kApplicationId) + ".desktop");
}

std::string currentExecutable() {
    std::error_code error;
    const auto path = std::filesystem::read_symlink("/proc/self/exe", error);
    return error ? "fast-record" : path.string();
}

bool setAutostart(
    bool enabled, const std::string& executable, const std::filesystem::path& file) {
    std::error_code error;
    if (!enabled) {
        std::filesystem::remove(file, error);
        return !error;
    }
    std::filesystem::create_directories(file.parent_path(), error);
    if (error) {
        return false;
    }

    // Exec has its own quoting rules, and '%' starts a field code.
    std::string quoted = "\"";
    for (const char character : executable) {
        if (character == '"' || character == '`' || character == '$' || character == '\\') {
            quoted += '\\';
        } else if (character == '%') {
            quoted += '%';
        }
        quoted += character;
    }
    quoted += '"';

    GKeyFile* entry = g_key_file_new();
    const auto set = [entry](const char* key, const std::string& value) {
        g_key_file_set_string(entry, G_KEY_FILE_DESKTOP_GROUP, key, value.c_str());
    };
    set("Type", "Application");
    set("Name", "Fast Record");
    set("Comment", "Abre o Fast Record na bandeja ao entrar na sessão");
    set("Exec", quoted + " --startup");
    set("Icon", kApplicationId);
    set("X-GNOME-Autostart-enabled", "true");
    const bool saved = g_key_file_save_to_file(entry, file.c_str(), nullptr) != FALSE;
    g_key_file_free(entry);
    return saved;
}

std::filesystem::path recordingsDirectory() {
    const gchar* videos = g_get_user_special_dir(G_USER_DIRECTORY_VIDEOS);
    const std::filesystem::path base = videos != nullptr
        ? std::filesystem::path(videos)
        : std::filesystem::path(g_get_home_dir()) / "Videos";
    return base / "Fast Record";
}

std::vector<RecordingFile> listRecordings(
    const std::filesystem::path& directory, std::size_t limit) {
    std::vector<RecordingFile> files;
    std::error_code error;
    for (std::filesystem::directory_iterator iterator(
             directory, std::filesystem::directory_options::skip_permission_denied, error),
         end;
         !error && iterator != end;
         iterator.increment(error)) {
        std::error_code entryError;
        if (!iterator->is_regular_file(entryError) || entryError || !isMp4(iterator->path())) {
            continue;
        }
        const auto modified = iterator->last_write_time(entryError);
        const auto size = iterator->file_size(entryError);
        if (entryError) {
            continue;
        }
        const auto systemTime = std::chrono::file_clock::to_sys(modified);
        files.push_back({
            iterator->path(),
            std::chrono::duration_cast<std::chrono::milliseconds>(
                systemTime.time_since_epoch()).count(),
            size,
            0,
        });
    }
    std::sort(files.begin(), files.end(), [](const auto& left, const auto& right) {
        return left.modified > right.modified;
    });
    if (files.size() > limit) {
        files.resize(limit);
    }
    for (auto& file : files) {
        file.modified /= 1000;
        file.durationSeconds = mp4DurationSeconds(file.path);
    }
    return files;
}

std::uint64_t mp4DurationSeconds(const std::filesystem::path& file) {
    std::error_code error;
    const std::uint64_t size = std::filesystem::file_size(file, error);
    std::ifstream input(file, std::ios::binary);
    if (error || !input) {
        return 0;
    }
    const auto movie = enterBox(input, "moov", size);
    if (!movie || !enterBox(input, "mvhd", *movie)) {
        return 0;
    }
    const std::uint64_t version = readBigEndian(input, 1);
    // Flags, creation and modification times come before the time scale.
    input.seekg(version == 1 ? 3 + 16 : 3 + 8, std::ios::cur);
    const std::uint64_t timescale = readBigEndian(input, 4);
    const std::uint64_t duration = readBigEndian(input, version == 1 ? 8 : 4);
    return input && timescale > 0 ? duration / timescale : 0;
}

std::string formatSize(std::uintmax_t bytes) {
    constexpr double kMebibyte = 1024.0 * 1024.0;
    gchar buffer[32]{};
    if (bytes < 1024u * 1024u) {
        return std::to_string(std::max<std::uintmax_t>(1, bytes / 1024)) + " KB";
    }
    const bool large = bytes >= 1024u * 1024u * 1024u;
    g_ascii_formatd(
        buffer, sizeof(buffer), "%.1f",
        static_cast<double>(bytes) / (large ? kMebibyte * 1024.0 : kMebibyte));
    std::string text(buffer);
    std::replace(text.begin(), text.end(), '.', ',');
    return text + (large ? " GB" : " MB");
}

std::string formatDuration(std::uint64_t seconds) {
    if (seconds == 0) {
        return {};
    }
    const auto pad = [](std::uint64_t value) {
        return (value < 10 ? "0" : "") + std::to_string(value);
    };
    const std::string tail = pad(seconds % 3600 / 60) + ":" + pad(seconds % 60);
    return seconds >= 3600 ? std::to_string(seconds / 3600) + ":" + tail : tail;
}

std::string formatDate(std::int64_t unixTime) {
    constexpr std::array<const char*, 12> months{
        "jan", "fev", "mar", "abr", "mai", "jun",
        "jul", "ago", "set", "out", "nov", "dez",
    };
    GDateTime* date = g_date_time_new_from_unix_local(unixTime);
    if (date == nullptr) {
        return "Data desconhecida";
    }
    GDateTime* today = g_date_time_new_now_local();
    std::string text = std::to_string(g_date_time_get_day_of_month(date)) + " " +
        months[static_cast<std::size_t>(g_date_time_get_month(date) - 1)];
    if (g_date_time_get_year(date) != g_date_time_get_year(today)) {
        text += " " + std::to_string(g_date_time_get_year(date));
    }
    gchar* time = g_date_time_format(date, "%H:%M");
    text += std::string(", ") + time;
    g_free(time);
    g_date_time_unref(today);
    g_date_time_unref(date);
    return text;
}

namespace {

constexpr int kLaunchTimeoutMilliseconds = 5000;

// Shared by the launch and its timeout; whichever comes last frees it.
struct Launch {
    std::function<void()> onFailure;
    guint timeout{0};
    bool finished{false};
};

struct Reveal {
    std::filesystem::path folder;
    GAppLaunchContext* context;
    std::function<void()> onFailure;
};

} // namespace

void openPath(
    const std::filesystem::path& path, GAppLaunchContext* context,
    std::function<void()> onFailure) {
    gchar* uri = g_filename_to_uri(path.c_str(), nullptr, nullptr);
    if (uri == nullptr) {
        onFailure();
        return;
    }
    // A frozen app holds the reply for 25 seconds, too long without feedback.
    auto* launch = new Launch{std::move(onFailure)};
    launch->timeout = g_timeout_add(
        kLaunchTimeoutMilliseconds,
        [](gpointer data) -> gboolean {
            auto* pending = static_cast<Launch*>(data);
            pending->timeout = 0;
            pending->onFailure();
            return G_SOURCE_REMOVE;
        },
        launch);
    g_app_info_launch_default_for_uri_async(
        uri, context, nullptr,
        [](GObject*, GAsyncResult* result, gpointer data) {
            const std::unique_ptr<Launch> done(static_cast<Launch*>(data));
            const bool opened = g_app_info_launch_default_for_uri_finish(result, nullptr) != FALSE;
            if (done->timeout == 0) {
                return;
            }
            g_source_remove(done->timeout);
            if (!opened) {
                done->onFailure();
            }
        },
        launch);
    g_free(uri);
}

void revealFile(
    const std::filesystem::path& file, GAppLaunchContext* context,
    std::function<void()> onFailure) {
    GDBusConnection* bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
    gchar* uri = g_filename_to_uri(file.c_str(), nullptr, nullptr);
    if (bus == nullptr || uri == nullptr) {
        onFailure();
    } else {
        gchar* token = nullptr;
        if (GAppInfo* manager = g_app_info_get_default_for_type("inode/directory", FALSE)) {
            if (context != nullptr) {
                token = g_app_launch_context_get_startup_notify_id(context, manager, nullptr);
            }
            g_object_unref(manager);
        }
        const gchar* uris[]{uri, nullptr};
        auto* reveal = new Reveal{
            file.parent_path(),
            context != nullptr ? G_APP_LAUNCH_CONTEXT(g_object_ref(context)) : nullptr,
            std::move(onFailure)};
        g_dbus_connection_call(
            bus, "org.freedesktop.FileManager1", "/org/freedesktop/FileManager1",
            "org.freedesktop.FileManager1", "ShowItems",
            g_variant_new("(^ass)", uris, token != nullptr ? token : ""),
            nullptr, G_DBUS_CALL_FLAGS_NONE, kLaunchTimeoutMilliseconds, nullptr,
            [](GObject* source, GAsyncResult* result, gpointer data) {
                const std::unique_ptr<Reveal> request(static_cast<Reveal*>(data));
                GError* error = nullptr;
                GVariant* reply =
                    g_dbus_connection_call_finish(G_DBUS_CONNECTION(source), result, &error);
                if (reply != nullptr) {
                    g_variant_unref(reply);
                } else if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_TIMED_OUT) ||
                           g_error_matches(error, G_DBUS_ERROR, G_DBUS_ERROR_NO_REPLY)) {
                    request->onFailure();
                } else {
                    // This file manager cannot select files; the folder will do.
                    openPath(request->folder, request->context, std::move(request->onFailure));
                }
                g_clear_error(&error);
                g_clear_object(&request->context);
            },
            reveal);
        g_free(token);
    }
    g_free(uri);
    g_clear_object(&bus);
}

} // namespace fastrecord::linux_desktop
