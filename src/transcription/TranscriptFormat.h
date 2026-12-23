#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace fastrecord::transcription {

struct Segment {
    std::int64_t startMilliseconds{0};
    std::int64_t endMilliseconds{0};
    std::wstring text;
};

std::wstring formatPlainText(const std::vector<Segment>& segments);
std::wstring formatSrt(const std::vector<Segment>& segments);
std::string encodeUtf8(const std::wstring& text);
// Returns an empty string when the input is not valid UTF-8.
std::wstring decodeUtf8(std::string_view text);
std::filesystem::path srtPathForVideo(const std::filesystem::path& videoPath);
bool saveTranscriptSrt(
    const std::filesystem::path& destination,
    const std::vector<Segment>& segments,
    std::wstring& error);

} // namespace fastrecord::transcription
