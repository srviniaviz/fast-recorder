#include "app/AppSettings.h"
#include "linux/Desktop.h"
#include "linux/Encoders.h"
#include "linux/FrameComposer.h"
#include "linux/GstBackend.h"
#include "linux/RecordingTimeline.h"
#include "linux/RegionSelector.h"
#include "recording/RecorderController.h"
#include "transcription/ModelArtifacts.h"
#include "transcription/TranscriptFormat.h"
#include "ui/AppPage.h"

#include <gst/app/gstappsink.h>
#include <gst/gst.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;
using namespace fastrecord;
using namespace fastrecord::linux_desktop;
using recording::EncoderEngine;
using recording::VideoCodec;

int g_failures = 0;

void expect(bool condition, const std::string& description) {
    if (!condition) {
        std::cerr << "[FALHOU] " << description << "\n";
        ++g_failures;
    }
}

const std::filesystem::path& testDirectory() {
    static const std::filesystem::path directory = [] {
        gchar* path = g_dir_make_tmp("fast-record-tests-XXXXXX", nullptr);
        std::filesystem::path result(path);
        g_free(path);
        return result;
    }();
    return directory;
}

void writeFile(const std::filesystem::path& path, const std::string& content) {
    std::ofstream(path, std::ios::binary) << content;
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void testSettings() {
    const auto file = testDirectory() / "config" / "settings.ini";
    const AppSettings defaults = loadAppSettings(file);
    expect(defaults.engine == EncoderEngine::Automatic && defaults.codec == VideoCodec::H264 &&
            defaults.captureArea == L"monitor" && defaults.resolution == L"1920x1080" &&
            defaults.framesPerSecond == 30 && defaults.bitrateMbps == 20 &&
            defaults.microphoneEnabled && defaults.systemAudioEnabled,
        "sem arquivo, as configurações usam os mesmos padrões do Windows");

    AppSettings expected;
    expected.engine = EncoderEngine::Vaapi;
    expected.codec = VideoCodec::Av1;
    expected.captureArea = L"region";
    expected.resolution = L"2560x1440";
    expected.framesPerSecond = 120;
    expected.bitrateMbps = 63;
    expected.microphoneEnabled = false;
    expected.systemAudioEnabled = false;
    expected.alwaysOnTop = true;
    expected.startWithWindows = true;
    expected.transcriptionModel = transcription::Model::Small;
    expected.screenRestoreToken = "token-da-tela";
    expect(saveAppSettings(expected, file), "as configurações são gravadas em uma pasta nova");
    const AppSettings loaded = loadAppSettings(file);
    expect(loaded.engine == expected.engine && loaded.codec == expected.codec &&
            loaded.captureArea == expected.captureArea && loaded.resolution == expected.resolution &&
            loaded.framesPerSecond == 120 && loaded.bitrateMbps == 63 &&
            !loaded.microphoneEnabled && !loaded.systemAudioEnabled && loaded.alwaysOnTop &&
            loaded.startWithWindows && loaded.transcriptionModel == transcription::Model::Small &&
            loaded.screenRestoreToken == "token-da-tela",
        "as configurações sobrevivem ao round-trip");

    writeFile(file,
        "[Fast Record]\nEncoder=2\nCodec=9\nCaptureArea=lua\nResolution=1x1\n"
        "FramesPerSecond=25\nBitrateMbps=900\nMicrophoneEnabled=talvez\nTranscriptionModel=-4\n");
    const AppSettings sanitized = loadAppSettings(file);
    expect(sanitized.engine == EncoderEngine::Automatic && sanitized.codec == VideoCodec::H264 &&
            sanitized.captureArea == L"monitor" && sanitized.resolution == L"1920x1080" &&
            sanitized.framesPerSecond == 30 && sanitized.bitrateMbps == 80 &&
            sanitized.microphoneEnabled &&
            sanitized.transcriptionModel == transcription::Model::Base,
        "valores inválidos, inclusive encoders só do Windows, voltam para os padrões");
}

void testAutostart() {
    const auto file = testDirectory() / "autostart" / "app.desktop";
    expect(setAutostart(true, "/opt/Meus Apps/100%/fast-record", file),
        "a inicialização automática é gravada");
    GKeyFile* entry = g_key_file_new();
    expect(g_key_file_load_from_file(entry, file.c_str(), G_KEY_FILE_NONE, nullptr),
        "o arquivo de inicialização é um .desktop válido");
    gchar* command = g_key_file_get_string(entry, "Desktop Entry", "Exec", nullptr);
    expect(g_strcmp0(command, "\"/opt/Meus Apps/100%%/fast-record\" --startup") == 0,
        "o comando protege espaços e porcentagens e inicia minimizado");
    g_free(command);
    g_key_file_free(entry);
    expect(setAutostart(false, "", file) && !std::filesystem::exists(file) &&
            setAutostart(false, "", file),
        "desligar remove o arquivo e pode ser repetido");
}

void testTimeline() {
    RecordingTimeline timeline;
    timeline.pause(0);
    expect(!timeline.map(50), "nada é gravado antes do primeiro frame");
    timeline.resume(100);
    expect(timeline.map(100) == 0u && timeline.map(350) == 250u, "o arquivo começa em zero");
    timeline.pause(400);
    timeline.pause(450);
    expect(timeline.map(399) == 299u && !timeline.map(500), "o que chega durante a pausa é descartado");
    timeline.resume(1000);
    timeline.resume(1100);
    expect(timeline.map(1000) == 300u && timeline.map(1200) == 500u,
        "a retomada continua de onde parou");
    expect(timeline.map(390) == 290u && !timeline.map(999),
        "áudio atrasado de antes da pausa mantém o seu lugar");
}

void testGeometry() {
    const auto same = [](const CaptureRegion& value, int x, int y, int width, int height) {
        return value.x == x && value.y == y && value.width == width && value.height == height;
    };
    expect(same(fitInside(2560, 1440, 1920, 1080), 0, 0, 1920, 1080),
        "a mesma proporção ocupa o vídeo inteiro");
    expect(same(fitInside(3440, 1440, 1920, 1080), 0, 138, 1920, 804),
        "ultrawide recebe margens em cima e embaixo");
    expect(same(fitInside(1080, 1920, 1920, 1080), 656, 0, 608, 1080),
        "tela em pé recebe margens nas laterais");
    const auto thin = fitInside(4000, 2, 1280, 720);
    expect(thin.width == 1280 && thin.height == 2, "proporções extremas não zeram a altura");

    const auto region = regionFromDrag({500, 300}, {100, 100}, 1280, 720, 2560, 1440);
    expect(region && same(*region, 200, 200, 800, 400),
        "a região marcada em qualquer direção vira pixels do monitor");
    const auto outside = regionFromDrag({-50, -50}, {5000, 5000}, 1280, 800, 2560, 1440);
    expect(outside && same(*outside, 0, 0, 2560, 1440), "a região é limitada ao monitor");
    expect(!regionFromDrag({10, 10}, {12, 200}, 1280, 720, 1280, 720),
        "um arrasto muito pequeno é ignorado");
}

void testEncoderSelection() {
    const auto only = [](const std::string& available) {
        return [available](const std::string& element) { return element == available; };
    };
    const auto pick = [&](EncoderEngine engine, VideoCodec codec, const std::string& available) {
        const auto encoder = selectEncoder(engine, codec, only(available));
        return encoder ? encoder->element : std::string{};
    };
    expect(pick(EncoderEngine::Automatic, VideoCodec::H264, "openh264enc") == "openh264enc" &&
            pick(EncoderEngine::Automatic, VideoCodec::Av1, "vaav1enc") == "vaav1enc",
        "o modo automático usa o que existir");
    expect(pick(EncoderEngine::Vaapi, VideoCodec::H264, "openh264enc").empty() &&
            pick(EncoderEngine::Software, VideoCodec::Av1, "vaav1enc").empty(),
        "um encoder escolhido não é trocado em silêncio");
    const auto best = selectEncoder(
        EncoderEngine::Automatic, VideoCodec::H264, [](const std::string&) { return true; });
    expect(best && best->hardware, "o modo automático prefere a GPU");
    expect(missingEncoderHelp(EncoderEngine::Vaapi, VideoCodec::H264).find(" Selecione ") !=
            std::string::npos,
        "a falta de encoder explica a alternativa no formato que a interface destaca");
    expect(!encoderWorks("elemento-inexistente"), "um elemento ausente não é oferecido");
}

void testFormatting() {
    expect(formatDuration(0).empty() && formatDuration(65) == "01:05" &&
            formatDuration(3'661) == "1:01:01",
        "a duração aparece como no Windows");
    expect(formatSize(10) == "1 KB" && formatSize(5 * 1024 * 1024 + 512 * 1024) == "5,5 MB" &&
            formatSize(3ull * 1024 * 1024 * 1024) == "3,0 GB",
        "o tamanho usa vírgula decimal");
    expect(transcription::decodeUtf8("a\xc3\xa7\xc3\xa3o \xf0\x9f\x8e\xa5") == L"ação \U0001F3A5" &&
            transcription::encodeUtf8(L"ação \U0001F3A5") == "a\xc3\xa7\xc3\xa3o \xf0\x9f\x8e\xa5",
        "o texto vai e volta de UTF-8");
    expect(transcription::decodeUtf8("\xc3").empty() && transcription::decodeUtf8("\xc0\x80").empty() &&
            transcription::decodeUtf8("\xed\xa0\x80").empty(),
        "UTF-8 inválido é recusado");

    const std::vector<transcription::Segment> segments{{1'250, 2'500, L"Olá, turma."}};
    const auto video = testDirectory() / "Aula de ação.mp4";
    const auto subtitle = transcription::srtPathForVideo(video);
    std::wstring error;
    expect(subtitle.filename() == "Aula de ação.srt" &&
            transcription::saveTranscriptSrt(subtitle, segments, error) &&
            readFile(subtitle) == "1\n00:00:01,250 --> 00:00:02,500\nOlá, turma.\n\n",
        "a legenda fica ao lado do vídeo, com acentos no nome e no texto");
    expect(transcription::srtPathForVideo(video).filename() == "Aula de ação (2).srt",
        "uma legenda existente não é sobrescrita");
    expect(transcription::modelDownloadUrl(transcription::Model::Tiny).ends_with(L"/ggml-tiny.bin"),
        "o modelo vem do mesmo repositório nos dois sistemas");
}

void testPage() {
    const std::wstring page(ui::kAppPage);
    for (const wchar_t* fragment : {
             L"window.fastRecordPlatform||{}", L"id=\"folderNote\"", L"id=\"startupTitle\"",
             L"id=\"startupNote\"", L"id=\"updateField\"", L"id=\"savedScreen\"",
             L"send('forget-screen')", L"id=\"pin\"", L"platform.engines||",
             L"Pasta Vídeos do Windows", L"'no Explorer'"}) {
        expect(page.find(fragment) != std::wstring::npos,
            "a página mantém o ponto de adaptação: " + transcription::encodeUtf8(fragment));
    }
}

// ---- Recordings with generated video and audio ----

struct Movie {
    std::string videoCodec;
    int width{0};
    int height{0};
    int frames{0};
    double firstFrame{-1};
    double videoEnd{0};
    double largestGap{0};
    double audioStart{-1};
    double audioEnd{0};
    double audioPeak{0};
    std::vector<std::uint8_t> luma;
};

// Decodes the whole file, so a broken index or track is caught here.
Movie inspect(const std::filesystem::path& file) {
    Movie movie;
    gchar* uri = gst_filename_to_uri(file.c_str(), nullptr);
    const std::string description = std::string("uridecodebin name=file uri=\"") + uri +
        "\" file. ! queue max-size-time=0 max-size-bytes=0 max-size-buffers=0 ! videoconvert ! "
        "video/x-raw,format=GRAY8 ! appsink name=video sync=false async=false "
        "file. ! queue max-size-time=0 max-size-bytes=0 max-size-buffers=0 ! audioconvert ! "
        "audio/x-raw,format=F32LE ! appsink name=audio sync=false async=false";
    g_free(uri);
    GstElement* pipeline = gst_parse_launch(description.c_str(), nullptr);
    GstElement* video = gst_bin_get_by_name(GST_BIN(pipeline), "video");
    GstElement* audio = gst_bin_get_by_name(GST_BIN(pipeline), "audio");
    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    double previous = -1;
    while (GstSample* sample = gst_app_sink_try_pull_sample(GST_APP_SINK(video), 5 * GST_SECOND)) {
        const GstStructure* format = gst_caps_get_structure(gst_sample_get_caps(sample), 0);
        gst_structure_get_int(format, "width", &movie.width);
        gst_structure_get_int(format, "height", &movie.height);
        GstBuffer* buffer = gst_sample_get_buffer(sample);
        const double time = static_cast<double>(gst_segment_to_stream_time(
            gst_sample_get_segment(sample), GST_FORMAT_TIME, GST_BUFFER_PTS(buffer))) / GST_SECOND;
        if (movie.frames++ == 0) {
            movie.firstFrame = time;
        } else {
            movie.largestGap = std::max(movie.largestGap, time - previous);
        }
        previous = time;
        movie.videoEnd = time;
        GstMapInfo map{};
        gst_buffer_map(buffer, &map, GST_MAP_READ);
        movie.luma.assign(map.data, map.data + map.size);
        gst_buffer_unmap(buffer, &map);
        gst_sample_unref(sample);
    }
    // Without an audio track the second branch never links.
    while (GstSample* sample = gst_app_sink_try_pull_sample(GST_APP_SINK(audio), GST_SECOND / 2)) {
        GstBuffer* buffer = gst_sample_get_buffer(sample);
        const double time = static_cast<double>(gst_segment_to_stream_time(
            gst_sample_get_segment(sample), GST_FORMAT_TIME, GST_BUFFER_PTS(buffer))) / GST_SECOND;
        if (movie.audioStart < 0) {
            movie.audioStart = time;
        }
        movie.audioEnd = time + static_cast<double>(GST_BUFFER_DURATION(buffer)) / GST_SECOND;
        GstMapInfo map{};
        gst_buffer_map(buffer, &map, GST_MAP_READ);
        const auto* samples = reinterpret_cast<const float*>(map.data);
        for (std::size_t index = 0; index < map.size / sizeof(float); ++index) {
            movie.audioPeak = std::max(movie.audioPeak, std::abs(static_cast<double>(samples[index])));
        }
        gst_buffer_unmap(buffer, &map);
        gst_sample_unref(sample);
    }
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(video);
    gst_object_unref(audio);
    gst_object_unref(pipeline);
    return movie;
}

std::uint8_t lumaAt(const Movie& movie, int x, int y) {
    const std::size_t stride = static_cast<std::size_t>((movie.width + 3) & ~3);
    const std::size_t index = static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x);
    return index < movie.luma.size() ? movie.luma[index] : 0;
}

CaptureInputs generatedInputs(const std::string& video) {
    return {
        [video](const CaptureStream&) { return video; },
        "audiotestsrc is-live=true wave=sine volume=0.3",
        "audiotestsrc is-live=true wave=silence",
    };
}

recording::RecordingSettings generatedSettings() {
    recording::RecordingSettings settings;
    settings.outputDirectory = testDirectory() / "Vídeos";
    settings.width = 640;
    settings.height = 360;
    settings.framesPerSecond = 30;
    settings.bitrateMbps = 4;
    settings.engine = EncoderEngine::Software;
    settings.captureMicrophone = true;
    settings.captureSystemAudio = true;
    return settings;
}

bool canRecord(const recording::RecordingSettings& settings) {
    if (selectEncoder(settings.engine, settings.codec)) {
        return true;
    }
    std::cout << "[PULADO] sem encoder de software para "
              << (settings.codec == VideoCodec::Av1 ? "AV1" : "H.264") << "\n";
    return false;
}

void testRecording(VideoCodec codec) {
    auto settings = generatedSettings();
    settings.codec = codec;
    if (!canRecord(settings)) {
        return;
    }
    const std::string name = codec == VideoCodec::Av1 ? "AV1: " : "H.264: ";
    GstBackend backend(generatedInputs(
        "videotestsrc is-live=true pattern=white ! "
        "video/x-raw,format=BGRx,width=800,height=600,framerate=5/1"));
    std::wstring error;
    if (!backend.start(settings, error)) {
        expect(false, name + "a gravação inicia: " + transcription::encodeUtf8(error));
        return;
    }
    const auto started = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(1500ms);
    expect(backend.pause(error), name + "a gravação pausa");
    const auto paused = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(1500ms);
    expect(backend.resume(error), name + "a gravação continua");
    const auto resumed = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(1000ms);
    const auto stopped = std::chrono::steady_clock::now();
    expect(backend.running() && backend.stop(error),
        name + "a gravação termina: " + transcription::encodeUtf8(error));
    const double recorded = std::chrono::duration<double>(
        (paused - started) + (stopped - resumed)).count();

    const Movie movie = inspect(backend.outputPath());
    expect(movie.width == 640 && movie.height == 360, name + "o vídeo tem a resolução pedida");
    expect(movie.firstFrame >= 0 && movie.firstFrame < 0.05, name + "o vídeo começa em zero");
    expect(std::abs(movie.videoEnd - recorded) < 0.35,
        name + "a pausa fica fora do vídeo: " + std::to_string(movie.videoEnd) + " s de " +
            std::to_string(recorded) + " s");
    expect(movie.frames >= static_cast<int>(recorded * 30 * 0.8) && movie.largestGap < 0.15,
        name + "uma tela lenta ainda gera FPS constante: " + std::to_string(movie.frames) +
            " frames, maior intervalo " + std::to_string(movie.largestGap));
    expect(movie.audioStart >= 0 && movie.audioStart < 0.2 &&
            std::abs(movie.audioEnd - movie.videoEnd) < 0.35,
        name + "o áudio acompanha o vídeo depois da pausa: " + std::to_string(movie.audioStart) +
            " a " + std::to_string(movie.audioEnd) + " s");
    expect(movie.audioPeak > 0.15, name + "o microfone aparece mesmo com o PC em silêncio");
    expect(lumaAt(movie, 320, 180) > 200 && lumaAt(movie, 20, 180) < 40 &&
            lumaAt(movie, 620, 180) < 40,
        name + "uma tela 4:3 recebe margens pretas nas laterais");
    expect(mp4DurationSeconds(backend.outputPath()) ==
            static_cast<std::uint64_t>(std::max(movie.videoEnd, movie.audioEnd)),
        name + "a duração é lida do cabeçalho do MP4");
    const auto list = listRecordings(settings.outputDirectory);
    expect(!list.empty() && list.front().path == backend.outputPath() && list.front().size > 0,
        name + "a gravação aparece primeiro na lista");
}

void testRegionAndWindowSwitch() {
    auto settings = generatedSettings();
    settings.captureMicrophone = false;
    settings.captureSystemAudio = false;
    if (!canRecord(settings)) {
        return;
    }
    // Left half black, right half white.
    const std::string halves =
        "videotestsrc is-live=true pattern=white ! video/x-raw,format=BGRx,width=320,height=360 ! "
        "videobox left=-320 fill=black ! video/x-raw,format=BGRx,width=640,height=360";
    std::wstring error;
    {
        auto region = settings;
        region.target.kind = recording::CaptureTargetKind::SelectedRegion;
        region.captureRegion = {320, 0, 320, 180};
        GstBackend backend(generatedInputs(halves));
        expect(backend.start(region, error),
            "a região inicia sem áudio: " + transcription::encodeUtf8(error));
        std::this_thread::sleep_for(500ms);
        expect(backend.stop(error), "a região termina");
        const Movie movie = inspect(backend.outputPath());
        expect(movie.frames > 5 && lumaAt(movie, 20, 180) > 200 && lumaAt(movie, 620, 180) > 200,
            "só a região marcada aparece no vídeo");
        expect(movie.audioStart < 0, "sem fontes de áudio o arquivo não tem faixa de áudio");
    }

    settings.target.kind = recording::CaptureTargetKind::SelectedWindow;
    settings.retarget = std::make_shared<CaptureRetarget>();
    CaptureInputs inputs = generatedInputs({});
    inputs.video = [](const CaptureStream& stream) {
        return stream.nodeId == 2
            ? std::string("videotestsrc is-live=true pattern=white ! "
                          "video/x-raw,format=RGBA,width=1000,height=200")
            : std::string("videotestsrc is-live=true pattern=black ! "
                          "video/x-raw,format=BGRx,width=640,height=360");
    };
    GstBackend backend(inputs);
    settings.target.stream.nodeId = 1;
    expect(backend.start(settings, error), "a gravação de janela inicia");
    std::this_thread::sleep_for(600ms);
    settings.retarget->request({nullptr, 2});
    expect(!settings.retarget->settled(), "a janela anterior continua em uso até a troca");
    std::this_thread::sleep_for(900ms);
    expect(settings.retarget->settled(), "a troca libera a janela anterior");
    expect(backend.stop(error), "a troca de janela mantém o arquivo");
    const Movie movie = inspect(backend.outputPath());
    expect(movie.width == 640 && movie.height == 360 && movie.videoEnd > 1.2 &&
            lumaAt(movie, 320, 180) > 200 && lumaAt(movie, 320, 20) < 40,
        "a segunda janela entra no mesmo vídeo com a proporção dela");
}

void testFailures() {
    auto settings = generatedSettings();
    if (!canRecord(settings)) {
        return;
    }
    const std::string screen =
        "videotestsrc is-live=true ! video/x-raw,format=BGRx,width=640,height=360";
    std::wstring error;
    {
        auto odd = settings;
        odd.width = 641;
        GstBackend backend(generatedInputs(screen));
        expect(!backend.start(odd, error) && !error.empty(), "uma resolução ímpar é recusada");
    }
    {
        CaptureInputs inputs = generatedInputs(screen);
        inputs.microphone = "filesrc location=/nao/existe";
        auto broken = settings;
        broken.outputDirectory = testDirectory() / "falha";
        GstBackend backend(inputs);
        expect(!backend.start(broken, error) && error.find(L"microfone") != std::wstring::npos,
            "um microfone indisponível é citado no erro: " + transcription::encodeUtf8(error));
        expect(std::filesystem::is_empty(broken.outputDirectory),
            "uma gravação que não iniciou não deixa arquivo");
    }
    {
        GstBackend backend(generatedInputs(
            "videotestsrc is-live=true num-buffers=20 ! "
            "video/x-raw,format=BGRx,width=640,height=360,framerate=30/1"));
        expect(backend.start(settings, error), "a gravação inicia antes de a tela sumir");
        for (int attempt = 0; backend.running() && attempt < 50; ++attempt) {
            std::this_thread::sleep_for(100ms);
        }
        expect(!backend.running(), "o fim do compartilhamento encerra a gravação");
        expect(!backend.stop(error) && !error.empty() && mp4DurationSeconds(backend.outputPath()) == 0 &&
                inspect(backend.outputPath()).frames > 5,
            "o que foi gravado até ali continua reproduzível");
    }
    {
        recording::RecorderController recorder;
        recorder.setEngine(EncoderEngine::Software);
        expect(!recorder.isRecording() && !recorder.stop().success,
            "o controller compartilhado usa o backend do Linux");
    }
    const auto truncated = testDirectory() / "incompleto.mp4";
    writeFile(truncated, std::string("\0\0\0\x18" "ftypisom\0\0\0\0isomavc1\xff\xff\xff\xffmdat", 32));
    expect(mp4DurationSeconds(truncated) == 0 &&
            mp4DurationSeconds(testDirectory() / "ausente.mp4") == 0,
        "um MP4 incompleto aparece sem duração, sem travar a lista");
}

} // namespace

// Recordings run in real time, so CTest runs each group as its own process.
int main(int argc, char** argv) {
    gst_init(nullptr, nullptr);
    const std::string only = argc > 1 ? argv[1] : "";
    const auto group = [&only](const char* name, const auto& tests) {
        if (only.empty() || only == name) {
            std::cout << "Testando: " << name << "\n";
            tests();
        }
    };
    group("logic", [] {
        testSettings();
        testAutostart();
        testTimeline();
        testGeometry();
        testEncoderSelection();
        testFormatting();
        testPage();
    });
    group("h264", [] { testRecording(VideoCodec::H264); });
    group("av1", [] { testRecording(VideoCodec::Av1); });
    group("sources", testRegionAndWindowSwitch);
    group("failures", testFailures);

    std::error_code ignored;
    std::filesystem::remove_all(testDirectory(), ignored);
    if (g_failures == 0) {
        std::cout << "OK: todos os testes passaram.\n";
        return 0;
    }
    std::cerr << "Falhas: " << g_failures << "\n";
    return 1;
}
