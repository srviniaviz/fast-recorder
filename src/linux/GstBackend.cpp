#include "linux/GstBackend.h"

#include "transcription/TranscriptFormat.h"

#include <gst/app/gstappsrc.h>

#include <algorithm>
#include <chrono>
#include <optional>
#include <system_error>
#include <vector>

namespace fastrecord::linux_desktop {

namespace {

using namespace std::chrono_literals;
using transcription::decodeUtf8;

constexpr auto kFirstFrameTimeout = 5s;
// How long start() waits for the encoder to accept the video. GPUs may refuse a
// resolution and answer quickly; CPU encoders hold frames before the first packet.
constexpr auto kHardwareCheckTimeout = 1500ms;
constexpr auto kSoftwareCheckTimeout = 200ms;
constexpr GstClockTime kFinishTimeout = 60 * GST_SECOND;
// A pipeline that already failed may never report its end.
constexpr GstClockTime kBrokenFinishTimeout = 3 * GST_SECOND;
constexpr int kAudioBitrate = 192'000;
// Frames waiting for a slow encoder; beyond this, new ones are skipped.
constexpr guint64 kMaximumPendingFrames = 8;

std::filesystem::path createOutputPath(const std::filesystem::path& directory) {
    GDateTime* now = g_date_time_new_now_local();
    gchar* stamp = g_date_time_format(now, "%Y-%m-%d %H-%M-%S");
    gchar* name = g_strdup_printf(
        "Fast Record %s-%03d.mp4", stamp, g_date_time_get_microsecond(now) / 1000);
    const std::filesystem::path path = directory / name;
    g_free(name);
    g_free(stamp);
    g_date_time_unref(now);
    return path;
}

std::string aacEncoder() {
    for (const char* name : {"fdkaacenc", "avenc_aac", "voaacenc"}) {
        if (GstElementFactory* factory = gst_element_factory_find(name)) {
            gst_object_unref(factory);
            return std::string(name) + " bitrate=" + std::to_string(kAudioBitrate);
        }
    }
    return {};
}

// Removes the pauses from the mixed audio.
GstPadProbeReturn retimeAudio(GstPad*, GstPadProbeInfo* info, gpointer data) {
    const auto* timeline = static_cast<const RecordingTimeline*>(data);
    GstBuffer* buffer = GST_PAD_PROBE_INFO_BUFFER(info);
    if (!GST_BUFFER_PTS_IS_VALID(buffer)) {
        return GST_PAD_PROBE_DROP;
    }
    const auto time = timeline->map(GST_BUFFER_PTS(buffer));
    if (!time) {
        return GST_PAD_PROBE_DROP;
    }
    buffer = gst_buffer_make_writable(buffer);
    GST_BUFFER_PTS(buffer) = *time;
    GST_BUFFER_DTS(buffer) = GST_CLOCK_TIME_NONE;
    GST_PAD_PROBE_INFO_DATA(info) = buffer;
    return GST_PAD_PROBE_OK;
}

// A muxer fed by live audio gives up on tracks that are late. Reporting its
// inputs as not live makes it wait for slow encoders instead of losing frames.
GstPadProbeReturn hideLiveLatency(GstPad*, GstPadProbeInfo* info, gpointer) {
    GstQuery* query = GST_PAD_PROBE_INFO_QUERY(info);
    if (GST_QUERY_TYPE(query) != GST_QUERY_LATENCY) {
        return GST_PAD_PROBE_OK;
    }
    gst_query_set_latency(query, FALSE, 0, GST_CLOCK_TIME_NONE);
    return GST_PAD_PROBE_HANDLED;
}

GstPadProbeReturn markEncoded(GstPad*, GstPadProbeInfo*, gpointer data) {
    *static_cast<std::atomic<bool>*>(data) = true;
    return GST_PAD_PROBE_REMOVE;
}

} // namespace

CaptureInputs CaptureInputs::desktop() {
    return {
        [](const CaptureStream& stream) {
            return "pipewiresrc fd=" + std::to_string(stream.remote ? stream.remote->fd() : -1) +
                " path=" + std::to_string(stream.nodeId) + " do-timestamp=true";
        },
        "pulsesrc client-name=\"Fast Record\" device=@DEFAULT_SOURCE@",
        "pulsesrc client-name=\"Fast Record\" device=@DEFAULT_MONITOR@",
    };
}

GstBackend::GstBackend(CaptureInputs inputs) : m_inputs(std::move(inputs)) {}

GstBackend::~GstBackend() {
    std::wstring ignored;
    stop(ignored);
    releaseAll();
}

bool GstBackend::start(const recording::RecordingSettings& settings, std::wstring& error) {
    if (m_running || m_worker.joinable()) {
        error = L"Já existe uma captura em andamento.";
        return false;
    }
    if (settings.width < 2 || settings.height < 2 || settings.width % 2 != 0 ||
        settings.height % 2 != 0 || settings.framesPerSecond == 0 || settings.bitrateMbps == 0) {
        error = L"As configurações da gravação são inválidas.";
        return false;
    }
    m_settings = settings;

    std::vector<VideoEncoder> encoders;
    for (auto& candidate : encoderCandidates(settings.engine, settings.codec)) {
        if (encoderWorks(candidate.element)) {
            encoders.push_back(std::move(candidate));
        }
    }
    if (encoders.empty()) {
        error = decodeUtf8(missingEncoderHelp(settings.engine, settings.codec));
        return false;
    }

    std::error_code directoryError;
    std::filesystem::create_directories(settings.outputDirectory, directoryError);
    if (settings.outputDirectory.empty() || directoryError) {
        error = L"Não foi possível criar a pasta de gravações.";
        return false;
    }

    m_source = std::make_unique<ScreenSource>();
    if (m_source->start(m_inputs.video(settings.target.stream))) {
        const auto deadline = std::chrono::steady_clock::now() + kFirstFrameTimeout;
        while (m_firstSample == nullptr && !m_source->ended() &&
            std::chrono::steady_clock::now() < deadline) {
            m_firstSample = m_source->pull(100ms);
        }
    }
    if (m_firstSample == nullptr) {
        releaseAll();
        error = L"A tela compartilhada não enviou nenhuma imagem. "
                L"Confira se o PipeWire e o plugin pipewire-gstreamer estão instalados.";
        return false;
    }

    std::string failure;
    for (const auto& encoder : encoders) {
        if (startWithEncoder(encoder, failure)) {
            error.clear();
            return true;
        }
    }
    releaseAll();
    error = decodeUtf8(failure);
    return false;
}

bool GstBackend::startWithEncoder(const VideoEncoder& encoder, std::string& error) {
    m_encoderElement = encoder.element;
    m_outputPath = createOutputPath(m_settings.outputDirectory);
    m_timeline = std::make_unique<RecordingTimeline>();
    // The file starts with the first frame, not when the devices open.
    m_timeline->pause(0);
    m_encoded = false;
    m_pipelineBroken = false;
    m_failure.clear();
    m_stopRequested = false;

    bool started = buildPipeline(encoder, error);
    if (started) {
        gst_element_set_state(m_pipeline, GST_STATE_PLAYING);
        started = gst_element_get_state(m_pipeline, nullptr, nullptr, 5 * GST_SECOND) !=
            GST_STATE_CHANGE_FAILURE;
        error = pipelineError();
        if (!started && error.empty()) {
            error = "Não foi possível iniciar a gravação.";
        }
        started = error.empty();
    }
    if (started) {
        m_running = true;
        m_worker = std::thread([this] { run(); });
        const auto deadline = std::chrono::steady_clock::now() +
            (encoder.hardware ? kHardwareCheckTimeout : kSoftwareCheckTimeout);
        while (m_running && !m_encoded && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(10ms);
        }
        if (m_running) {
            return true;
        }
        finishWorker();
        error = m_failure;
    }

    releasePipeline();
    std::error_code ignored;
    std::filesystem::remove(m_outputPath, ignored);
    m_outputPath.clear();
    return false;
}

bool GstBackend::buildPipeline(const VideoEncoder& encoder, std::string& error) {
    const bool av1 = m_settings.codec == recording::VideoCodec::Av1;
    std::string description =
        "appsrc name=video format=time ! " + encoder.element + " name=encoder ! " +
        (av1 ? "av1parse" : "h264parse") +
        " ! queue name=video-packets max-size-buffers=0 max-size-bytes=0 max-size-time=0 ! mux. "
        "mp4mux name=mux ! filesink name=file async=false sync=false ";

    const bool audio = m_settings.captureMicrophone || m_settings.captureSystemAudio;
    if (audio) {
        const std::string encoderDescription = aacEncoder();
        if (encoderDescription.empty()) {
            error = "Nenhum encoder AAC foi encontrado. Instale gstreamer1-plugins-bad-free "
                    "ou desligue o microfone e o áudio do PC.";
            return false;
        }
        const std::string format = "audio/x-raw,format=F32LE,rate=48000,channels=2";
        description +=
            "audiomixer name=mixer ! " + format + " ! queue ! audioconvert ! " +
            encoderDescription +
            " ! aacparse ! queue name=audio-packets max-size-buffers=0 max-size-bytes=0 "
            "max-size-time=0 ! mux. ";
        const auto addSource = [&](const std::string& source, const char* name) {
            description += source + " name=" + name +
                " ! queue ! audioconvert ! audioresample ! " + format + " ! mixer. ";
        };
        if (m_settings.captureMicrophone) {
            addSource(m_inputs.microphone, "microphone");
        }
        if (m_settings.captureSystemAudio) {
            addSource(m_inputs.systemAudio, "system-audio");
        }
    }

    GError* parseError = nullptr;
    m_pipeline = gst_parse_launch_full(
        description.c_str(), nullptr, GST_PARSE_FLAG_FATAL_ERRORS, &parseError);
    if (m_pipeline == nullptr) {
        error = std::string("Falta um componente do GStreamer: ") +
            (parseError != nullptr ? parseError->message : "erro desconhecido");
        g_clear_error(&parseError);
        return false;
    }

    // Video and audio share the system clock, whatever the sound card does.
    GstClock* clock = gst_system_clock_obtain();
    gst_pipeline_use_clock(GST_PIPELINE(m_pipeline), clock);
    gst_object_unref(clock);

    const auto element = [this](const char* name) {
        return gst_bin_get_by_name(GST_BIN(m_pipeline), name);
    };
    const auto probe = [&](const char* name, GstPadProbeType type,
                           GstPadProbeCallback callback, gpointer data) {
        GstElement* owner = element(name);
        GstPad* pad = gst_element_get_static_pad(owner, "src");
        gst_pad_add_probe(pad, type, callback, data, nullptr);
        gst_object_unref(pad);
        gst_object_unref(owner);
    };

    GstElement* file = element("file");
    g_object_set(file, "location", m_outputPath.c_str(), nullptr);
    gst_object_unref(file);

    GstElement* videoEncoder = element("encoder");
    configureEncoder(
        videoEncoder, encoder.element, m_settings.bitrateMbps, m_settings.framesPerSecond);
    gst_object_unref(videoEncoder);

    m_composer = std::make_unique<FrameComposer>(
        encoder.hardware ? GST_VIDEO_FORMAT_NV12 : GST_VIDEO_FORMAT_I420,
        static_cast<int>(m_settings.width),
        static_cast<int>(m_settings.height),
        static_cast<int>(m_settings.framesPerSecond));
    m_videoInput = element("video");
    gst_app_src_set_caps(GST_APP_SRC(m_videoInput), m_composer->caps());

    probe("encoder", GST_PAD_PROBE_TYPE_BUFFER, markEncoded, &m_encoded);
    probe("video-packets", GST_PAD_PROBE_TYPE_QUERY_UPSTREAM, hideLiveLatency, nullptr);
    if (audio) {
        probe("audio-packets", GST_PAD_PROBE_TYPE_QUERY_UPSTREAM, hideLiveLatency, nullptr);
        probe("mixer", GST_PAD_PROBE_TYPE_BUFFER, retimeAudio, m_timeline.get());
    }
    return true;
}

void GstBackend::run() {
    const auto& settings = m_settings;
    const std::optional<CaptureRegion> region =
        settings.target.kind == recording::CaptureTargetKind::SelectedRegion
        ? std::optional(settings.captureRegion)
        : std::nullopt;
    const auto useSample = [&](GstSample* sample) {
        if (GstBuffer* frame = m_composer->compose(sample, region)) {
            gst_clear_buffer(&m_frame);
            m_frame = frame;
        }
    };

    std::string failure;
    useSample(m_firstSample);
    if (m_frame == nullptr) {
        failure = "O formato de imagem enviado pelo sistema não é compatível.";
    }
    m_timeline->resume(runningTime());

    std::uint64_t nextIndex = 0;
    std::unique_lock lock(m_mutex);
    while (failure.empty() && !m_stopRequested) {
        lock.unlock();

        if (settings.retarget) {
            if (const auto stream = settings.retarget->take()) {
                auto source = std::make_unique<ScreenSource>();
                if (source->start(m_inputs.video(*stream))) {
                    m_source = std::move(source);
                }
                settings.retarget->settle();
            }
        }

        failure = pipelineError();
        m_pipelineBroken = !failure.empty();
        if (failure.empty() && m_source->ended()) {
            failure = "O compartilhamento da tela foi encerrado.";
        }

        auto wait = std::chrono::nanoseconds(10ms);
        if (const auto time = m_timeline->map(runningTime()); time && failure.empty()) {
            const std::uint64_t index =
                gst_util_uint64_scale(*time, settings.framesPerSecond, GST_SECOND);
            if (index >= nextIndex) {
                if (GstSample* sample = m_source->pull(0ms)) {
                    useSample(sample);
                    gst_sample_unref(sample);
                }
                pushFrame(index);
                nextIndex = index + 1;
            }
            const std::uint64_t next =
                gst_util_uint64_scale_ceil(nextIndex, GST_SECOND, settings.framesPerSecond);
            const std::uint64_t now = m_timeline->map(runningTime()).value_or(next);
            wait = std::chrono::nanoseconds(next > now ? next - now : 0);
        }

        lock.lock();
        if (failure.empty()) {
            m_wake.wait_for(lock, wait, [this] { return m_stopRequested; });
        }
    }
    m_failure = failure;
    m_running = false;
}

void GstBackend::pushFrame(std::uint64_t index) {
    GstAppSrc* input = GST_APP_SRC(m_videoInput);
    if (gst_app_src_get_current_level_buffers(input) >= kMaximumPendingFrames) {
        return;
    }
    // Shares the pixels; only the timestamps are new.
    GstBuffer* buffer = gst_buffer_copy(m_frame);
    const auto time = [this](std::uint64_t frame) {
        return gst_util_uint64_scale(frame, GST_SECOND, m_settings.framesPerSecond);
    };
    GST_BUFFER_PTS(buffer) = time(index);
    GST_BUFFER_DTS(buffer) = GST_CLOCK_TIME_NONE;
    GST_BUFFER_DURATION(buffer) = time(index + 1) - time(index);
    gst_app_src_push_buffer(input, buffer);
}

std::string GstBackend::pipelineError(GstClockTime timeout) {
    GstBus* bus = gst_element_get_bus(m_pipeline);
    GstMessage* message = gst_bus_timed_pop_filtered(
        bus, timeout,
        static_cast<GstMessageType>(
            GST_MESSAGE_ERROR | (timeout > 0 ? GST_MESSAGE_EOS : GST_MESSAGE_UNKNOWN)));
    gst_object_unref(bus);
    if (message == nullptr) {
        return timeout > 0 ? "A finalização do vídeo demorou demais." : "";
    }

    std::string text;
    if (GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR) {
        GError* details = nullptr;
        gst_message_parse_error(message, &details, nullptr);
        const std::string origin = GST_OBJECT_NAME(GST_MESSAGE_SRC(message));
        if (origin == "microphone") {
            text = "Não foi possível abrir o microfone. Conecte um ou desligue-o no painel.";
        } else if (origin == "system-audio") {
            text = "Não foi possível capturar o áudio do PC. Desligue-o no painel para continuar.";
        } else if (origin == "encoder" || origin == "video") {
            text = "O encoder " + m_encoderElement +
                " recusou o vídeo. Tente outra resolução ou outro encoder.";
        } else if (origin == "file") {
            text = "Não foi possível gravar o vídeo no disco.";
        } else {
            text = std::string("A gravação falhou: ") + details->message;
        }
        g_clear_error(&details);
    }
    gst_message_unref(message);
    return text;
}

std::uint64_t GstBackend::runningTime() const {
    GstClock* clock = gst_pipeline_get_clock(GST_PIPELINE(m_pipeline));
    const GstClockTime now = gst_clock_get_time(clock);
    gst_object_unref(clock);
    const GstClockTime base = gst_element_get_base_time(m_pipeline);
    return now > base ? now - base : 0;
}

bool GstBackend::pause(std::wstring& error) {
    if (!m_running) {
        error = L"Não há uma captura ativa.";
        return false;
    }
    m_timeline->pause(runningTime());
    return true;
}

bool GstBackend::resume(std::wstring& error) {
    if (!m_running) {
        error = L"Não há uma captura ativa.";
        return false;
    }
    m_timeline->resume(runningTime());
    return true;
}

bool GstBackend::stop(std::wstring& error) {
    if (!m_worker.joinable()) {
        error = L"Não há uma captura ativa.";
        return false;
    }
    finishWorker();

    // Finishing the tracks writes the MP4 index; without it the file is unusable.
    std::string failure = m_failure;
    gst_app_src_end_of_stream(GST_APP_SRC(m_videoInput));
    for (const char* name : {"microphone", "system-audio"}) {
        if (GstElement* source = gst_bin_get_by_name(GST_BIN(m_pipeline), name)) {
            gst_element_send_event(source, gst_event_new_eos());
            gst_object_unref(source);
        }
    }
    const std::string finishError =
        pipelineError(m_pipelineBroken ? kBrokenFinishTimeout : kFinishTimeout);
    if (failure.empty()) {
        failure = finishError;
    }
    releaseAll();
    error = decodeUtf8(failure);
    return failure.empty();
}

void GstBackend::finishWorker() {
    {
        std::scoped_lock lock(m_mutex);
        m_stopRequested = true;
    }
    m_wake.notify_all();
    if (m_worker.joinable()) {
        m_worker.join();
    }
    m_running = false;
}

void GstBackend::releasePipeline() {
    if (m_pipeline != nullptr) {
        gst_element_set_state(m_pipeline, GST_STATE_NULL);
    }
    if (m_videoInput != nullptr) {
        gst_object_unref(m_videoInput);
        m_videoInput = nullptr;
    }
    if (m_pipeline != nullptr) {
        gst_object_unref(m_pipeline);
        m_pipeline = nullptr;
    }
    gst_clear_buffer(&m_frame);
    m_composer.reset();
}

void GstBackend::releaseAll() {
    releasePipeline();
    if (m_firstSample != nullptr) {
        gst_sample_unref(m_firstSample);
        m_firstSample = nullptr;
    }
    m_source.reset();
    m_settings = {};
}

} // namespace fastrecord::linux_desktop