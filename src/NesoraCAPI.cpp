#include "NesoraFuru.h"
#include "NesoraCAPI.h"
#include <cstdio>
#include <exception>

namespace {
    thread_local char last_error[2048] = {};
    thread_local int last_error_code = NESORA_OK;

    int SetError(int code, const char* function, const char* message) noexcept {
        last_error_code = code;
        std::snprintf(last_error, sizeof(last_error), "%s: %s", function, message);
        return code;
    }

    void ClearError() noexcept {
        last_error_code = NESORA_OK;
        last_error[0] = '\0';
    }
}

extern "C" const char* nesora_get_last_error(void) {
    return last_error;
}

extern "C" int nesora_get_last_error_code(void) {
    return last_error_code;
}

extern "C" const char* nesora_get_version(void) {
    return "0-4.0.6.0";
}

extern "C" unsigned int nesora_get_abi_version(void) {
    return 1;
}

// 一括合成は初期韻律を使う。韻律を指定する場合は nesora_set_rule_analyzer_from_file を使う。
static const char* SynthesizeFile(const char* dictionary, const char* json, const char* text,
                                  const char* wav, bool aques) noexcept
{
    ClearError();
    if (!dictionary || !*dictionary ||
        !json || !*json || !text || !*text || !wav || !*wav) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return "A path or the input text is empty.";
    }

    try {
        nesora::NesoraFuru furu;
        furu.SetRuleAnalyzer(dictionary);

        if (furu.LoadVoice(json)) {
            SetError(NESORA_ERROR_JSON, __func__, "JSONからパラメータが読めなかったよ。");
            return "Could not load voice parameters from JSON.";
        }

        const auto samples = aques ? furu.SynthesizeAques(text) : furu.Synthesize(text);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000)) {
            SetError(NESORA_ERROR_FILE, __func__, "ファイルの書き出しに失敗しちゃった。");
            return "Could not write the WAV file.";
        }

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        SetError(NESORA_ERROR_UNKNOWN, __func__, e.what());
        return message;
    }
    catch (...) {
        SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
        return "Unknown native error.";
    }
}



// 第 2 引数は旧 ABI 用。nullptr でも従来のモデルパスでも同じ独自韻律を使う。
extern "C" const char* nesora_synthesize_wav(const char* dictionary, const char*, const char* json,
                                              const char* text, const char* wav) noexcept {
    return SynthesizeFile(dictionary, json, text, wav, false);
}

extern "C" const char* nesora_synthesize_wav_from_default_dictionary(
    const char* json, const char* text, const char* wav) noexcept {
    // 旧シンボルは維持する。辞書引数がない場合は作業ディレクトリ自体を辞書とする。
    return SynthesizeFile(".", json, text, wav, false);
}

extern "C" const char* nesora_synthesize_wav_aques(const char* dictionary, const char*, const char* json,
                                                    const char* text, const char* wav) noexcept {
    return SynthesizeFile(dictionary, json, text, wav, true);
}

// インスタンス
struct NesoraHandle {
    nesora::NesoraFuru engine;
};

struct NesoraProsodyHandle {
    nesora::NesoraProsodyData prosdy;
};

struct NesoraWaveHandle {
    nesora::WaveData wave;
};

// インスタンス管理
extern "C" NesoraHandle* nesora_create() {
    ClearError();
    try {
        return new NesoraHandle{};
    }
    catch (const std::exception& e) {
        SetError(NESORA_ERROR_FAILED_TO_GENERATE_HANDLE, __func__, e.what());
        return nullptr;
    }
    catch (...) {
        SetError(NESORA_ERROR_FAILED_TO_GENERATE_HANDLE, __func__, "音諳ハンドルの生成に失敗しちゃったよ。");
        return nullptr;
    }
}

extern "C" NesoraProsodyHandle* nesora_create_prosody(void) {
    ClearError();
    try {
        return new NesoraProsodyHandle{};
    }
    catch (const std::exception& e) {
        SetError(NESORA_ERROR_FAILED_TO_GENERATE_HANDLE, __func__, e.what());
        return nullptr;
    }
    catch (...) {
        SetError(NESORA_ERROR_FAILED_TO_GENERATE_HANDLE, __func__, "韻律ハンドルの生成に失敗しちゃったよ。");
        return nullptr;
    }
}

extern "C" NesoraWaveHandle* nesora_create_wave(void) {
    ClearError();
    try {
        return new NesoraWaveHandle{};
    }
    catch (const std::exception& e) {
        SetError(NESORA_ERROR_FAILED_TO_GENERATE_HANDLE, __func__, e.what());
        return nullptr;
    }
    catch (...) {
        SetError(NESORA_ERROR_FAILED_TO_GENERATE_HANDLE, __func__, "波形ハンドルの生成に失敗しちゃったよ。");
        return nullptr;
    }
}

