#include "transcription/TranscriptionService.h"

#include "transcription/ModelArtifacts.h"
#include "transcription/WhisperRunner.h"

#include <gst/app/gstappsink.h>
#include <gst/gst.h>
#include <libsoup/soup.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <memory>

// Linux counterpart of TranscriptionService.cpp: libsoup downloads the model
// and GStreamer decodes the audio.
namespace fastrecord::transcription {

namespace {

constexpr std::uint64_t kSampleRate = 16'000;
constexpr std::uint64_t kMaximumAudioSeconds = 2 * 60 * 60;

struct ObjectDeleter {
    void operator()(gpointer object) const { g_object_unref(object); }
};
template <typename Type>
using ObjectPointer = std::unique_ptr<Type, ObjectDeleter>;

struct ChecksumDeleter {
    void operator()(GChecksum* checksum) const { g_checksum_free(checksum); }
};

bool downloadModelFile(
    Model model,
    std::stop_token cancellation,
    const ProgressCallback& progress,
    std::wstring& error) {
    const ModelArtifact& artifact = modelArtifact(model);
    const std::filesystem::path target = modelPath(model);
    std::error_code filesystemError;
    std::filesystem::create_directories(target.parent_path(), filesystemError);
    if (filesystemError) {
        error = L"Não foi possível criar a pasta local do modelo.";
        return false;
    }
    if (modelAvailable(model)) {
        return true;
    }

    // Blocking calls need their own context: this is not the interface thread.
    const std::unique_ptr<GMainContext, decltype(&g_main_context_unref)> context(
        g_main_context_new(), &g_main_context_unref);
    g_main_context_push_thread_default(context.get());
    const std::unique_ptr<GMainContext, decltype(&g_main_context_pop_thread_default)> scope(
        context.get(), &g_main_context_pop_thread_default);

    const ObjectPointer<GCancellable> cancellable(g_cancellable_new());
    const std::stop_callback cancel(
        cancellation, [&cancellable] { g_cancellable_cancel(cancellable.get()); });
    const ObjectPointer<SoupSession> session(soup_session_new_with_options(
        "user-agent", "FastRecord transcription model/1.0", "timeout", 30u, nullptr));
    const ObjectPointer<SoupMessage> message(
        soup_message_new("GET", encodeUtf8(modelDownloadUrl(model)).c_str()));
    const ObjectPointer<GInputStream> input(
        soup_session_send(session.get(), message.get(), cancellable.get(), nullptr));
    if (cancellation.stop_requested()) {
        error = L"Download cancelado.";
        return false;
    }
    if (!input) {
        error = L"Falha na conexão. Verifique a internet e tente novamente.";
        return false;
    }
    if (soup_message_get_status(message.get()) != SOUP_STATUS_OK) {
        error = L"O servidor não disponibilizou o modelo Whisper.";
        return false;
    }

    const std::filesystem::path partial = target.string() + ".download";
    std::ofstream output(partial, std::ios::binary | std::ios::trunc);
    if (!output) {
        error = L"Não foi possível gravar o arquivo do modelo no disco.";
        return false;
    }

    const std::unique_ptr<GChecksum, ChecksumDeleter> checksum(
        g_checksum_new(G_CHECKSUM_SHA256));
    const std::wstring status =
        L"Baixando Whisper " + std::wstring(modelPresentation(model).name) + L"…";
    std::array<char, 64 * 1024> buffer{};
    std::uint64_t received = 0;
    while (error.empty()) {
        const gssize count = g_input_stream_read(
            input.get(), buffer.data(), buffer.size(), cancellable.get(), nullptr);
        if (cancellation.stop_requested()) {
            error = L"Download cancelado.";
        } else if (count < 0) {
            error = L"O download foi interrompido. Verifique sua conexão e tente novamente.";
        } else if (count == 0) {
            break;
        } else if (received + static_cast<std::uint64_t>(count) > artifact.size) {
            error = L"O arquivo recebido não corresponde ao modelo esperado.";
        } else {
            g_checksum_update(
                checksum.get(), reinterpret_cast<const guchar*>(buffer.data()), count);
            output.write(buffer.data(), count);
            if (!output) {
                error = L"Não foi possível gravar o modelo no disco.";
                break;
            }
            received += static_cast<std::uint64_t>(count);
            if (progress) {
                progress(static_cast<int>(std::min<std::uint64_t>(
                    received * 100 / artifact.size, 99)), status);
            }
        }
    }
    output.close();
    if (error.empty() && !output) {
        error = L"Não foi possível finalizar a gravação do modelo.";
    }
    if (error.empty() && (received != artifact.size ||
            decodeUtf8(g_checksum_get_string(checksum.get())) != artifact.sha256)) {
        error = L"A verificação de integridade do modelo falhou. Tente baixar novamente.";
    }
    if (error.empty()) {
        std::filesystem::rename(partial, target, filesystemError);
        if (filesystemError) {
            error = L"O modelo foi baixado, mas não pôde ser instalado na pasta local.";
        }
    }
    if (!error.empty()) {
        std::filesystem::remove(partial, filesystemError);
        return false;
    }
    if (progress) {
        progress(100, L"Modelo Whisper pronto.");
    }
    return true;
}

bool decodeAudio(
    const std::filesystem::path& videoPath,
    std::stop_token cancellation,
    const ProgressCallback& progress,
    std::vector<float>& audio,
    std::wstring& error) {
    gst_init(nullptr, nullptr);
    // The caps on the decoder keep it from handling the video track.
    GstElement* pipeline = gst_parse_launch(
        "uridecodebin name=file caps=audio/x-raw expose-all-streams=false ! audioconvert ! "
        "audioresample ! audio/x-raw,format=F32LE,rate=16000,channels=1 ! "
        "appsink name=samples sync=false max-buffers=64",
        nullptr);
    if (pipeline == nullptr) {
        error = L"O GStreamer não conseguiu preparar a leitura do vídeo.";
        return false;
    }
    GstElement* file = gst_bin_get_by_name(GST_BIN(pipeline), "file");
    GstElement* sink = gst_bin_get_by_name(GST_BIN(pipeline), "samples");
    gchar* uri = gst_filename_to_uri(videoPath.c_str(), nullptr);
    g_object_set(file, "uri", uri, nullptr);
    g_free(uri);
    gst_object_unref(file);
    GstBus* bus = gst_element_get_bus(pipeline);

    if (progress) {
        progress(1, L"Lendo o áudio do vídeo…");
    }
    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    audio.clear();
    gint64 duration = 0;
    int reported = 1;
    while (error.empty()) {
        if (cancellation.stop_requested()) {
            error = L"Transcrição cancelada.";
            break;
        }
        GstSample* sample = gst_app_sink_try_pull_sample(GST_APP_SINK(sink), 100 * GST_MSECOND);
        if (sample == nullptr) {
            if (gst_app_sink_is_eos(GST_APP_SINK(sink))) {
                break;
            }
            if (GstMessage* failure = gst_bus_pop_filtered(bus, GST_MESSAGE_ERROR)) {
                gst_message_unref(failure);
                error = L"Este vídeo não tem uma faixa de áudio que o GStreamer consiga ler.";
            }
            continue;
        }
        GstMapInfo map{};
        GstBuffer* buffer = gst_sample_get_buffer(sample);
        if (gst_buffer_map(buffer, &map, GST_MAP_READ)) {
            const auto* samples = reinterpret_cast<const float*>(map.data);
            audio.insert(audio.end(), samples, samples + map.size / sizeof(float));
            gst_buffer_unmap(buffer, &map);
        }
        gst_sample_unref(sample);
        if (audio.size() > kSampleRate * kMaximumAudioSeconds) {
            error = L"A versão atual aceita vídeos com até 2 horas de áudio.";
        } else if (progress &&
            (duration > 0 || gst_element_query_duration(pipeline, GST_FORMAT_TIME, &duration)) &&
            duration > 0) {
            const std::uint64_t position = audio.size() * GST_SECOND / kSampleRate;
            const int percent = static_cast<int>(std::min<std::uint64_t>(
                15, position * 15 / static_cast<std::uint64_t>(duration)));
            if (percent > reported) {
                reported = percent;
                progress(percent, L"Lendo o áudio do vídeo…");
            }
        }
    }

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(sink);
    gst_object_unref(pipeline);
    if (error.empty() && audio.size() < kSampleRate / 4) {
        error = L"Não foi encontrada uma faixa de áudio com duração suficiente.";
    }
    return error.empty();
}

} // namespace

std::filesystem::path modelPath(Model model) {
    return std::filesystem::path(g_get_user_data_dir()) / "fast-record" / "models" /
        ("ggml-" + encodeUtf8(std::wstring(modelPresentation(model).id)) + ".bin");
}

bool modelAvailable(Model model) {
    std::error_code error;
    const auto path = modelPath(model);
    return std::filesystem::is_regular_file(path, error) && !error &&
        std::filesystem::file_size(path, error) == modelArtifact(model).size && !error;
}

bool downloadModel(
    Model model,
    std::stop_token cancellation,
    const ProgressCallback& progress,
    std::wstring& error) {
    error.clear();
    return downloadModelFile(model, cancellation, progress, error);
}

bool transcribeVideo(
    Model model,
    const std::filesystem::path& videoPath,
    std::stop_token cancellation,
    const ProgressCallback& progress,
    std::vector<Segment>& segments,
    std::wstring& error) {
    error.clear();
    segments.clear();
    if (!modelAvailable(model)) {
        error = L"Baixe o modelo Whisper antes de iniciar a transcrição.";
        return false;
    }
    std::vector<float> audio;
    return decodeAudio(videoPath, cancellation, progress, audio, error) &&
        runWhisper(modelPath(model), audio, cancellation, progress, segments, error);
}

} // namespace fastrecord::transcription