#pragma once

#ifdef __cplusplus
extern "C" {
#endif

    // インスタンス
    typedef struct NesoraHandle NesoraHandle;
    typedef struct NesoraProsodyHandle NesoraProsodyHandle;

    // インスタンス管理
    NesoraHandle* nesora_create(void);
    NesoraProsodyHandle* nesora_create_prosody(void);

    void nesora_destroy(NesoraHandle* handle);
    void nesora_destroy_prosody(NesoraProsodyHandle* handle);

    // 辞書・韻律モデル
    void nesora_set_openjtalk_analyzer(
        NesoraHandle* handle,
        const char* dictionary,
        const char* model
    );

    // 声
    int nesora_load_voice(
        NesoraHandle* handle,
        const char* filepath
    );
    int nesora_load_voice_json(
        NesoraHandle* handle,
        const char* json
    );
    double nesora_get_voice_f0(
        NesoraHandle* handle
    );

    // 韻律
    int nesora_analyze(
        NesoraHandle* handle,
        const char* text,
        NesoraProsodyHandle* output
    );
    int nesora_analyze_aques(
        NesoraHandle* handle,
        const char* text,
        NesoraProsodyHandle* output
    );

    // 合成
    const char* nesora_synthesize(
        NesoraHandle* handle,
        const char* text,
        double* output,
        size_t size
    );
    const char* nesora_synthesize_prosody(
        NesoraHandle* handle,
        NesoraProsodyHandle* prosody,
        double* output,
        size_t size
    );
    const char* nesora_synthesize_to_wav(
        NesoraHandle* handle,
        const char* text,
        const char* wav
    );
    const char* nesora_synthesize_prosody_to_wav(
        NesoraHandle* handle,
        NesoraProsodyHandle* prosody,
        const char* wav
    );

#ifdef __cplusplus
}
#endif