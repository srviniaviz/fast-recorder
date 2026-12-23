#include "transcription/WhisperRunner.h"

#include <whisper.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <thread>

namespace fastrecord::transcription {

namespace {

struct WhisperProgressContext {
    std::stop_token cancellation;
    const ProgressCallback* progress{nullptr};
};

} // namespace

bool runWhisper(
    const std::filesystem::path& modelFile,
    const std::vector<float>& audio,
    std::stop_token cancellation,
    const ProgressCallback& progress,
    std::vector<Segment>& segments,
    std::wstring& error) {
    const std::u8string modelName = modelFile.u8string();
    whisper_context_params contextParams = whisper_context_default_params();
    contextParams.use_gpu = false;
    whisper_context* rawContext = whisper_init_from_file_with_params(
        reinterpret_cast<const char*>(modelName.c_str()), contextParams);
    if (rawContext == nullptr) {
        error = L"O modelo Whisper não pôde ser carregado. Tente baixá-lo novamente.";
        return false;
    }
    const std::unique_ptr<whisper_context, decltype(&whisper_free)> context(rawContext, &whisper_free);

    WhisperProgressContext callbackContext{cancellation, &progress};
    whisper_full_params params = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
    params.n_threads = static_cast<int>(std::clamp(
        std::thread::hardware_concurrency(), 2u, 8u));
    params.language = "auto";
    // `language = "auto"` detects the language and continues with decoding;
    // detect_language=true returns after classification without transcription.
    params.detect_language = false;
    params.no_context = true;
    params.print_realtime = false;
    params.print_progress = false;
    params.print_timestamps = false;
    params.progress_callback = [](whisper_context*, whisper_state*, int percent, void* userData) {
        const auto* state = static_cast<const WhisperProgressContext*>(userData);
        if (state != nullptr && state->progress != nullptr && *state->progress) {
            const int mapped = 16 + std::clamp(percent, 0, 100) * 83 / 100;
            (*state->progress)(mapped, L"Transcrevendo com Whisper…");
        }
    };
    params.progress_callback_user_data = &callbackContext;
    params.abort_callback = [](void* userData) {
        const auto* state = static_cast<const WhisperProgressContext*>(userData);
        return state != nullptr && state->cancellation.stop_requested();
    };
    params.abort_callback_user_data = &callbackContext;

    if (audio.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        error = L"O vídeo é longo demais para a transcrição atual.";
        return false;
    }
    const int result = whisper_full(
        context.get(), params, audio.data(), static_cast<int>(audio.size()));
    if (result != 0) {
        error = cancellation.stop_requested()
            ? L"Transcrição cancelada."
            : L"O Whisper não conseguiu transcrever este áudio.";
        return false;
    }

    const int count = whisper_full_n_segments(context.get());
    segments.reserve(static_cast<std::size_t>(std::max(count, 0)));
    for (int index = 0; index < count; ++index) {
        const char* text = whisper_full_get_segment_text(context.get(), index);
        if (text == nullptr || *text == '\0') {
            continue;
        }
        const std::int64_t start = static_cast<std::int64_t>(
            whisper_full_get_segment_t0(context.get(), index)) * 10;
        const std::int64_t end = static_cast<std::int64_t>(
            whisper_full_get_segment_t1(context.get(), index)) * 10;
        segments.push_back({start, std::max(start, end), decodeUtf8(text)});
    }
    if (segments.empty()) {
        error = L"O Whisper terminou, mas não encontrou fala neste vídeo.";
        return false;
    }
    if (progress) {
        progress(100, L"Transcrição concluída.");
    }
    return true;
}

} // namespace fastrecord::transcription
