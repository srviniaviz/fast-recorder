#pragma once

#include "linux/Encoders.h"
#include "linux/FrameComposer.h"
#include "linux/RecordingTimeline.h"
#include "linux/ScreenSource.h"
#include "recording/RecordingBackend.h"

#include <gst/gst.h>

#include <atomic>
#include <condition_variable>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace fastrecord::linux_desktop {

// GStreamer descriptions of the inputs. Tests replace them with generated
// video and audio, so they run without a desktop or a sound server.
struct CaptureInputs {
    std::function<std::string(const CaptureStream&)> video;
    std::string microphone;
    std::string systemAudio;

    static CaptureInputs desktop();
};

// Records a PipeWire stream and PulseAudio-compatible sources to MP4.
//
// A worker sends one composed frame per tick to the encoder, repeating the last
// one while the screen is still. That keeps the frame rate constant and lets
// the captured window change without touching the file.
class GstBackend final : public recording::IRecordingBackend {
public:
    explicit GstBackend(CaptureInputs inputs = CaptureInputs::desktop());
    ~GstBackend() override;

    bool start(const recording::RecordingSettings& settings, std::wstring& error) override;
    bool pause(std::wstring& error) override;
    bool resume(std::wstring& error) override;
    bool stop(std::wstring& error) override;
    std::filesystem::path outputPath() const override { return m_outputPath; }
    bool running() const noexcept override { return m_running; }

    const std::string& encoderElement() const noexcept { return m_encoderElement; }

private:
    bool startWithEncoder(const VideoEncoder& encoder, std::string& error);
    bool buildPipeline(const VideoEncoder& encoder, std::string& error);
    void run();
    void pushFrame(std::uint64_t index);
    // Error reported by the recording pipeline, or empty.
    std::string pipelineError(GstClockTime timeout = 0);
    std::uint64_t runningTime() const;
    void finishWorker();
    void releasePipeline();
    void releaseAll();

    CaptureInputs m_inputs;
    recording::RecordingSettings m_settings;
    std::filesystem::path m_outputPath;
    std::string m_encoderElement;

    std::unique_ptr<ScreenSource> m_source;
    std::unique_ptr<FrameComposer> m_composer;
    GstSample* m_firstSample{nullptr};
    GstBuffer* m_frame{nullptr};

    GstElement* m_pipeline{nullptr};
    GstElement* m_videoInput{nullptr};
    std::unique_ptr<RecordingTimeline> m_timeline;

    std::thread m_worker;
    std::mutex m_mutex;
    std::condition_variable m_wake;
    bool m_stopRequested{false};
    // Written by the worker and read after it ends.
    std::string m_failure;
    bool m_pipelineBroken{false};
    std::atomic<bool> m_encoded{false};
    std::atomic<bool> m_running{false};
};

} // namespace fastrecord::linux_desktop
