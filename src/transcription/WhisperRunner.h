#pragma once

#include "transcription/TranscriptionService.h"

#include <filesystem>
#include <stop_token>
#include <string>
#include <vector>

namespace fastrecord::transcription {

// Transcribes 16 kHz mono samples on the CPU. Decoding the video is up to the
// caller because it depends on the media framework of each system.
bool runWhisper(
    const std::filesystem::path& modelFile,
    const std::vector<float>& audio,
    std::stop_token cancellation,
    const ProgressCallback& progress,
    std::vector<Segment>& segments,
    std::wstring& error);

} // namespace fastrecord::transcription
