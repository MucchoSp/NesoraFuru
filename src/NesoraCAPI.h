#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

    // インスタンス
    typedef struct NesoraHandle NesoraHandle;
    typedef struct NesoraProsodyHandle NesoraProsodyHandle;
    typedef struct NesoraWaveHandle NesoraWaveHandle;

    // インスタンス管理
    NesoraHandle* nesora_create(void);
    NesoraProsodyHandle* nesora_create_prosody(void);
    NesoraWaveHandle* nesora_create_wave(void);

    void nesora_destroy(NesoraHandle* handle);
    void nesora_destroy_prosody(NesoraProsodyHandle* handle);
    void nesora_destroy_wave(NesoraWaveHandle* handle);

    // データ
    typedef struct NesoraSegmentInfo {
        const char* text;
        size_t begin_frame;
        size_t end_frame;
    } NesoraSegmentInfo;

    typedef struct NesoraAccentPhraseInfo {
        int nucleus;
        int starts_breath_group;
        size_t mora_count;
    } NesoraAccentPhraseInfo;


    // 互換 API。model は NULL 可、指定しても読み込まず音諳の初期韻律を使用する。
    int nesora_set_openjtalk_analyzer(NesoraHandle* handle, const char* dictionary, const char* model);

    // ルール韻律（音素ごとの継続時間、アクセント・自然下降・ダウンステップ・マイクロプロソディ・語尾による F0、48 kHz）。HTS モデルは不要。
    int nesora_set_rule_analyzer(NesoraHandle* handle, const char* dictionary);

    // UTF-8 のパスで prosody.json を指定する。失敗時は現在の解析器を維持する。
    int nesora_set_rule_analyzer_from_file(NesoraHandle* handle, const char* dictionary, const char* prosody_path);

    // 声。ファイル・JSON とも、読み込み失敗時は現在の声を維持する。
    int nesora_load_voice(NesoraHandle* handle, const char* filepath);
    int nesora_load_voice_json(NesoraHandle* handle, const char* json);
    double nesora_get_voice_f0(NesoraHandle* handle);

    // 韻律
    int nesora_analyze(NesoraHandle* handle, const char* text, NesoraProsodyHandle* output);
    int nesora_analyze_aques(NesoraHandle* handle, const char* text, NesoraProsodyHandle* output);

    double nesora_prosody_get_frame_seconds(const NesoraProsodyHandle* prosody);
    size_t nesora_prosody_get_frame_size(const NesoraProsodyHandle* prosody);
    size_t nesora_prosody_get_frame_count(const NesoraProsodyHandle* prosody);
    size_t nesora_prosody_get_phone_count(const NesoraProsodyHandle* prosody);
    int nesora_prosody_get_phone(const NesoraProsodyHandle* prosody, size_t index, NesoraSegmentInfo* output);
    size_t nesora_prosody_get_phrase_count(const NesoraProsodyHandle* prosody);
    int nesora_prosody_get_phrase(const NesoraProsodyHandle* prosody, size_t phrase_index, NesoraAccentPhraseInfo* output);
    int nesora_prosody_get_mora(const NesoraProsodyHandle* prosody, size_t phrase_index, size_t mora_index, NesoraSegmentInfo* output);
    int nesora_prosody_get_f0(const NesoraProsodyHandle* prosody, double* output, size_t capacity);

    int nesora_prosody_set_f0(NesoraProsodyHandle* prosody, const double* input, size_t count);
    int nesora_prosody_set_phone_length(NesoraProsodyHandle* prosody, size_t phone_index, size_t frame_count);
    int nesora_prosody_set_mora_length(NesoraProsodyHandle* prosody, size_t phrase_index, size_t mora_index, size_t frame_count);

    int nesora_prosody_apply_voice(const NesoraHandle* handle, NesoraProsodyHandle* prosody);

    // 合成
    //const char* nesora_synthesize(NesoraHandle* handle, const char* text, double* output, size_t size);
    //const char* nesora_synthesize_prosody(NesoraHandle* handle, NesoraProsodyHandle* prosody, double* output, size_t size);
    // WAV 出力は成功時に NULL を返す。音声が空の場合や保存に失敗した場合は出力先を変更しない。
    const char* nesora_synthesize_to_wav(NesoraHandle* handle, const char* text, const char* wav);
    const char* nesora_synthesize_prosody_to_wav(NesoraHandle* handle, NesoraProsodyHandle* prosody, const char* wav);

    int nesora_synthesize(NesoraHandle* handle, const NesoraProsodyHandle* prosody, NesoraWaveHandle* output);
    int nesora_synthesize_not_adjust_pitch(NesoraHandle* handle, const NesoraProsodyHandle* prosody, NesoraWaveHandle* output);
    size_t nesora_wave_get_sample_count(const NesoraWaveHandle* wave);
    unsigned int nesora_wave_get_sample_rate(const NesoraWaveHandle* wave);
    const double* nesora_wave_get_samples(const NesoraWaveHandle* wave);

    // 管理
    const char* nesora_get_version(void);
    unsigned int nesora_get_abi_version(void);
    const char* nesora_get_last_error(void);
    int nesora_get_last_error_code(void);

    int nesora_prosody_export_json(const NesoraProsodyHandle* prosody, char* output, size_t capacity, size_t* required_size);
    int nesora_prosody_import_json(NesoraProsodyHandle* prosody, const char* json);

    // エラー
    typedef enum NesoraResult {
        NESORA_OK = 0,                              // もーまんたい

        NESORA_ERROR_INVALID_ARGUMENT = -1,         // 引数が無効
        NESORA_ERROR_OUT_OF_RANGE = -2,             // 範囲外
        NESORA_ERROR_BUFFER_TOO_SMALL = -3,         // バッファが小さすぎる
        NESORA_ERROR_NOT_INITIALIZED = -4,          // 初期化されてない
        NESORA_ERROR_FAILED_TO_GENERATE_HANDLE = -5,// ハンドルの生成に失敗した

        NESORA_ERROR_VOICE = -10,               // 声のエラー
        NESORA_ERROR_DICTIONARY = -11,          // 辞書のエラー
        NESORA_ERROR_ANALYSIS = -12,            // 分析のエラー
        NESORA_ERROR_PROSODY = -13,             // 韻律のエラー
        NESORA_ERROR_SYNTHESIS = -14,           // 合成のエラー

        NESORA_ERROR_JSON = -20,                // json関係のエラー
        NESORA_ERROR_FILE = -21,                // ファイル関係のエラー

        NESORA_ERROR_UNKNOWN = -100             // しらん
    } NesoraResult;

#ifdef __cplusplus
}
#endif