extern "C" void nesora_destroy(NesoraHandle* handle) {
    delete handle;
}

extern "C" void nesora_destroy_prosody(NesoraProsodyHandle* handle) {
    delete handle;
}

extern "C" void nesora_destroy_wave(NesoraWaveHandle* handle) {
    delete handle;
}


// 旧 API のモデル引数は参照しない。
extern "C" int nesora_set_openjtalk_analyzer(NesoraHandle* handle, const char* dictionary, const char*) {
    return nesora_set_rule_analyzer(handle, dictionary);
}

extern "C" int nesora_set_rule_analyzer(NesoraHandle* handle, const char* dictionary) {
    ClearError();
    if (!handle || !dictionary || !*dictionary)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        handle->engine.SetRuleAnalyzer(dictionary);
        return NESORA_OK;
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_DICTIONARY, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
}

extern "C" int nesora_set_rule_analyzer_from_file(NesoraHandle* handle, const char* dictionary, const char* prosody_path) {
    ClearError();
    if (!handle || !dictionary || !*dictionary || !prosody_path || !*prosody_path)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "辞書と韻律設定のパスを指定してください。");

    try {
        handle->engine.SetRuleAnalyzer(dictionary, prosody_path);
        return NESORA_OK;
    }
    catch (const std::ios_base::failure& e) {
        return SetError(NESORA_ERROR_FILE, __func__, e.what());
    }
    catch (const std::invalid_argument& e) {
        return SetError(NESORA_ERROR_JSON, __func__, e.what());
    }
    catch (const std::runtime_error& e) {
        return SetError(NESORA_ERROR_DICTIONARY, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "韻律設定を読み込めませんでした。");
    }
}

// 声
extern "C" int nesora_load_voice(NesoraHandle* handle, const char* json) {
    ClearError();
    if (!handle || !json)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        return handle->engine.LoadVoice(json);
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_VOICE, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
}

extern "C" int nesora_load_voice_json(NesoraHandle* handle, const char* json) {
    ClearError();
    if (!handle || !json)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        return handle->engine.LoadVoiceFromJson(nlohmann::json::parse(json));
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_VOICE, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
}

extern "C" double nesora_get_voice_f0(NesoraHandle* handle) {
    ClearError();
    if (!handle)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    return handle->engine.GetVoice().GetData().f0;
}


// 韻律
extern "C" int nesora_analyze(NesoraHandle* handle, const char* text, NesoraProsodyHandle* output) {
    ClearError();
    if (!handle || !text || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        output->prosdy = handle->engine.AnalyzeProsody(text);
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_ANALYSIS, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}

extern "C" int nesora_analyze_aques(NesoraHandle* handle, const char* text, NesoraProsodyHandle* output) {
    ClearError();
    if (!handle || !text || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        output->prosdy = handle->engine.AnalyzeAquesProsody(text);
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_ANALYSIS, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}


extern "C" double nesora_prosody_get_frame_seconds(const NesoraProsodyHandle* prosody) {
    ClearError();
    if (!prosody)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
    return prosody->prosdy.frame_seconds;
}

extern "C" size_t nesora_prosody_get_frame_size(const NesoraProsodyHandle* prosody) {
    ClearError();
    if (!prosody) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return 0;
    }
    return prosody->prosdy.frame_size;
}

extern "C" size_t nesora_prosody_get_frame_count(const NesoraProsodyHandle* prosody) {
    ClearError();
    if (!prosody) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return 0;
    }
    return prosody->prosdy.f0.size();
}

extern "C" size_t nesora_prosody_get_phone_count(const NesoraProsodyHandle* prosody) {
    ClearError();
    if (!prosody) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return 0;
    }
    return prosody->prosdy.phones.size();
}

extern "C" int nesora_prosody_get_phone(const NesoraProsodyHandle* prosody, size_t index, NesoraSegmentInfo* output) {
    ClearError();
    if (!prosody || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
    if (prosody->prosdy.phones.size() <= index)
        return SetError(NESORA_ERROR_OUT_OF_RANGE, __func__, "範囲外だよ。");

    output->begin_frame = prosody->prosdy.phones[index].begin_frame;
    output->end_frame = prosody->prosdy.phones[index].end_frame;
    output->text = prosody->prosdy.phones[index].text.c_str();
    return NESORA_OK;
}

extern "C" size_t nesora_prosody_get_phrase_count(const NesoraProsodyHandle* prosody) {
    ClearError();
    if (!prosody) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return 0;
    }
    return prosody->prosdy.phrases.size();
}

