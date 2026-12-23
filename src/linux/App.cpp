#include "linux/App.h"

#include "BuildVersion.h"
#include "linux/Desktop.h"
#include "linux/Encoders.h"
#include "linux/GstBackend.h"
#include "linux/RegionSelector.h"
#include "linux/ScreenSource.h"
#include "ui/AppPage.h"

#include <glib-unix.h>
#ifdef GDK_WINDOWING_WAYLAND
#include <gdk/gdkwayland.h>
#endif

#include <algorithm>
#include <array>
#include <csignal>
#include <cstdio>
#include <new>
#include <string_view>
#include <system_error>
#include <utility>

namespace fastrecord::linux_desktop {

namespace {

using namespace std::chrono_literals;
using transcription::decodeUtf8;
using transcription::encodeUtf8;

constexpr int kWindowWidth = 460;
constexpr int kWindowHeight = 570;
constexpr char kFileManagerFailure[] =
    "O gerenciador de arquivos não respondeu. Feche-o e tente novamente.";

std::string quote(const std::string& input) {
    gchar* valid = g_utf8_make_valid(input.c_str(), -1);
    std::string output = "\"";
    for (const char* cursor = valid; *cursor != '\0'; ++cursor) {
        const char character = *cursor;
        switch (character) {
        case '\\': output += "\\\\"; break;
        case '"': output += "\\\""; break;
        case '\n': output += "\\n"; break;
        case '\r': output += "\\r"; break;
        case '\t': output += "\\t"; break;
        default:
            output += static_cast<unsigned char>(character) < 0x20 ? ' ' : character;
            break;
        }
    }
    g_free(valid);
    return output + "\"";
}

std::string quote(std::wstring_view input) {
    return quote(encodeUtf8(std::wstring(input)));
}

const char* boolean(bool value) {
    return value ? "true" : "false";
}

std::string lowerExtension(const std::filesystem::path& path) {
    gchar* lower = g_ascii_strdown(path.extension().c_str(), -1);
    std::string extension = lower;
    g_free(lower);
    return extension;
}

constexpr std::array kVideoExtensions{
    ".mp4", ".mov", ".m4v", ".wmv", ".avi", ".mkv", ".webm", ".mpg", ".mpeg", ".asf",
};

bool isVideo(const std::filesystem::path& path) {
    std::error_code error;
    return std::find(kVideoExtensions.begin(), kVideoExtensions.end(), lowerExtension(path)) !=
        kVideoExtensions.end() && std::filesystem::is_regular_file(path, error) && !error;
}

bool onWayland() {
#ifdef GDK_WINDOWING_WAYLAND
    return GDK_IS_WAYLAND_DISPLAY(gdk_display_get_default());
#else
    return false;
#endif
}

// Adapts the shared page: what each system calls things and what it supports.
std::string platformScript() {
    return std::string(R"JS(window.fastRecordPlatform={
  engines:[['auto','Automático'],['vaapi','VA-API · AMD/Intel'],['nvenc','NVENC · NVIDIA'],['software','Software · CPU']],
  texts:{folderNote:'Pasta Vídeos',startupTitle:'Iniciar com o sistema',startupNote:'Abre o Fast Record ao entrar na sessão'},
  revealPlace:'na pasta',
  hidden:['updateField')JS") +
        // Wayland does not let apps keep themselves above others.
        (onWayland() ? ",'pin'" : "") + "]};";
}

// Runs a function on the interface thread.
void post(std::function<void()> function) {
    g_idle_add_full(
        G_PRIORITY_DEFAULT,
        +[](gpointer data) -> gboolean {
            (*static_cast<std::function<void()>*>(data))();
            return G_SOURCE_REMOVE;
        },
        new std::function<void()>(std::move(function)),
        +[](gpointer data) { delete static_cast<std::function<void()>*>(data); });
}

std::string engineId(recording::EncoderEngine engine) {
    switch (engine) {
    case recording::EncoderEngine::Vaapi: return "vaapi";
    case recording::EncoderEngine::Nvenc: return "nvenc";
    case recording::EncoderEngine::Software: return "software";
    default: return "auto";
    }
}

// Runs a file dialog and returns the chosen path, or empty.
std::filesystem::path runFileDialog(
    GtkWidget* parent,
    const char* title,
    GtkFileChooserAction action,
    const char* accept,
    const std::function<void(GtkFileChooser*)>& configure) {
    GtkFileChooserNative* dialog = gtk_file_chooser_native_new(
        title, GTK_WINDOW(parent), action, accept, "Cancelar");
    configure(GTK_FILE_CHOOSER(dialog));
    std::filesystem::path path;
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        if (gchar* file = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog))) {
            path = file;
            g_free(file);
        }
    }
    g_object_unref(dialog);
    return path;
}

