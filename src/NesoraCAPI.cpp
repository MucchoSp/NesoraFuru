#include "NesoraFuru.h"
#include "NesoraCAPI.h"
#include <cstdio>
#include <exception>

extern "C" const char* nesora_get_version(void) {
    return "0-4.0.1.0";
}

// 辞書、声、文章を渡して、指定の場所にwavを出力する関数
extern "C" const char* nesora_synthesize_wav(
    const char* dictionary,  // Open JTalk の辞書フォルダ
    const char* model,       // .htsvoice ファイル
    const char* json,        // NesoraFuru.json
    const char* text,        // 読み上げる文章（UTF-8）
    const char* wav) noexcept
{
    if (!dictionary || !*dictionary || !model || !*model ||
        !json || !*json || !text || !*text || !wav || !*wav)
        return "A path or the input text is empty.";

    try {
        nesora::NesoraFuru furu;
        furu.SetAnalyzer(dictionary, model);

        if (furu.LoadVoice(json))
            return "Could not load voice parameters from JSON.";

        const auto samples = furu.Synthesize(text);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000))
            return "Could not write the WAV file.";

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        return message;
    }
    catch (...) {
        return "Unknown native error.";
    }
}



// 声、文章を渡して、指定の場所にwavを出力する関数
// 辞書は所定位置にあるものを使う。
extern "C" const char* nesora_synthesize_wav_from_default_dictionary(
    const char* json,        // NesoraFuru.json
    const char* text,        // 読み上げる文章（UTF-8）
    const char* wav) noexcept
{
    if (!json || !*json || !text || !*text || !wav || !*wav)
        return "A path or the input text is empty.";

    try {
        nesora::NesoraFuru furu;
        furu.SetAnalyzer("..\\dictionaries\\open_jtalk_dic_utf_8-1.11", "..\\dictionaries\\MMDAgent_Example-1.8\\Voice\\mei\\mei_normal.htsvoice");

        if (furu.LoadVoice(json))
            return "Could not load voice parameters from JSON.";

        const auto samples = furu.Synthesize(text);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000))
            return "Could not write the WAV file.";

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        return message;
    }
    catch (...) {
        return "Unknown native error.";
    }
}



// 辞書、声、文章を渡して、指定の場所にwavを出力する関数
extern "C" const char* nesora_synthesize_wav_aques(
    const char* dictionary,  // Open JTalk の辞書フォルダ
    const char* model,       // .htsvoice ファイル
    const char* json,        // NesoraFuru.json
    const char* text,        // 読み上げる文章（UTF-8）
    const char* wav) noexcept
{
    if (!dictionary || !*dictionary || !model || !*model ||
        !json || !*json || !text || !*text || !wav || !*wav)
        return "A path or the input text is empty.";

    try {
        nesora::NesoraFuru furu;
        furu.SetAnalyzer(dictionary, model);

        if (furu.LoadVoice(json))
            return "Could not load voice parameters from JSON.";

        const auto samples = furu.SynthesizeAques(text);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000))
            return "Could not write the WAV file.";

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        return message;
    }
    catch (...) {
        return "Unknown native error.";
    }
}



struct NesoraHandle {
    nesora::NesoraFuru engine;
};

struct NesoraProsodyHandle {
    nesora::NesoraProsodyData prosdy;
};

extern "C" NesoraHandle* nesora_create() {
    try {
        return new NesoraHandle{};
    }
    catch (...) {
        return nullptr;
    }
}

extern "C" NesoraProsodyHandle* nesora_create_prosody(void) {
    try {
        return new NesoraProsodyHandle{};
    }
    catch (...) {
        return nullptr;
    }
}

extern "C" void nesora_destroy(NesoraHandle* handle) {
    delete handle;
}

extern "C" void nesora_destroy_prosody(NesoraProsodyHandle* handle) {
    delete handle;
}

extern "C" void nesora_set_openjtalk_analyzer(NesoraHandle* handle, const char* dictionary, const char* model) {
    handle->engine.SetAnalyzer(dictionary, model);
}

extern "C" int nesora_load_voice(NesoraHandle* handle, const char* json) {
    if (!handle || !json)
        return -1;

    try {
        return handle->engine.LoadVoice(json);
    }
    catch (...) {
        return -2;
    }
}

extern "C" int nesora_load_voice_json(NesoraHandle* handle, const char* json) {
    if (!handle || !json)
        return -1;

    try {
        return handle->engine.LoadVoiceFromJson(nlohmann::json::parse(json));
    }
    catch (...) {
        return -2;
    }
}

double nesora_get_voice_f0(NesoraHandle* handle) {
    if (!handle)
        return -1;

    return handle->engine.GetVoice().GetData().f0;
}


extern "C" int nesora_analyze(NesoraHandle* handle, const char* text, NesoraProsodyHandle* output) {
    if (!handle || !text || !output)
        return -1;

    output->prosdy = handle->engine.AnalyzeProsody(text);
    return 0;
}

extern "C" int nesora_analyze_aques(NesoraHandle* handle, const char* text, NesoraProsodyHandle* output) {
    if (!handle || !text || !output)
        return -1;

    output->prosdy = handle->engine.AnalyzeAquesProsody(text);
    return 0;
}

const char* nesora_synthesize(NesoraHandle* handle, const char* text, double* output, size_t size) {
    if (!handle || !text || !output)
        return "Null pointer.";

    try {
        auto samples = handle->engine.Synthesize(text);
        samples.resize(size);
        std::memcpy(output, samples.data(), size * sizeof(double));

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        return message;
    }
    catch (...) {
        return "Unknown native error.";
    }
}

const char* nesora_synthesize_prosody(NesoraHandle* handle, NesoraProsodyHandle* prosody, double* output, size_t size) {
    if (!handle || !prosody || !output)
        return "Null pointer.";

    try {
        auto samples = handle->engine.SynthesizeFromProsody(prosody->prosdy);
        samples.resize(size);
        std::memcpy(output, samples.data(), size * sizeof(double));

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        return message;
    }
    catch (...) {
        return "Unknown native error.";
    }
}

extern "C" const char* nesora_synthesize_to_wav(NesoraHandle* handle, const char* text, const char* wav) {
    if (!handle || !text || !wav)
        return "Null pointer.";

    try {
        const auto samples = handle->engine.Synthesize(text);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000))
            return "Could not write the WAV file.";

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        return message;
    }
    catch (...) {
        return "Unknown native error.";
    }
}

extern "C" const char* nesora_synthesize_prosody_to_wav(NesoraHandle* handle, NesoraProsodyHandle* prosody, const char* wav) {
    if (!handle || !prosody || !wav)
        return "Null pointer.";

    try {
        const auto samples = handle->engine.SynthesizeFromProsody(prosody->prosdy);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000))
            return "Could not write the WAV file.";

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        return message;
    }
    catch (...) {
        return "Unknown native error.";
    }
}