extern "C" int nesora_prosody_get_phrase(const NesoraProsodyHandle* prosody, size_t phrase_index, NesoraAccentPhraseInfo* output) {
    ClearError();
    if (!prosody || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
    if (prosody->prosdy.phrases.size() <= phrase_index)
        return SetError(NESORA_ERROR_OUT_OF_RANGE, __func__, "範囲外だよ。");

    output->nucleus = prosody->prosdy.phrases[phrase_index].nucleus;
    output->starts_breath_group = prosody->prosdy.phrases[phrase_index].starts_breath_group;
    output->mora_count = prosody->prosdy.phrases[phrase_index].moras.size();
    return NESORA_OK;
}

extern "C" int nesora_prosody_get_mora(const NesoraProsodyHandle* prosody, size_t phrase_index, size_t mora_index, NesoraSegmentInfo* output) {
    ClearError();
    if (!prosody || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
    if (prosody->prosdy.phrases.size() <= phrase_index || prosody->prosdy.phrases[phrase_index].moras.size() <= mora_index)
        return SetError(NESORA_ERROR_OUT_OF_RANGE, __func__, "範囲外だよ。");

    output->begin_frame = prosody->prosdy.phrases[phrase_index].moras[mora_index].begin_frame;
    output->end_frame = prosody->prosdy.phrases[phrase_index].moras[mora_index].end_frame;
    output->text = prosody->prosdy.phrases[phrase_index].moras[mora_index].text.c_str();
    return NESORA_OK;
}

extern "C" int nesora_prosody_get_f0(const NesoraProsodyHandle* prosody, double* output, size_t capacity) {
    ClearError();
    if (!prosody || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
    if (capacity < prosody->prosdy.f0.size())
        return SetError(NESORA_ERROR_BUFFER_TOO_SMALL, __func__, "バッファが小さすぎるよ。");

    std::copy(prosody->prosdy.f0.begin(), prosody->prosdy.f0.end(), output);
    return NESORA_OK;
}

extern "C" int nesora_prosody_set_f0(NesoraProsodyHandle* prosody, const double* input, size_t count) {
    ClearError();
    if (!prosody || !input)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
    if (prosody->prosdy.f0.size() != count)
        return SetError(NESORA_ERROR_OUT_OF_RANGE, __func__, "範囲外だよ。");

    for (size_t i = 0; i < count; ++i) {
        if (!std::isfinite(input[i]) || input[i] < 0.0) {
            char error_message[1024];
            std::snprintf(error_message, sizeof(error_message), "F0に不正な値(%.5f秒に%.3f)があるよ。", prosody->prosdy.frame_seconds * (double)i, input[i]);
            return SetError(NESORA_ERROR_PROSODY, __func__, error_message);
        }
    }
    std::copy(input, input + count, prosody->prosdy.f0.begin());
    return NESORA_OK;
}

extern "C" int nesora_prosody_set_phone_length(NesoraProsodyHandle* prosody, size_t phone_index, size_t frame_count) {
    ClearError();
    if (!prosody)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    if (prosody->prosdy.phones.size() <= phone_index)
        return SetError(NESORA_ERROR_OUT_OF_RANGE, __func__, "範囲外だよ。");

    try {
        prosody->prosdy.SetPhoneLength(phone_index, frame_count);
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_PROSODY, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}

extern "C" int nesora_prosody_set_mora_length(NesoraProsodyHandle* prosody, size_t phrase_index, size_t mora_index, size_t frame_count) {
    ClearError();
    if (!prosody)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    if (prosody->prosdy.phrases.size() <= phrase_index || prosody->prosdy.phrases[phrase_index].moras.size() <= mora_index)
        return SetError(NESORA_ERROR_OUT_OF_RANGE, __func__, "範囲外だよ。");

    try {
        prosody->prosdy.SetMoraLength(phrase_index, mora_index, frame_count);
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_PROSODY, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}

extern "C" int nesora_prosody_apply_voice(const NesoraHandle* handle, NesoraProsodyHandle* prosody) {
    ClearError();
    if (!handle || !prosody)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        nesora::AdjustPitch(prosody->prosdy.f0, handle->engine.GetVoice().GetData());
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_PROSODY, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}







/*
extern "C" const char* nesora_synthesize(NesoraHandle* handle, const char* text, double* output, size_t size) {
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

extern "C" const char* nesora_synthesize_prosody(NesoraHandle* handle, NesoraProsodyHandle* prosody, double* output, size_t size) {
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
}// */

extern "C" const char* nesora_synthesize_to_wav(NesoraHandle* handle, const char* text, const char* wav) {
    ClearError();
    if (!handle || !text || !wav) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return "Null pointer.";
    }

    try {
        const auto samples = handle->engine.Synthesize(text);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000)) {
            SetError(NESORA_ERROR_FILE, __func__, "ファイルの書き出しに失敗しちゃった。");
            return "Could not write the WAV file.";
        }

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        SetError(NESORA_ERROR_UNKNOWN, __func__, e.what());
        return message;
    }
    catch (...) {
        SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
        return "Unknown native error.";
    }
}

extern "C" const char* nesora_synthesize_prosody_to_wav(NesoraHandle* handle, NesoraProsodyHandle* prosody, const char* wav) {
    ClearError();
    if (!handle || !prosody || !wav) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return "Null pointer.";
    }

    try {
        const auto samples = handle->engine.SynthesizeFromProsody(prosody->prosdy);
        if (!writeWavFile(std::filesystem::u8path(wav), samples, 48000)) {
            SetError(NESORA_ERROR_FILE, __func__, "ファイルの書き出しに失敗しちゃった。");
            return "Could not write the WAV file.";
        }

        return nullptr;  // 成功
    }
    catch (const std::exception& e) {
        static thread_local char message[1024];
        std::snprintf(message, sizeof(message), "%s", e.what());
        SetError(NESORA_ERROR_UNKNOWN, __func__, e.what());
        return message;
    }
    catch (...) {
        SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
        return "Unknown native error.";
    }
}



extern "C" int nesora_synthesize(NesoraHandle* handle, const NesoraProsodyHandle* prosody, NesoraWaveHandle* output) {
    ClearError();
    if (!handle || !prosody || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        output->wave.wave = handle->engine.SynthesizeFromProsody(prosody->prosdy);
        output->wave.samplingFrequency = handle->engine.GetSamplingFrequency();
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_SYNTHESIS, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}

extern "C" int nesora_synthesize_not_adjust_pitch(NesoraHandle* handle, const NesoraProsodyHandle* prosody, NesoraWaveHandle* output) {
    ClearError();
    if (!handle || !prosody || !output)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        output->wave.wave = handle->engine.SynthesizeFromProsody(prosody->prosdy, false);
        output->wave.samplingFrequency = handle->engine.GetSamplingFrequency();
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_SYNTHESIS, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}

extern "C" size_t nesora_wave_get_sample_count(const NesoraWaveHandle* wave) {
    ClearError();
    if (!wave) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return 0;
    }

    return wave->wave.wave.size();
}

extern "C" unsigned int nesora_wave_get_sample_rate(const NesoraWaveHandle* wave) {
    ClearError();
    if (!wave) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return 0;
    }

    return wave->wave.samplingFrequency;
}