void addFilter(GtkFileChooser* chooser, const char* name, const std::vector<std::string>& patterns) {
    GtkFileFilter* filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, name);
    for (const auto& pattern : patterns) {
        gtk_file_filter_add_pattern(filter, pattern.c_str());
    }
    gtk_file_chooser_add_filter(chooser, filter);
}

} // namespace

App::App() = default;
App::~App() = default;

int App::run(int argc, char** argv) {
    // A second launch reaches the running instance through "command-line".
    m_application = gtk_application_new(kApplicationId, G_APPLICATION_HANDLES_COMMAND_LINE);
    g_signal_connect(
        m_application, "startup",
        G_CALLBACK(+[](GApplication*, gpointer data) { static_cast<App*>(data)->initialize(); }),
        this);
    g_signal_connect(
        m_application, "shutdown",
        G_CALLBACK(+[](GApplication*, gpointer data) { static_cast<App*>(data)->shutdown(); }),
        this);
    g_signal_connect(
        m_application, "command-line",
        G_CALLBACK(+[](GApplication*, GApplicationCommandLine* line, gpointer data) -> gint {
            gint count = 0;
            gchar** arguments = g_application_command_line_get_arguments(line, &count);
            const bool startup =
                g_strv_contains(const_cast<const gchar* const*>(arguments), "--startup");
            g_strfreev(arguments);
            auto* app = static_cast<App*>(data);
            if (!startup) {
                app->showWindow();
            } else if (!g_application_command_line_get_is_remote(line)) {
                // Panels take a moment to pick up the tray icon at login.
                g_timeout_add_seconds(5, +[](gpointer user) -> gboolean {
                    auto* self = static_cast<App*>(user);
                    if (self->m_tray && !self->m_tray->visible() &&
                        !gtk_widget_get_visible(self->m_window)) {
                        gtk_window_iconify(GTK_WINDOW(self->m_window));
                        gtk_widget_show_all(self->m_window);
                    }
                    return G_SOURCE_REMOVE;
                }, app);
            }
            return 0;
        }),
        this);
    const int status = g_application_run(G_APPLICATION(m_application), argc, argv);
    g_clear_object(&m_application);
    return status;
}

void App::initialize() {
    m_settings = loadAppSettings();
    m_recorder.setEngine(m_settings.engine);
    updateEngineStatus();
    std::error_code error;
    if (m_settings.startWithWindows) {
        // Removed outside the app, or the executable moved.
        m_settings.startWithWindows =
            std::filesystem::exists(autostartFile(), error) &&
            setAutostart(true, currentExecutable());
        saveSettings();
    }
    m_transcription.status = transcription::modelAvailable(m_settings.transcriptionModel)
        ? L"Modelo Whisper " + std::wstring(transcription::modelPresentation(
              m_settings.transcriptionModel).name) + L" pronto."
        : L"Instale o modelo Whisper escolhido para transcrever.";
    refreshRecordings();
    createWindow();

    TrayActions actions;
    actions.show = [this] { showWindow(); };
    actions.toggleRecording = [this] { toggleRecording(); };
    actions.togglePause = [this] { togglePause(); };
    actions.openFolder = [this] { openRecordingsFolder(); };
    actions.about = [this] { showAbout(); };
    actions.quit = [this] { g_application_quit(G_APPLICATION(m_application)); };
    m_tray = std::make_unique<Tray>(std::move(actions));

    m_timer = g_timeout_add(250, +[](gpointer data) -> gboolean {
        static_cast<App*>(data)->handleTimer();
        return G_SOURCE_CONTINUE;
    }, this);
    // Logging out or Ctrl+C must still finish the video that is being recorded.
    for (const int signal : {SIGINT, SIGTERM, SIGHUP}) {
        g_unix_signal_add(signal, +[](gpointer data) -> gboolean {
            g_application_quit(G_APPLICATION(static_cast<App*>(data)->m_application));
            return G_SOURCE_CONTINUE;
        }, this);
    }
    // Keeps running in the tray while the window is hidden.
    g_application_hold(G_APPLICATION(m_application));
}

void App::shutdown() {
    if (m_timer != 0) {
        g_source_remove(m_timer);
        m_timer = 0;
    }
    if (m_transcriptionThread.joinable()) {
        m_transcriptionThread.request_stop();
        m_transcriptionThread.join();
    }
    if (m_recorder.isRecording()) {
        m_recorder.stop();
    }
    m_pendingSession.reset();
    m_replacedSession.reset();
    m_session.reset();
    m_tray.reset();
    m_webView.reset();
    if (m_window != nullptr) {
        gtk_widget_destroy(m_window);
        m_window = nullptr;
    }
}

