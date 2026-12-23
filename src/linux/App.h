#pragma once

#include "app/AppSettings.h"
#include "linux/ScreenCastPortal.h"
#include "linux/Tray.h"
#include "linux/WebView.h"
#include "recording/RecorderController.h"
#include "transcription/TranscriptionService.h"

#include <gtk/gtk.h>

#include <chrono>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace fastrecord::linux_desktop {

// Linux counterpart of AppController: owns the window, the tray and the
// recording, and answers the messages of the shared page (ui/AppPage.h).
class App final {
public:
    App();
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    int run(int argc, char** argv);

private:
    void initialize();
    void shutdown();
    void createWindow();
    void showWindow();
    void hideWindow();
    void showAbout();
    void notify(const std::string& message);
    void showStartError(const std::string& message);

    void handleMessage(const std::string& message);
    void handleTimer();
    void syncInterface();
    void updateTray();
    void saveSettings();

    void toggleRecording();
    void startRecording();
    void switchWindow();
    // Asks the desktop for a screen or window and then calls shared().
    void requestScreen(SharedSource source, std::function<void()> shared);
    void chooseRegion();
    void beginRecording(const std::optional<CaptureRegion>& region);
    void togglePause();
    void stopRecording();
    void watchSession();
    std::uint64_t elapsedSeconds() const;
    // Opens the encoder devices, so it only runs when the choice changes.
    void updateEngineStatus();
    std::string describeEngine() const;
    void refreshRecordings();
    void openRecordingsFolder();
    GdkAppLaunchContext* launchContext() const;
    void openRecording(const std::string& path, bool reveal);

    void chooseVideo();
    void acceptVideo(const std::vector<std::string>& paths);
    void selectModel(transcription::Model model);
    void downloadModel();
    void transcribe();
    void cancelTranscription();
    void copyTranscript();
    void exportTranscript();
    void runTranscriptionTask(
        const std::wstring& status, std::function<void(std::stop_token)> task);
    void setTranscriptionStatus(const std::wstring& status);
    transcription::ProgressCallback transcriptionProgress();

    struct TranscriptionState {
        bool busy{false};
        int progress{0};
        std::wstring status;
        std::filesystem::path video;
        std::vector<transcription::Segment> segments;
    };

    GtkApplication* m_application{nullptr};
    GtkWidget* m_window{nullptr};
    std::unique_ptr<WebView> m_webView;
    std::unique_ptr<Tray> m_tray;
    guint m_timer{0};
    bool m_windowWasHidden{false};
    bool m_pageReady{false};

    AppSettings m_settings;
    recording::RecorderController m_recorder;
    // The recorded screen, the one waiting for the user and the one replaced
    // by a window switch, which closes after the recorder lets it go.
    std::shared_ptr<ScreenCastSession> m_session;
    std::shared_ptr<ScreenCastSession> m_pendingSession;
    std::shared_ptr<ScreenCastSession> m_replacedSession;
    std::shared_ptr<CaptureRetarget> m_retarget;
    bool m_choosingRegion{false};
    std::chrono::steady_clock::time_point m_resumedAt{};
    std::chrono::steady_clock::duration m_elapsed{0};
    std::string m_recordingsJson{"[]"};
    std::string m_engineStatus;

    std::mutex m_transcriptionMutex;
    TranscriptionState m_transcription;
    std::jthread m_transcriptionThread;
};

} // namespace fastrecord::linux_desktop
