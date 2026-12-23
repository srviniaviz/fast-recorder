#pragma once

#include "transcription/TranscriptionModel.h"

#include <array>
#include <cstdint>
#include <string>

namespace fastrecord::transcription {

// What each downloadable Whisper model must look like once it is on disk.
struct ModelArtifact {
    Model model;
    std::uint64_t size;
    const wchar_t* sha256;
};

inline constexpr wchar_t kModelRepositoryRevision[] = L"5359861c739e955e79d9a303bcbc70fb988958b1";
inline constexpr std::array<ModelArtifact, 3> kModelArtifacts{{
    {Model::Tiny, 77'691'713, L"be07e048e1e599ad46341c8d2a135645097a538221678b7acdd1b1919c6e1b21"},
    {Model::Base, 147'951'465, L"60ed5bc3dd14eea856493d334349b405782ddcaf0028d4b5df4088345fba2efe"},
    {Model::Small, 487'601'967, L"1be3a9b2063867b937e64e2ec7483364a79917e157fa98c5d94b5c1fffea987b"},
}};

constexpr const ModelArtifact& modelArtifact(Model model) noexcept {
    for (const auto& artifact : kModelArtifacts) {
        if (artifact.model == model) {
            return artifact;
        }
    }
    return kModelArtifacts[1];
}

inline std::wstring modelDownloadUrl(Model model) {
    return L"https://huggingface.co/ggerganov/whisper.cpp/resolve/" +
        std::wstring(kModelRepositoryRevision) + L"/ggml-" +
        std::wstring(modelPresentation(model).id) + L".bin";
}

} // namespace fastrecord::transcription