void App::createWindow() {
    m_window = gtk_application_window_new(m_application);
    GtkWindow* window = GTK_WINDOW(m_window);
    gtk_window_set_title(window, "Fast Record");
    gtk_window_set_icon_name(window, kApplicationId);
    gtk_window_set_decorated(window, FALSE);
    gtk_window_set_resizable(window, FALSE);
    gtk_window_set_keep_above(window, m_settings.alwaysOnTop);
    if (GdkVisual* visual = gdk_screen_get_rgba_visual(gtk_widget_get_screen(m_window))) {
        gtk_widget_set_visual(m_window, visual);
        gtk_widget_set_app_paintable(m_window, TRUE);
    }
    g_signal_connect(
        m_window, "delete-event",
        G_CALLBACK(+[](GtkWidget*, GdkEvent*, gpointer data) -> gboolean {
            static_cast<App*>(data)->hideWindow();
            return TRUE;
        }),
        this);

    std::string page = encodeUtf8(ui::kAppPage);
    const std::string token = "__FASTRECORD_VERSION__";
    if (const auto position = page.find(token); position != std::string::npos) {
        page.replace(position, token.size(), encodeUtf8(FASTRECORD_VERSION));
    }
    m_webView = std::make_unique<WebView>(
        page, platformScript(),
        [this](const std::string& message) { handleMessage(message); },
        [this](const std::vector<std::string>& paths) { acceptVideo(paths); });
    gtk_widget_set_size_request(m_webView->widget(), kWindowWidth, kWindowHeight);
    gtk_container_add(GTK_CONTAINER(m_window), m_webView->widget());
    gtk_widget_show(m_webView->widget());
}

void App::showWindow() {
    if (!onWayland() && !gtk_widget_get_visible(m_window)) {
        // X11 only: dock beside the panel, as on Windows. Wayland places windows itself.
        GdkRectangle area{};
        GdkDisplay* display = gdk_display_get_default();
        GdkMonitor* monitor = gdk_display_get_primary_monitor(display);
        if (monitor == nullptr) {
            monitor = gdk_display_get_monitor(display, 0);
        }
        if (monitor != nullptr) {
            gdk_monitor_get_workarea(monitor, &area);
            gtk_window_move(
                GTK_WINDOW(m_window), area.x + area.width - kWindowWidth - 18,
                area.y + area.height - kWindowHeight - 14);
        }
    }
    gtk_widget_show(m_window);
    gtk_window_deiconify(GTK_WINDOW(m_window));
    gtk_window_present(GTK_WINDOW(m_window));
}

void App::hideWindow() {
    // Without a tray icon a hidden window would be lost; keep it in the dock.
    if (m_tray && m_tray->visible()) {
        gtk_widget_hide(m_window);
    } else {
        gtk_window_iconify(GTK_WINDOW(m_window));
    }
}

void App::showAbout() {
    GtkWidget* dialog = gtk_message_dialog_new(
        GTK_WINDOW(m_window), GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
        "Fast Record %s", encodeUtf8(FASTRECORD_VERSION).c_str());
    gtk_message_dialog_format_secondary_text(
        GTK_MESSAGE_DIALOG(dialog), "Gravador rápido de tela para Linux.\n\n%s",
        m_engineStatus.c_str());
    gtk_window_set_title(GTK_WINDOW(dialog), "Sobre o Fast Record");
    g_signal_connect(dialog, "response", G_CALLBACK(gtk_widget_destroy), nullptr);
    gtk_window_present(GTK_WINDOW(dialog));
}

void App::notify(const std::string& message) {
    GNotification* notification = g_notification_new("Fast Record");
    g_notification_set_body(notification, message.c_str());
    g_application_send_notification(G_APPLICATION(m_application), "status", notification);
    g_object_unref(notification);
}

void App::showStartError(const std::string& message) {
    notify(message);
    syncInterface();
    m_webView->executeScript(
        "window.fastRecord&&window.fastRecord.showStartError(" + quote(message) + ");");
}

void App::handleTimer() {
    if (m_recorder.hasFinished()) {
        stopRecording();
    } else if (m_recorder.isRecording()) {
        if (m_replacedSession && m_retarget && m_retarget->settled()) {
            m_replacedSession.reset();
        }
        syncInterface();
    }
}

void App::saveSettings() {
    m_settings.engine = m_recorder.engine();
    saveAppSettings(m_settings);
}