extern "C" const double* nesora_wave_get_samples(const NesoraWaveHandle* wave) {
    ClearError();
    if (!wave) {
        SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");
        return {};
    }

    return wave->wave.wave.data();
}





int nesora_prosody_export_json(const NesoraProsodyHandle* prosody, char* output, size_t capacity, size_t* required_size) {
    ClearError();
    if (!prosody || !required_size)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        nlohmann::json j = prosody->prosdy;
        const auto str = j.dump();

        *required_size = str.size() + 1;

        if (!output)
            return 0;

        if (capacity < *required_size)
            return SetError(NESORA_ERROR_BUFFER_TOO_SMALL, __func__, "バッファが小さすぎるよ。");

        std::memcpy(output, str.c_str(), *required_size);

        return NESORA_OK;
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_JSON, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
}

int nesora_prosody_import_json(NesoraProsodyHandle* prosody, const char* json) {
    ClearError();
    if (!prosody || !json)
        return SetError(NESORA_ERROR_INVALID_ARGUMENT, __func__, "引数がNULLだよ。");

    try {
        auto data = nlohmann::json::parse(json).get<nesora::NesoraProsodyData>();

        std::string error;

        if (!data.Validate(&error))
            return SetError(NESORA_ERROR_PROSODY, __func__, error.c_str());

        prosody->prosdy = std::move(data);

        return NESORA_OK;
    }
    catch (const std::exception& e) {
        return SetError(NESORA_ERROR_JSON, __func__, e.what());
    }
    catch (...) {
        return SetError(NESORA_ERROR_UNKNOWN, __func__, "不明なエラーが発生しました。");
    }
    return NESORA_OK;
}
