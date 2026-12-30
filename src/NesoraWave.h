#include <cerrno>
#include <cstdio>
#include <iterator>
#include <random>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdint>
#include <algorithm>
#include <cmath>

#ifndef NESORA_WAVE
#define NESORA_WAVE

// WAVヘッダー構造体（44バイト）
#pragma pack(push, 1)
struct WavHeader {
    // RIFF Chunk Descriptor
    char     chunkId[4] = { 'R', 'I', 'F', 'F' };
    uint32_t chunkSize;       // 36 + subchunk2Size
    char     format[4] = { 'W', 'A', 'V', 'E' };

    // fmt Subchunk
    char     subchunk1Id[4] = { 'f', 'm', 't', ' ' };
    uint32_t subchunk1Size = 16;  // PCMなら16
    uint16_t audioFormat = 1;   // PCM = 1
    uint16_t numChannels = 1;   // モノラル = 1, ステレオ = 2
    uint32_t sampleRate = 44100;
    uint32_t byteRate;        // sampleRate * numChannels * bitsPerSample / 8
    uint16_t blockAlign;      // numChannels * bitsPerSample / 8
    uint16_t bitsPerSample = 16;  // 16bit PCM

    // data Subchunk
    char     subchunk2Id[4] = { 'd', 'a', 't', 'a' };
    uint32_t subchunk2Size;   // データ本体のバイト数
};
#pragma pack(pop)

// 出力先と同じディレクトリで書き終えてから置換する。失敗時は元の WAV を残す。
inline bool writeWavFile(const std::filesystem::path& filename, const std::vector<double>& audioData, uint32_t sampleRate = 44100) {
    namespace fs = std::filesystem;
    if (filename.empty() || audioData.empty() || !sampleRate || sampleRate > UINT32_MAX / 2 ||
        audioData.size() > (UINT32_MAX - 36) / 2 ||
        !std::all_of(audioData.begin(), audioData.end(), [](double x) { return std::isfinite(x); }))
        return false;

    std::error_code ec;
    const auto target = fs::absolute(filename, ec);
    if (ec || !target.has_filename()) return false;
    const auto status = fs::symlink_status(target, ec);
    if (status.type() != fs::file_type::not_found && !fs::is_regular_file(status))
        return false;

    // 排他的に新規作成し、他の出力処理の一時ファイルには触れない。
    std::random_device random;
    fs::path temp;
    std::FILE* file = nullptr;
    for (int attempt = 0; attempt < 8 && !file; ++attempt) {
        temp = target.parent_path() / (".nesora-" + std::to_string(random()) + ".tmp");
        if (temp == target) continue;
#ifdef _WIN32
        const auto error = _wfopen_s(&file, temp.c_str(), L"wbx");
        if (error && error != EEXIST) return false;
#else
        file = std::fopen(temp.c_str(), "wbx");
        if (!file && errno != EEXIST) return false;
#endif
    }
    if (!file) return false;

    WavHeader header;
    header.sampleRate = sampleRate;
    header.blockAlign = sizeof(int16_t);
    header.byteRate = sampleRate * header.blockAlign;
    header.subchunk2Size = static_cast<uint32_t>(audioData.size() * header.blockAlign);
    header.chunkSize = 36 + header.subchunk2Size;

    bool ok = std::fwrite(&header, sizeof(header), 1, file) == 1;
    int16_t pcm[4096];
    for (size_t offset = 0; ok && offset < audioData.size(); ) {
        const auto count = (std::min)(std::size(pcm), audioData.size() - offset);
        for (size_t i = 0; i < count; ++i) {
            const double sample = audioData[offset + i];
            pcm[i] = static_cast<int16_t>(std::clamp(sample, -1.0, 1.0) * 32767.0);
        }
        ok = std::fwrite(pcm, sizeof(int16_t), count, file) == count;
        offset += count;
    }
    if (std::ferror(file)) ok = false;
    if (std::fclose(file) != 0) ok = false;
    if (ok) {
        fs::rename(temp, target, ec);
        if (!ec) return true;
    }
    fs::remove(temp, ec);
    return false;
}

#endif // NESORA_WAVE