void App::handleMessage(const std::string& message) {
    const auto separator = message.find(':');
    const std::string name = message.substr(0, separator);
    const std::string value =
        separator == std::string::npos ? "" : message.substr(separator + 1);
    const auto saveAndSync = [this] {
        saveSettings();
        syncInterface();
    };

    if (name == "ready") {
        m_pageReady = true;
        syncInterface();
    } else if (name == "refresh-transcription") {
        syncInterface();
    } else if (name == "transcription-model") {
        if (const auto model = transcription::modelFromId(decodeUtf8(value))) {
            selectModel(*model);
        }
    } else if (name == "choose-transcription-video") {
        chooseVideo();
    } else if (name == "download-whisper-model") {
        downloadModel();
    } else if (name == "start-transcription") {
        transcribe();
    } else if (name == "cancel-transcription") {
        cancelTranscription();
    } else if (name == "copy-transcript") {
        copyTranscript();
    } else if (name == "save-transcript-srt") {
        exportTranscript();
    } else if (name == "record") {
        startRecording();
    } else if (name == "switch-window") {
        switchWindow();
    } else if (name == "pause") {
        togglePause();
    } else if (name == "stop") {
        stopRecording();
    } else if (name == "toggle-mic") {
        m_settings.microphoneEnabled = !m_settings.microphoneEnabled;
        saveAndSync();
    } else if (name == "toggle-system-audio") {
        m_settings.systemAudioEnabled = !m_settings.systemAudioEnabled;
        saveAndSync();
    } else if (name == "toggle-start-with-windows") {
        const bool enabled = !m_settings.startWithWindows;
        if (setAutostart(enabled, currentExecutable())) {
            m_settings.startWithWindows = enabled;
        } else {
            notify("Não foi possível alterar a inicialização automática.");
        }
        saveAndSync();
    } else if (name == "forget-screen") {
        m_settings.screenRestoreToken.clear();
        saveAndSync();
    } else if (name == "open-folder") {
        openRecordingsFolder();
    } else if (name == "refresh-recordings") {
        refreshRecordings();
        syncInterface();
    } else if (name == "open-recording" || name == "show-recording") {
        openRecording(value, name == "show-recording");
    } else if (name == "pin") {
        m_settings.alwaysOnTop = !m_settings.alwaysOnTop;
        gtk_window_set_keep_above(GTK_WINDOW(m_window), m_settings.alwaysOnTop);
        saveAndSync();
    } else if (name == "minimize") {
        gtk_window_iconify(GTK_WINDOW(m_window));
    } else if (name == "hide") {
        hideWindow();
    } else if (name == "drag") {
        m_webView->beginWindowDrag(GTK_WINDOW(m_window));
    } else if (name == "engine") {
        m_recorder.setEngine(
            value == "vaapi" ? recording::EncoderEngine::Vaapi
            : value == "nvenc" ? recording::EncoderEngine::Nvenc
            : value == "software" ? recording::EncoderEngine::Software
            : recording::EncoderEngine::Automatic);
        updateEngineStatus();
        saveAndSync();
    } else if (name == "codec") {
        m_settings.codec = value == "av1"
            ? recording::VideoCodec::Av1 : recording::VideoCodec::H264;
        updateEngineStatus();
        saveAndSync();
    } else if (name == "area") {
        if (value == "monitor" || value == "window" || value == "region") {
            m_settings.captureArea = decodeUtf8(value);
        }
        saveAndSync();
    } else if (name == "bitrate") {
        const gint64 bitrate = g_ascii_strtoll(value.c_str(), nullptr, 10);
        if (bitrate > 0) {
            m_settings.bitrateMbps = static_cast<int>(std::clamp<gint64>(bitrate, 4, 80));
        }
        saveAndSync();
    } else if (name == "resolution") {
        if (value == "1280x720" || value == "1920x1080" ||
            value == "2560x1440" || value == "3840x2160") {
            m_settings.resolution = decodeUtf8(value);
        }
        saveAndSync();
    } else if (name == "fps") {
        if (value == "24" || value == "30" || value == "60" || value == "120") {
            m_settings.framesPerSecond =
                static_cast<int>(g_ascii_strtoll(value.c_str(), nullptr, 10));
        }
        saveAndSync();
    }
}

void App::toggleRecording() {
    if (m_recorder.isRecording()) {
        stopRecording();
    } else {
        startRecording();
    }
}

void App::requestScreen(SharedSource source, std::function<void()> shared) {
    GDBusConnection* bus = g_application_get_dbus_connection(G_APPLICATION(m_application));
    if (bus == nullptr) {
        showStartError("O D-Bus da sessão não está disponível.");
        return;
    }
    // Replacing a pending request also closes its picker.
    m_pendingSession = std::make_shared<ScreenCastSession>(bus);
    m_pendingSession->open(
        source,
        source == SharedSource::Monitor ? m_settings.screenRestoreToken : std::string{},
        [this, source, shared = std::move(shared)](
            ScreenCastSession::Outcome outcome, const std::string& error) {
            if (outcome != ScreenCastSession::Outcome::Shared) {
                m_pendingSession.reset();
                if (outcome == ScreenCastSession::Outcome::Failed) {
                    showStartError(error);
                }
                return;
            }
            if (source == SharedSource::Monitor) {
                m_settings.screenRestoreToken = m_pendingSession->screen().restoreToken;
                saveSettings();
            }
            shared();
        });
}

