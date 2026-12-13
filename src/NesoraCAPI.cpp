#include "NesoraFuru.h"
#include <cstdio>
#include <exception>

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
        furu.SetAnalyzer(new nesora::NesoraAnalyzer(dictionary, model));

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
        furu.SetAnalyzer(new nesora::NesoraAnalyzer("..\\dictionaries\\open_jtalk_dic_utf_8-1.11", "..\\dictionaries\\MMDAgent_Example-1.8\\Voice\\mei\\mei_normal.htsvoice"));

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
        furu.SetAnalyzer(new nesora::NesoraAnalyzer(dictionary, model));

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