void App::startRecording() {
    if (m_recorder.isRecording() || m_choosingRegion) {
        return;
    }
    if (m_settings.captureArea == L"window") {
        requestScreen(SharedSource::Window, [this] {
            m_session = std::move(m_pendingSession);
            beginRecording(std::nullopt);
        });
    } else if (m_settings.captureArea == L"region") {
        requestScreen(SharedSource::Monitor, [this] {
            m_session = std::move(m_pendingSession);
            m_choosingRegion = true;
            // Take Fast Record out of the picture where the region is marked.
            const bool visible = gtk_widget_get_visible(m_window);
            gtk_widget_hide(m_window);
            m_windowWasHidden = !visible;
            g_timeout_add(visible ? 400 : 0, +[](gpointer data) -> gboolean {
                static_cast<App*>(data)->chooseRegion();
                return G_SOURCE_REMOVE;
            }, this);
        });
    } else {
        requestScreen(SharedSource::Monitor, [this] {
            m_session = std::move(m_pendingSession);
            beginRecording(std::nullopt);
        });
    }
}

void App::chooseRegion() {
    const auto restoreWindow = [this] {
        m_choosingRegion = false;
        if (!m_windowWasHidden) {
            showWindow();
        }
    };

    std::string error;
    GstSample* frame = nullptr;
    if (const CaptureStream stream = m_session->openStream(error); stream.remote) {
        ScreenSource source;
        if (source.start(CaptureInputs::desktop().video(stream))) {
            frame = source.pull(5s);
        }
    }
    const bool shown = frame != nullptr && selectRegion(
        frame, m_session->screen(), [this, restoreWindow](std::optional<CaptureRegion> region) {
            restoreWindow();
            if (region) {
                beginRecording(region);
            } else {
                m_session.reset();
                syncInterface();
            }
        });
    if (frame != nullptr) {
        gst_sample_unref(frame);
    }
    if (!shown) {
        restoreWindow();
        m_session.reset();
        showStartError(error.empty() ? "Não foi possível mostrar a tela para marcar a região." : error);
    }
}

void App::beginRecording(const std::optional<CaptureRegion>& region) {
    recording::RecordingSettings settings;
    std::string error;
    settings.target.stream = m_session->openStream(error);
    if (!settings.target.stream.remote) {
        m_session.reset();
        showStartError(error);
        return;
    }
    if (region) {
        settings.target.kind = recording::CaptureTargetKind::SelectedRegion;
        settings.captureRegion = *region;
    } else if (m_settings.captureArea == L"window") {
        settings.target.kind = recording::CaptureTargetKind::SelectedWindow;
        m_retarget = std::make_shared<CaptureRetarget>();
        settings.retarget = m_retarget;
    } else {
        settings.target.kind = recording::CaptureTargetKind::SelectedMonitor;
    }
    std::sscanf(
        encodeUtf8(m_settings.resolution).c_str(), "%ux%u", &settings.width, &settings.height);
    settings.outputDirectory = recordingsDirectory();
    settings.framesPerSecond = static_cast<std::uint32_t>(m_settings.framesPerSecond);
    settings.bitrateMbps = static_cast<std::uint32_t>(m_settings.bitrateMbps);
    settings.codec = m_settings.codec;
    settings.captureSystemAudio = m_settings.systemAudioEnabled;
    settings.captureMicrophone = m_settings.microphoneEnabled;

    const auto result = m_recorder.start(settings);
    if (!result.success) {
        m_retarget.reset();
        m_session.reset();
        showStartError(encodeUtf8(result.message));
        return;
    }
    m_elapsed = {};
    m_resumedAt = std::chrono::steady_clock::now();
    watchSession();
    syncInterface();
    updateTray();
}

void App::watchSession() {
    // The desktop also has its own "stop sharing" button.
    m_session->onClosed([this] { post([this] { stopRecording(); }); });
}

void App::switchWindow() {
    if (!m_recorder.isRecording() || !m_retarget) {
        return;
    }
    requestScreen(SharedSource::Window, [this] {
        std::string error;
        const CaptureStream stream = m_pendingSession->openStream(error);
        if (!m_recorder.isRecording() || !m_retarget || !stream.remote) {
            m_pendingSession.reset();
            return;
        }
        m_retarget->request(stream);
        m_session->onClosed({});
        m_replacedSession = std::move(m_session);
        m_session = std::move(m_pendingSession);
        watchSession();
    });
}

void App::togglePause() {
    if (!m_recorder.isRecording()) {
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    const auto result = m_recorder.isPaused() ? m_recorder.resume() : m_recorder.pause();
    if (!result.success) {
        notify(encodeUtf8(result.message));
    } else if (m_recorder.isPaused()) {
        m_elapsed += now - m_resumedAt;
    } else {
        m_resumedAt = now;
    }
    syncInterface();
}

void App::stopRecording() {
    if (!m_recorder.isRecording()) {
        return;
    }
    const auto result = m_recorder.stop();
    const auto output = m_recorder.outputPath();
    m_retarget.reset();
    m_pendingSession.reset();
    m_replacedSession.reset();
    m_session.reset();

    std::error_code error;
    const bool saved = std::filesystem::file_size(output, error) > 0 && !error &&
        mp4DurationSeconds(output) > 0;
    std::string message = result.success ? "" : encodeUtf8(result.message);
    if (saved) {
        message += (message.empty() ? "" : " ") +
            std::string("Vídeo salvo em ") + output.filename().string();
    }
    notify(message.empty() ? "Gravação finalizada." : message);
    refreshRecordings();
    syncInterface();
}

std::uint64_t App::elapsedSeconds() const {
    auto elapsed = m_elapsed;
    if (m_recorder.isRecording() && !m_recorder.isPaused()) {
        elapsed += std::chrono::steady_clock::now() - m_resumedAt;
    }
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(elapsed).count());
}

void App::updateEngineStatus() {
    m_engineStatus = describeEngine();
}

std::string App::describeEngine() const {
    const char* codec = m_settings.codec == recording::VideoCodec::Av1 ? "AV1" : "H.264";
    const auto encoder = selectEncoder(m_recorder.engine(), m_settings.codec);
    if (!encoder) {
        return missingEncoderHelp(m_recorder.engine(), m_settings.codec);
    }
    if (encoder->hardware) {
        return std::string(codec) + " pela GPU com " + encoder->label + ".";
    }
    return std::string(codec) + " pela CPU com " + encoder->label +
        (m_recorder.engine() == recording::EncoderEngine::Automatic
             ? "; nenhum encoder de GPU disponível para este codec." : ".");
}

void App::syncInterface() {
    updateTray();
    if (!m_pageReady) {
        return;
    }

    std::string transcription;
    {
        std::scoped_lock lock(m_transcriptionMutex);
        const auto& model = transcription::modelPresentation(m_settings.transcriptionModel);
        std::string readyModels;
        for (const auto& entry : transcription::kModelCatalog) {
            if (transcription::modelAvailable(entry.model)) {
                readyModels += (readyModels.empty() ? "" : ",") + quote(entry.id);
            }
        }
        std::string segments;
        for (const auto& segment : m_transcription.segments) {
            segments += (segments.empty() ? "{startMs:" : ",{startMs:") +
                std::to_string(segment.startMilliseconds) +
                ",endMs:" + std::to_string(segment.endMilliseconds) +
                ",text:" + quote(segment.text) + "}";
        }
        transcription = "{modelId:" + quote(model.id) +
            ",modelReady:" + boolean(transcription::modelAvailable(model.model)) +
            ",readyModels:[" + readyModels + "],busy:" + boolean(m_transcription.busy) +
            ",progress:" + std::to_string(m_transcription.progress) +
            ",status:" + quote(m_transcription.status) +
            ",videoPath:" + quote(m_transcription.video.string()) +
            ",videoName:" + quote(m_transcription.video.filename().string()) +
            ",segments:[" + segments + "]}";
    }

    // The portal does not tell which window was shared, so there is no title.
    const std::string target = m_recorder.isRecording() && m_retarget
        ? "{title:\"Janela escolhida\",app:\"\",icon:\"\",closed:false}" : "null";
    m_webView->executeScript(
        std::string("window.fastRecord&&window.fastRecord.setState({recording:") +
        boolean(m_recorder.isRecording()) +
        ",paused:" + boolean(m_recorder.isPaused()) +
        ",microphone:" + boolean(m_settings.microphoneEnabled) +
        ",systemAudio:" + boolean(m_settings.systemAudioEnabled) +
        ",pinned:" + boolean(m_settings.alwaysOnTop) +
        ",startWithWindows:" + boolean(m_settings.startWithWindows) +
        ",savedScreen:" + boolean(!m_settings.screenRestoreToken.empty()) +
        ",elapsedSeconds:" + std::to_string(elapsedSeconds()) +
        ",bitrate:" + std::to_string(m_settings.bitrateMbps) +
        ",resolution:" + quote(m_settings.resolution) +
        ",fps:\"" + std::to_string(m_settings.framesPerSecond) +
        "\",engine:\"" + engineId(m_recorder.engine()) +
        "\",codec:\"" + (m_settings.codec == recording::VideoCodec::Av1 ? "av1" : "h264") +
        "\",area:" + quote(m_settings.captureArea) +
        ",monitors:[],target:" + target +
        ",recordings:" + m_recordingsJson +
        ",transcription:" + transcription +
        ",capability:" + quote(m_engineStatus) + "});");
}

void App::updateTray() {
    if (!m_tray) {
        return;
    }
    if (m_recorder.isPaused()) {
        m_tray->setState(TrayState::Paused, "Fast Record - pausado");
    } else if (m_recorder.isRecording()) {
        m_tray->setState(TrayState::Recording, "Fast Record - gravando");
    } else {
        m_tray->setState(TrayState::Idle, "Fast Record - pronto");
    }
}

void App::refreshRecordings() {
    std::string json;
    for (const auto& file : listRecordings(recordingsDirectory())) {
        json += (json.empty() ? "{name:" : ",{name:") + quote(file.path.filename().string()) +
            ",path:" + quote(file.path.string()) +
            ",size:" + quote(formatSize(file.size)) +
            ",duration:" + quote(formatDuration(file.durationSeconds)) +
            ",time:" + quote(formatDate(file.modified)) + "}";
    }
    m_recordingsJson = "[" + json + "]";
}

void App::openRecordingsFolder() {
    const auto directory = recordingsDirectory();
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error) {
        notify("Não foi possível criar a pasta de gravações.");
        return;
    }
    GdkAppLaunchContext* context = launchContext();
    openPath(directory, G_APP_LAUNCH_CONTEXT(context), [this] { notify(kFileManagerFailure); });
    g_object_unref(context);
}

GdkAppLaunchContext* App::launchContext() const {
    GdkAppLaunchContext* context =
        gdk_display_get_app_launch_context(gtk_widget_get_display(m_window));
    gdk_app_launch_context_set_timestamp(context, gtk_get_current_event_time());
    return context;
}

void App::openRecording(const std::string& path, bool reveal) {
    // The page may only open what the list offers.
    const std::filesystem::path file(path);
    std::error_code error;
    if (lowerExtension(file) != ".mp4" ||
        !std::filesystem::equivalent(file.parent_path(), recordingsDirectory(), error) || error ||
        !std::filesystem::is_regular_file(file, error) || error) {
        return;
    }
    GdkAppLaunchContext* context = launchContext();
    if (reveal) {
        revealFile(
            file, G_APP_LAUNCH_CONTEXT(context), [this] { notify(kFileManagerFailure); });
    } else {
        openPath(file, G_APP_LAUNCH_CONTEXT(context), [this] {
            notify("O reprodutor de vídeo não respondeu. Feche-o e tente novamente.");
        });
    }
    g_object_unref(context);
}

void App::setTranscriptionStatus(const std::wstring& status) {
    {
        std::scoped_lock lock(m_transcriptionMutex);
        m_transcription.status = status;
    }
    syncInterface();
}

void App::chooseVideo() {
    {
        std::scoped_lock lock(m_transcriptionMutex);
        if (m_transcription.busy) {
            return;
        }
    }
    const auto path = runFileDialog(
        m_window, "Escolher vídeo", GTK_FILE_CHOOSER_ACTION_OPEN, "Abrir",
        [](GtkFileChooser* chooser) {
            std::vector<std::string> patterns;
            for (const char* extension : kVideoExtensions) {
                patterns.push_back(std::string("*") + extension);
            }
            addFilter(chooser, "Vídeos", patterns);
            addFilter(chooser, "Todos os arquivos", {"*"});
        });
    if (!path.empty()) {
        acceptVideo({path.string()});
    }
}

void App::acceptVideo(const std::vector<std::string>& paths) {
    {
        std::scoped_lock lock(m_transcriptionMutex);
        if (m_transcription.busy) {
            return;
        }
        if (paths.size() != 1) {
            m_transcription.status = paths.empty()
                ? L"Nenhum arquivo foi recebido."
                : L"Solte um vídeo por vez para transcrevê-lo.";
        } else if (!isVideo(paths.front())) {
            m_transcription.status = L"Esse arquivo não parece ser um vídeo compatível.";
        } else {
            m_transcription.video = paths.front();
            m_transcription.segments.clear();
            m_transcription.progress = 0;
            m_transcription.status = transcription::modelAvailable(m_settings.transcriptionModel)
                ? L"Vídeo escolhido. Você já pode iniciar a transcrição."
                : L"Vídeo escolhido. Baixe o Whisper para habilitar a transcrição.";
        }
    }
    syncInterface();
}

void App::selectModel(transcription::Model model) {
    {
        std::scoped_lock lock(m_transcriptionMutex);
        if (m_transcription.busy || m_settings.transcriptionModel == model) {
            return;
        }
        m_settings.transcriptionModel = model;
        const std::wstring name(transcription::modelPresentation(model).name);
        m_transcription.status = transcription::modelAvailable(model)
            ? L"Modelo " + name + L" instalado neste PC."
            : L"Modelo " + name + L" selecionado. Baixe-o para transcrever.";
    }
    saveSettings();
    syncInterface();
}

transcription::ProgressCallback App::transcriptionProgress() {
    return [this](int percent, const std::wstring& status) {
        {
            std::scoped_lock lock(m_transcriptionMutex);
            if (m_transcription.progress == percent && m_transcription.status == status) {
                return;
            }
            m_transcription.progress = percent;
            m_transcription.status = status;
        }
        post([this] { syncInterface(); });
    };
}

void App::runTranscriptionTask(
    const std::wstring& status, std::function<void(std::stop_token)> task) {
    {
        std::scoped_lock lock(m_transcriptionMutex);
        m_transcription.busy = true;
        m_transcription.progress = 0;
        m_transcription.status = status;
    }
    // Assigning joins the previous task, which already finished.
    m_transcriptionThread = std::jthread([this, task = std::move(task)](std::stop_token token) {
        std::wstring failure;
        try {
            task(token);
        } catch (const std::bad_alloc&) {
            failure = L"Não há memória suficiente para esta tarefa.";
        } catch (const std::exception&) {
            failure = L"Ocorreu um erro inesperado.";
        }
        {
            std::scoped_lock lock(m_transcriptionMutex);
            m_transcription.busy = false;
            if (!failure.empty()) {
                m_transcription.status = failure;
            }
        }
        post([this] { syncInterface(); });
    });
    syncInterface();
}

void App::downloadModel() {
    const auto model = m_settings.transcriptionModel;
    {
        std::scoped_lock lock(m_transcriptionMutex);
        if (m_transcription.busy || transcription::modelAvailable(model)) {
            return;
        }
    }
    runTranscriptionTask(
        L"Preparando o download do modelo Whisper…", [this, model](std::stop_token token) {
            std::wstring error;
            const bool success =
                transcription::downloadModel(model, token, transcriptionProgress(), error);
            std::scoped_lock lock(m_transcriptionMutex);
            m_transcription.status = success
                ? L"Modelo " + std::wstring(transcription::modelPresentation(model).name) +
                    L" pronto. A transcrição fica neste PC."
                : error;
        });
}

void App::transcribe() {
    const auto model = m_settings.transcriptionModel;
    std::filesystem::path video;
    {
        std::scoped_lock lock(m_transcriptionMutex);
        if (m_transcription.busy) {
            return;
        }
        video = m_transcription.video;
        m_transcription.segments.clear();
    }
    if (video.empty()) {
        setTranscriptionStatus(L"Escolha ou arraste um vídeo primeiro.");
        return;
    }
    runTranscriptionTask(
        L"Preparando a transcrição…", [this, model, video](std::stop_token token) {
            std::vector<transcription::Segment> segments;
            std::wstring error;
            if (!transcription::transcribeVideo(
                    model, video, token, transcriptionProgress(), segments, error)) {
                std::scoped_lock lock(m_transcriptionMutex);
                m_transcription.status = error;
                return;
            }
            const auto subtitle = transcription::srtPathForVideo(video);
            const bool saved = transcription::saveTranscriptSrt(subtitle, segments, error);
            std::scoped_lock lock(m_transcriptionMutex);
            m_transcription.status = saved
                ? L"Concluída · " + std::to_wstring(segments.size()) + L" trechos · SRT salvo: " +
                    decodeUtf8(subtitle.filename().string())
                : L"Transcrição concluída, mas o SRT não foi salvo: " + error;
            m_transcription.segments = std::move(segments);
        });
}

void App::cancelTranscription() {
    {
        std::scoped_lock lock(m_transcriptionMutex);
        if (!m_transcription.busy) {
            return;
        }
        m_transcription.status = L"Cancelando…";
    }
    m_transcriptionThread.request_stop();
    syncInterface();
}

void App::copyTranscript() {
    std::string text;
    {
        std::scoped_lock lock(m_transcriptionMutex);
        text = encodeUtf8(transcription::formatPlainText(m_transcription.segments));
    }
    if (text.empty()) {
        return;
    }
    gtk_clipboard_set_text(
        gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), text.c_str(), static_cast<gint>(text.size()));
    setTranscriptionStatus(L"Texto copiado para a área de transferência.");
}

void App::exportTranscript() {
    std::vector<transcription::Segment> segments;
    std::string name = "transcricao.srt";
    {
        std::scoped_lock lock(m_transcriptionMutex);
        segments = m_transcription.segments;
        if (!m_transcription.video.empty()) {
            name = m_transcription.video.stem().string() + ".srt";
        }
    }
    if (segments.empty()) {
        return;
    }
    const auto path = runFileDialog(
        m_window, "Exportar legenda", GTK_FILE_CHOOSER_ACTION_SAVE, "Salvar",
        [&name](GtkFileChooser* chooser) {
            addFilter(chooser, "Legenda SubRip (*.srt)", {"*.srt"});
            gtk_file_chooser_set_current_name(chooser, name.c_str());
            gtk_file_chooser_set_do_overwrite_confirmation(chooser, TRUE);
        });
    if (path.empty()) {
        return;
    }
    std::wstring error;
    const bool saved = transcription::saveTranscriptSrt(path, segments, error);
    setTranscriptionStatus(saved ? L"Legenda SRT salva." : error);
}

} // namespace fastrecord::linux_desktop
