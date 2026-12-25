#include "NesoraFuru.h"
#include "NesoraProsody.h"

#include <HTS_engine.h>
#include <mecab.h>
#include <njd.h>
#include <jpcommon.h>
#include <jpcommon_rule_utf_8.h>
#include <text2mecab.h>
#include <mecab2njd.h>
#include <njd_set_pronunciation.h>
#include <njd_set_digit.h>
#include <njd_set_accent_phrase.h>
#include <njd_set_accent_type.h>
#include <njd_set_unvoiced_vowel.h>
#include <njd_set_long_vowel.h>
#include <njd2jpcommon.h>

#include <algorithm>
#include <codecvt>
#include <cstdlib>
#include <locale>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>

namespace nesora {

    namespace aqkana {
        inline void push(JPCommon& jp, const std::string& pronunciation, int nucleus) {
            auto* node = static_cast<JPCommonNode*>(std::calloc(1, sizeof(JPCommonNode)));
            if (!node) throw std::bad_alloc();
            JPCommonNode_initialize(node);
            JPCommonNode_set_pron(node, pronunciation.c_str());
            JPCommonNode_set_pos(node, "名詞-普通名詞");
            JPCommonNode_set_ctype(node, "*");
            JPCommonNode_set_cform(node, "*");
            JPCommonNode_set_acc(node, nucleus);
            JPCommonNode_set_chain_flag(node, 0); // 1 ノードで 1 アクセント句
            JPCommon_push(&jp, node);
        }

        inline char32_t katakana(char32_t c) {
            return (c >= U'ぁ' && c <= U'ゖ') ? c + (U'ア' - U'あ') : c;
        }

        inline bool small_kana(char32_t c) {
            return std::u32string_view(U"ァィゥェォャュョヮヵヶ").find(katakana(c))
                != std::u32string_view::npos;
        }

        inline bool supported_mora(const std::string& text) {
            for (std::size_t i = 0; jpcommon_mora_list[i]; i += 3)
                if (text == jpcommon_mora_list[i]) return true;
            return false;
        }

        inline void parse(JPCommon& jp, const std::string& utf8) {
            if (utf8.size() > 1023) throw std::invalid_argument("Split long kana input");
            std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> codec;
            const auto input = codec.from_bytes(utf8);
            if (codec.converted() != utf8.size()) throw std::invalid_argument("Incomplete UTF-8");

            int count = 0, nucleus = 0;
            std::string pronunciation;
            for (std::size_t i = 0; i < input.size();) {
                char32_t c = input[i++];
                if (c == U'?') c = U'？';
                if (c == U'\'') {
                    if (!count || nucleus) throw std::invalid_argument("Misplaced accent mark");
                    nucleus = count;
                    continue;
                }
                if (c == U'/' || c == U'、' || c == U'。' || c == U'？') {
                    if (!count) throw std::invalid_argument("Empty accent phrase");
                    push(jp, pronunciation, nucleus);
                    pronunciation.clear();
                    count = nucleus = 0;
                    if (c == U'？') push(jp, "？", 0);
                    if (c == U'、') {
                        if (i == input.size()) throw std::invalid_argument("Use an internal comma or final period");
                        push(jp, "、", 0);
                    }
                    if ((c == U'。' || c == U'？') && i != input.size())
                        throw std::invalid_argument("Pass one sentence at a time");
                    if (c == U'/' && i == input.size()) throw std::invalid_argument("Expected another phrase");
                    continue;
                }
                const bool devoice = c == U'_';
                if (devoice) {
                    if (i == input.size()) throw std::invalid_argument("Expected katakana after _");
                    c = input[i++];
                }
                if (small_kana(c)) throw std::invalid_argument("Small kana must follow its base kana");
                std::u32string mora(1, c);
                if (i < input.size() && small_kana(input[i])) mora += input[i++];
                auto original = codec.to_bytes(mora);
                for (auto& letter : mora) letter = katakana(letter);
                const auto kana = codec.to_bytes(mora);
                if (devoice) {
                    static constexpr std::string_view allowed = " キ ク スィ ス ティ トゥ ヒ フ ピ プ シ シュ チ チュ ツィ ツ フィ ";
                    if (allowed.find(" " + original + " ") == allowed.npos)
                        throw std::invalid_argument("Unsupported devoicing mark: " + original);
                }
                if (kana == "ー") {
                    if (!count) throw std::invalid_argument("Phrase starts with a long vowel");
                } else if (!supported_mora(kana)) {
                    throw std::invalid_argument("Unsupported kana token: " + original);
                }
                pronunciation += kana;
                if (devoice) pronunciation += JPCOMMON_MORA_UNVOICE;
                ++count;
            }
            if (count) push(jp, pronunciation, nucleus);
        }
    }// namespace aqkana




    void NesoraProsodyData::SetPhoneLength(size_t index, size_t frame_count) {
        if (index >= phones.size())
            throw std::out_of_range("Phone index is outside the prosody data");
        ResizeRegion(phones[index].begin_frame, phones[index].end_frame, frame_count);
    }

    void NesoraProsodyData::SetMoraLength(size_t phrase_index, size_t mora_index, size_t frame_count) {
        if (phrase_index >= phrases.size() || mora_index >= phrases[phrase_index].moras.size())
            throw std::out_of_range("Mora index is outside the prosody data");
        ResizeRegion(phrases[phrase_index].moras[mora_index].begin_frame, phrases[phrase_index].moras[mora_index].end_frame, frame_count);
    }

    void NesoraProsodyData::ResizeRegion(size_t begin, size_t end, size_t new_length) {
        if (begin >= end || end > f0.size())
            throw std::out_of_range("Resize region is outside the F0 data");
        if (new_length == 0)
            throw std::invalid_argument("Region length must be positive");

        const auto old_length = end - begin;
        if (new_length == old_length)
            return;

        const bool growing = new_length > old_length;
        const auto amount = growing ? new_length - old_length : old_length - new_length;
        if (new_length > (std::numeric_limits<size_t>::max)() - begin)
            throw std::length_error("Resized region is too large");
        const auto new_frame_count = f0.size() - old_length;
        if (new_length > (std::numeric_limits<size_t>::max)() - new_frame_count)
            throw std::length_error("Resized F0 data is too large");

        const auto resize_boundary = [=](size_t frame) {
            if (frame <= begin)
                return frame;
            if (frame >= end) {
                if (growing && amount > (std::numeric_limits<size_t>::max)() - frame)
                    throw std::length_error("Resized timeline is too large");
                return growing ? frame + amount : frame - amount;
            }

            const auto scaled = static_cast<long double>(frame - begin) * new_length / old_length;
            return begin + static_cast<size_t>(std::floor(scaled + 0.5L));
        };

        auto resized_phones = phones;
        auto resized_phrases = phrases;
        for (auto& phone : resized_phones) {
            phone.begin_frame = resize_boundary(phone.begin_frame);
            phone.end_frame = resize_boundary(phone.end_frame);
        }
        for (auto& phrase : resized_phrases) {
            for (auto& mora : phrase.moras) {
                mora.begin_frame = resize_boundary(mora.begin_frame);
                mora.end_frame = resize_boundary(mora.end_frame);
            }
        }

        size_t previous_end = 0;
        for (const auto& phone : resized_phones) {
            if (phone.begin_frame != previous_end || phone.begin_frame >= phone.end_frame)
                throw std::invalid_argument("Resize would make a phone interval invalid");
            previous_end = phone.end_frame;
        }
        if (!resized_phones.empty() && previous_end != new_frame_count + new_length)
            throw std::invalid_argument("Resize would make phone and F0 lengths disagree");

        previous_end = 0;
        for (const auto& phrase : resized_phrases) {
            for (const auto& mora : phrase.moras) {
                if (mora.begin_frame < previous_end || mora.begin_frame >= mora.end_frame)
                    throw std::invalid_argument("Resize would make a mora interval invalid");
                previous_end = mora.end_frame;
            }
        }

        std::vector<double> resized_f0;
        resized_f0.reserve(new_frame_count + new_length);
        resized_f0.insert(resized_f0.end(), f0.begin(), f0.begin() + begin);
        for (size_t i = 0; i < new_length; ++i) {
            const auto source_offset = static_cast<size_t>(
                static_cast<long double>(i) * old_length / new_length);
            resized_f0.push_back(f0[begin + source_offset]);
        }
        resized_f0.insert(resized_f0.end(), f0.begin() + end, f0.end());

        phones.swap(resized_phones);
        phrases.swap(resized_phrases);
        f0.swap(resized_f0);
    }

    bool NesoraProsodyData::Validate(std::string* error) const {
        auto fail = [&](const std::string& message) {
            if (error)
                *error = message;
            return false;
            };

        if (error)
            error->clear();

        if (!std::isfinite(frame_seconds) || frame_seconds <= 0.0)
            return fail("frame_seconds がおかしいかも。");

        if (frame_size == 0)
            return fail("frame_size が0だよ。");

        const size_t frame_count = f0.size();

        // 空の解析結果
        if (frame_count == 0) {
            if (!phones.empty() || !phrases.empty())
                return fail("F0と音素情報が一致しないよ。");

            return true;
        }

        // F0の検査
        for (size_t i = 0; i < frame_count; ++i) {
            if (!std::isfinite(f0[i]) || f0[i] < 0.0)
                return fail(
                    "F0がおかしいかも。frame="
                    + std::to_string(i)
                );
        }

        // 音素の検査
        size_t previous_end = 0;

        for (const auto& phone : phones) {
            if (phone.text.empty())
                return fail("音素名が空だよ。");

            if (phone.begin_frame != previous_end)
                return fail("音素が連続してないよ。");

            if (phone.begin_frame >= phone.end_frame)
                return fail("音素の長さがおかしいかも。");

            if (phone.end_frame > frame_count)
                return fail("音素が範囲外だよ。");

            previous_end = phone.end_frame;
        }

        if (previous_end != frame_count)
            return fail("音素とF0の長さが一致しないよ。");

        // アクセント句・モーラの検査
        previous_end = 0;

        for (const auto& phrase : phrases) {
            if (phrase.moras.empty())
                return fail("空のアクセント句があるよ。");

            if (phrase.nucleus < 0 ||
                static_cast<size_t>(phrase.nucleus)
            > phrase.moras.size())
                return fail("アクセント核が範囲外だよ。");

            for (const auto& mora : phrase.moras) {
                if (mora.text.empty())
                    return fail("モーラ名が空だよ。");

                if (mora.begin_frame < previous_end)
                    return fail("モーラが重複してるよ。");

                if (mora.begin_frame >= mora.end_frame)
                    return fail("モーラの長さがおかしいかも。");

                if (mora.end_frame > frame_count)
                    return fail("モーラが範囲外だよ。");

                previous_end = mora.end_frame;
            }
        }

        return true;
    }




	struct NesoraAnalyzer::State {
        Mecab mecab;
        NJD njd;
        JPCommon jp;
        HTS_Engine engine;

        State() {
            Mecab_initialize(&mecab);
            NJD_initialize(&njd);
            JPCommon_initialize(&jp);
            HTS_Engine_initialize(&engine);
        }
        void LoadDictionary(const std::string& dictionary) {
            if (!Mecab_load(&mecab, dictionary.c_str()))
                throw std::runtime_error("Cannot load Open JTalk dictionary: " + dictionary);
        }
        ~State() {
            HTS_Engine_refresh(&engine);  // 1.10 の clear は発話バッファを解放しない
            HTS_Engine_clear(&engine);
            JPCommon_clear(&jp);
            NJD_clear(&njd);
            Mecab_clear(&mecab);
        }
        void reset_utterance() {
            HTS_Engine_refresh(&engine);
            JPCommon_refresh(&jp);
            NJD_refresh(&njd);
            Mecab_refresh(&mecab);
        }
	};

	NesoraAnalyzer::~NesoraAnalyzer() = default;

    NesoraAnalyzer::NesoraAnalyzer(const std::string& dictionary, const std::string& voice) {
        SetAnalyzer(dictionary, voice);
    }

    NesoraAnalyzer::NesoraAnalyzer(const std::string& dictionary, const NesoraRuleProsodyGenerator& generator) {
        SetAnalyzer(dictionary, generator);
    }

    int NesoraAnalyzer::SetAnalyzer(const std::string& dictionary, const std::string& voice) {
        auto next = std::make_unique<State>();
        next->LoadDictionary(dictionary);
        std::string path = voice;
        char* models[] = { path.data() };  // hts_engine 1.10 takes char**
        if (!HTS_Engine_load(&next->engine, models, 1))
            throw std::runtime_error("Cannot load HTS voice: " + voice);
        if (std::strcmp(HTS_Engine_get_fullcontext_label_format(&next->engine), "HTS_TTS_JPN") != 0)
            throw std::invalid_argument("Expected a Japanese HTS_TTS_JPN voice");
        state_ = std::move(next);
        nowAnalyzer = Analyzer::HTS;
        return 0;
    }

    int NesoraAnalyzer::SetAnalyzer(const std::string& dictionary, const NesoraRuleProsodyGenerator& generator) {
        auto next = std::make_unique<State>();
        next->LoadDictionary(dictionary);
        ruleAnalyzer = generator;
        state_ = std::move(next);
        nowAnalyzer = Analyzer::NESORA_RULE;
        return 0;
    }

    NesoraProsodyData NesoraAnalyzer::Analyze(const std::string& utf8, double speed) {
        // 1 回につき有効な UTF-8 の短い発話を入力する。
        if (utf8.size() > 1023 || utf8.find('\0') != std::string::npos)
            throw std::invalid_argument("Expected one short UTF-8 utterance without NUL");
        auto& s = *state_;
        s.reset_utterance();
        if (utf8.empty()) return Synthesize(speed);

        // ASCII の全角化で 1 バイトが最大 3 バイトに増える。
        std::vector<char> normalized(3 * utf8.size() + 1);
        text2mecab(normalized.data(), utf8.c_str());
        if (std::strlen(normalized.data()) > 1023)
            throw std::invalid_argument("Split long input into shorter utterances");
        if (!Mecab_analysis(&s.mecab, normalized.data()))
            throw std::runtime_error("MeCab analysis failed");
        if (!Mecab_get_size(&s.mecab)) return Synthesize(speed);

        mecab2njd(&s.njd, Mecab_get_feature(&s.mecab), Mecab_get_size(&s.mecab));
        njd_set_pronunciation(&s.njd);
        njd_set_digit(&s.njd);
        njd_set_accent_phrase(&s.njd);
        njd_set_accent_type(&s.njd);
        njd_set_unvoiced_vowel(&s.njd);
        njd_set_long_vowel(&s.njd);
        njd2jpcommon(&s.jp, &s.njd);
        return Synthesize(speed);
    }

    NesoraProsodyData NesoraAnalyzer::AnalyzeAques(const std::string& kana, double speed) {
        state_->reset_utterance();
        aqkana::parse(state_->jp, kana);
        auto out = Synthesize(speed);
        if (nowAnalyzer == Analyzer::NESORA_RULE) return out;
        // 入力で無声化を指定した母音は、その区間の F0 も無声とする。
        for (const auto& p : out.phones) {
            if (p.text == "I" || p.text == "U")
                std::fill(out.f0.begin() + p.begin_frame, out.f0.begin() + p.end_frame, 0.0);
        }
        return out;
    }

    namespace {
        void CheckSpeed(double speed) {
            if (!std::isfinite(speed) || speed < 0.25 || speed > 4.0)
                throw std::invalid_argument("Speed must be between 0.25 and 4.0");
        }

        // 初期値は ms。等速時の基本長と有声・無声の判定を同じ表で管理する。
        struct PhoneRule {
            std::string_view name;
            double ms;
            bool voiced;
            double onsetSt = 0.0;  // 子音から同一モーラの母音に引き継ぐ補正量（半音）
            double localSt = 0.0;  // 母音・撥音自体の短い変化（半音）
        };

        constexpr PhoneRule consonants[] = {
            {"k", 55, false, 0.85}, {"ky", 65, false, 0.85}, {"kw", 65, false, 0.85},
            {"g", 45, true, -0.45}, {"gy", 55, true, -0.45}, {"gw", 55, true, -0.45},
            {"s", 85, false, 0.45}, {"sh", 90, false, 0.45},
            {"z", 65, true, -0.25}, {"j", 70, true, -0.25},
            {"t", 45, false, 0.85}, {"ty", 55, false, 0.85},
            {"ch", 75, false, 0.65}, {"ts", 75, false, 0.65},
            {"d", 40, true, -0.45}, {"dy", 50, true, -0.45},
            {"n", 60, true}, {"ny", 70, true}, {"m", 60, true}, {"my", 70, true},
            {"h", 65, false, 0.30}, {"hy", 70, false, 0.30},
            {"f", 70, false, 0.45}, {"v", 60, true, -0.25},
            {"p", 55, false, 0.85}, {"py", 65, false, 0.85},
            {"b", 45, true, -0.45}, {"by", 55, true, -0.45},
            {"r", 35, true}, {"ry", 45, true}, {"y", 45, true}, {"w", 45, true}
        };

        constexpr PhoneRule vowels[] = {
            {"a", 100, true}, {"i", 85, true, 0.0, 0.25}, {"u", 85, true, 0.0, 0.20},
            {"e", 95, true, 0.0, 0.06}, {"o", 100, true, 0.0, 0.04},
            {"A", 100, false}, {"I", 85, false}, {"U", 85, false}, {"E", 95, false}, {"O", 100, false}
        };

        const PhoneRule& ConsonantRule(std::string_view name) {
            for (const auto& rule : consonants)
                if (name == rule.name) return rule;
            throw std::invalid_argument("Unsupported JPCommon phoneme: " + std::string(name));
        }

        PhoneRule SpeechRule(const JPCommonLabelPhoneme& phone, double speed) {
            constexpr double referenceMs = 50.0;
            constexpr double compensation = 0.6;
            constexpr double unvoicedScale = 0.65;
            constexpr double phraseEndScale = 1.12;
            constexpr double utteranceEndScale = 1.35;
            constexpr double longVowelMs = 115.0;
            constexpr double minVowelMs = 20.0;
            constexpr double minConsonantMs = 30.0;

            const std::string_view name = phone.phoneme;
            if (name == "N") return {name, 110.0 / speed, true, 0.0, -0.30};
            if (name == "cl") return {name, 95.0 / speed, false};

            for (const auto& vowel : vowels) {
                if (name != vowel.name) continue;
                const auto& mora = *phone.up;
                double ms = vowel.ms;
                double onsetSt = 0.0;
                double localSt = vowel.localSt;
                if (std::string_view(mora.mora) == JPCOMMON_MORA_LONG_VOWEL) {
                    ms = longVowelMs;
                    localSt = 0.0;  // 長音の途中で母音を再発音しない。
                } else {
                    // 同じモーラ内の子音だけを補償する。母音単独なら子音長は 0。
                    const auto* consonant = mora.head == &phone ? nullptr : &ConsonantRule(mora.head->phoneme);
                    ms -= ((consonant ? consonant->ms : 0.0) - referenceMs) * compensation;
                    if (consonant) onsetSt = consonant->onsetSt;
                }
                if (!vowel.voiced) ms *= unvoicedScale;
                if (!phone.next) ms *= utteranceEndScale;
                else if (mora.up->up->tail->tail == &mora) ms *= phraseEndScale;
                return {name, (std::max)(minVowelMs, ms / speed), vowel.voiced, onsetSt, localSt};
            }

            // 高速時も子音の開始・終了基準の制御点に時間を残す。
            const auto& consonant = ConsonantRule(name);
            return {name, (std::max)(minConsonantMs, consonant.ms / speed), consonant.voiced};
        }

        // 核とモーラ位置は 1 始まり。核 0 は平板型。
        double AccentSemitones(std::size_t position, int nucleus) {
            constexpr double high = 2.0;
            constexpr double low = -2.0;
            if (nucleus == 1) return position == 1 ? high : low;
            if (position == 1) return low;
            return nucleus == 0 || position <= static_cast<std::size_t>(nucleus) ? high : low;
        }

        // 発話を通した自然下降。無音・休止の時間は除き、息継ぎ後も傾きを引き継ぐ。
        void ApplyUtteranceDeclination(NesoraProsodyData& out) {
            constexpr double semitonesPerSecond = 1.2;
            constexpr double maxFall = 3.0;
            std::size_t frames = 0;
            for (const auto& phrase : out.phrases)
                frames += phrase.moras.back().end_frame - phrase.moras.front().begin_frame;
            if (frames < 2) return;

            // 基準音程を中心に、短い発話では下降幅を小さくする。
            const double span = (std::min)(maxFall, frames * out.frame_seconds * semitonesPerSecond);
            std::size_t elapsed = 0;
            for (const auto& phrase : out.phrases) {
                const auto end = phrase.moras.back().end_frame;
                for (auto f = phrase.moras.front().begin_frame; f < end; ++f, ++elapsed) {
                    if (out.f0[f] == 0.0) continue;
                    const double position = static_cast<double>(elapsed) / (frames - 1);
                    out.f0[f] *= std::exp2(span * (0.5 - position) / 12.0);
                }
            }
        }

        struct PitchTarget {
            std::size_t frame;
            double semitones;
        };

        double SmoothStep(double t) {
            return t * t * (3.0 - 2.0 * t);
        }

        // 直前に追加した有声音の入りだけを変え、中央のアクセント目標に戻す。
        void ApplyMicroprosody(NesoraProsodyData& out, const PhoneRule& rule, std::size_t begin) {
            constexpr double strength = 1.0;
            constexpr double decaySeconds = 0.045;
            constexpr double leadSeconds = 0.015;
            if (!rule.voiced || (rule.onsetSt == 0.0 && rule.localSt == 0.0)) return;

            const auto half = (out.f0.size() - begin) / 2;
            const auto decay = (std::min)(half, static_cast<std::size_t>(std::lround(decaySeconds / out.frame_seconds)));
            if (!decay) return;

            // 有声子音の末尾から滑らかに接続する。無声子音には F0 を与えない。
            if (rule.onsetSt != 0.0 && !out.phones.empty() && begin && out.f0[begin - 1] > 0.0) {
                const auto available = begin - out.phones.back().begin_frame;
                const auto lead = (std::min)(available, static_cast<std::size_t>(std::lround(leadSeconds / out.frame_seconds)));
                for (std::size_t i = 1; i < lead; ++i) {
                    const double t = static_cast<double>(i) / lead;
                    out.f0[begin - lead + i] *= std::exp2(strength * rule.onsetSt * SmoothStep(t) / 12.0);
                }
            }

            for (std::size_t i = 0; i < decay; ++i) {
                const double t = static_cast<double>(i) / decay;
                const double onset = rule.onsetSt * (1.0 - SmoothStep(t));
                const double local = rule.localSt * SmoothStep(1.0 - std::abs(2.0 * t - 1.0));
                out.f0[begin + i] *= std::exp2(strength * (onset + local) / 12.0);
            }
        }

        void ApplyAccentPitch(NesoraProsodyData& out) {
            // すべて半音単位。句内の下降は次の句頭で回復し、核による下降は息継ぎまで残る。
            constexpr double fallPerMora = 0.5;
            constexpr double maxPhraseFall = 1.5;
            constexpr double downstepPerAccent = 0.8;
            constexpr double maxDownstep = 2.4;
            double downstep = 0.0;

            // 音素長の確定後、各モーラの末尾音素（母音、N、cl）の中央を目標点とする。
            // 無声区間も時間軸に含め、基準 F0 が 0 のフレームは無声のままにする。
            std::size_t phoneIndex = 0;
            PitchTarget previous{};
            for (std::size_t i = 0; i < out.phrases.size(); ++i) {
                const auto& phrase = out.phrases[i];
                if (phrase.starts_breath_group) downstep = 0.0;
                const auto count = phrase.moras.size();
                const double step = count > 1 ? (std::min)(fallPerMora, maxPhraseFall / (count - 1)) : 0.0;
                for (std::size_t j = 0; j < phrase.moras.size(); ++j) {
                    const auto& mora = phrase.moras[j];
                    while (phoneIndex < out.phones.size() && out.phones[phoneIndex].end_frame < mora.end_frame)
                        ++phoneIndex;
                    if (phoneIndex == out.phones.size() || out.phones[phoneIndex].end_frame != mora.end_frame)
                        throw std::logic_error("Mora does not end at a phone boundary");
                    const auto& tail = out.phones[phoneIndex];
                    const double level = AccentSemitones(j + 1, phrase.nucleus) - downstep - step * j;
                    const PitchTarget target{(tail.begin_frame + tail.end_frame) / 2, level};
                    if (j == 0 && (i == 0 || phrase.starts_breath_group))
                        previous = {mora.begin_frame, target.semitones};

                    // 休止のない句境界でも半音単位の滑らかな補間を続ける。
                    for (auto f = previous.frame; f < target.frame; ++f) {
                        if (out.f0[f] == 0.0) continue;
                        const double t = double(f - previous.frame) / double(target.frame - previous.frame);
                        const double weight = SmoothStep(t);
                        const double st = previous.semitones + weight * (target.semitones - previous.semitones);
                        out.f0[f] *= std::exp2(st / 12.0);
                    }
                    previous = target;
                }

                // 平板句では累積値を維持し、尾高を含む有核句の後だけ下げる。
                if (phrase.nucleus > 0)
                    downstep = (std::min)(maxDownstep, downstep + downstepPerAccent);

                // 呼気段落の最後の目標点から母音末までは、その高さを保つ。
                if (i + 1 == out.phrases.size() || out.phrases[i + 1].starts_breath_group) {
                    const double ratio = std::exp2(previous.semitones / 12.0);
                    for (auto f = previous.frame; f < phrase.moras.back().end_frame; ++f)
                        out.f0[f] *= ratio;
                }
            }
        }

        // 最後の有声母音または撥音の中央から、文の種類に応じた終点まで滑らかに動かす。
        void ApplySentenceEnding(NesoraProsodyData& out, const JPCommonLabel& label) {
            constexpr std::string_view endingPhones = "aiueoN";
            constexpr double questionRise = 4.5;
            constexpr double statementFall = -2.0;
            if (!label.accent_tail) return;
            const auto* emotion = label.accent_tail->emotion;
            const bool question = emotion && std::string_view(emotion) == JPCOMMON_FLAG_QUESTION;
            const double shift = question ? questionRise : statementFall;

            // 「デ_ス」などは無声の末尾を飛ばす。休止を越えて前の句には戻らない。
            for (auto it = out.phones.rbegin(); it != out.phones.rend(); ++it) {
                if (it->text == JPCOMMON_PHONEME_SHORT_PAUSE) break;
                if (it->text.size() != 1 || endingPhones.find(it->text[0]) == std::string_view::npos)
                    continue;
                const auto center = (it->begin_frame + it->end_frame) / 2;
                const auto last = it->end_frame - 1;
                if (last <= center) return;
                // 中央の高さを起点にし、後続する無声モーラへの補間で向きが逆転するのを防ぐ。
                const double startHz = out.f0[center];
                for (auto f = center + 1; f <= last; ++f) {
                    const double t = static_cast<double>(f - center) / (last - center);
                    out.f0[f] = startHz * std::exp2(shift * SmoothStep(t) / 12.0);
                }
                return;
            }
        }

        // ラベル列の両端の sil は音素リストに含まれない。pau はモーラに属さない。
        template<class Duration>
        void BuildSegments(const JPCommonLabel& label, NesoraProsodyData& out, Duration duration) {
            const auto* phone = label.phoneme_head;
            std::size_t frame = 0;
            for (int i = 0; i < label.size; ++i) {
                const bool edge = i == 0 || i == label.size - 1;
                if (!edge && !phone)
                    throw std::runtime_error("Missing JPCommon phoneme");
                const char* text = edge ? "sil" : phone->phoneme;
                const auto begin = frame;
                frame += duration(edge ? nullptr : phone);
                out.phones.push_back({text, begin, frame});
                if (edge) continue;

                if (const auto* mora = phone->up) {
                    const auto* phrase = mora->up->up;
                    if (phone == phrase->head->head->head)
                        out.phrases.push_back({phrase->accent, phrase == phrase->up->head, {}});
                    auto& moras = out.phrases.back().moras;
                    if (phone == mora->head)
                        moras.push_back({mora->mora, begin, frame});
                    else
                        moras.back().end_frame = frame;
                }
                phone = phone->next;
            }
            if (phone || frame != out.f0.size())
                throw std::runtime_error("Phone durations and F0 length disagree");
        }
    }

    NesoraProsodyData NesoraAnalyzer::Synthesize(double speed) {
        auto& jp = state_->jp;
        if (jp.head) JPCommon_make_label(&jp);
        if (nowAnalyzer == Analyzer::NESORA_RULE)
            return ruleAnalyzer.Analyze(jp, speed);
        if (nowAnalyzer == Analyzer::HTS)
            return SynthesizeHTS(speed);
        throw std::logic_error("No prosody generator selected");
    }

    NesoraProsodyData NesoraAnalyzer::SynthesizeHTS(double speed) {
        CheckSpeed(speed);
        auto& s = *state_;
        auto* engine = &s.engine;
        NesoraProsodyData out{};
        out.frame_seconds = static_cast<double>(HTS_Engine_get_fperiod(engine))
                        / HTS_Engine_get_sampling_frequency(engine);
        out.frame_size = HTS_Engine_get_fperiod(engine);
        const int count = JPCommon_get_label_size(&s.jp);
        if (count <= 2) return out;

        HTS_Engine_set_speed(engine, speed);
        if (!HTS_Engine_synthesize_from_strings(engine, JPCommon_get_label_feature(&s.jp), count))
            throw std::runtime_error("HTS synthesis failed");

        const auto frame_count = HTS_Engine_get_total_frame(engine);
        out.f0.reserve(frame_count);
        for (std::size_t i = 0; i < frame_count; ++i) {
            const double lf0 = HTS_Engine_get_generated_parameter(engine, 1, i, 0);
            out.f0.push_back(lf0 == HTS_NODATA ? 0.0 : std::exp(lf0));
        }

        const auto states_per_phone = HTS_Engine_get_nstate(engine);
        std::size_t state = 0;
        BuildSegments(*s.jp.label, out, [&](const JPCommonLabelPhoneme*) {
            std::size_t frames = 0;
            for (std::size_t j = 0; j < states_per_phone; ++j)
                frames += HTS_Engine_get_state_duration(engine, state++);
            return frames;
        });
        return out;
    }

    NesoraProsodyData NesoraRuleProsodyGenerator::Analyze(const JPCommon& jp, double speed) const {
        CheckSpeed(speed);
        // 48 kHz、5 ms/フレーム。前後の無音と句読点の休止は話速によらず一定。
        constexpr double silenceMs = 100.0;
        constexpr double pauseMs = 180.0;
        constexpr double baseHz = 200.0;
        NesoraProsodyData out{0.005, 240, {}, {}, {}};
        if (!jp.head) return out;
        if (!jp.label) throw std::invalid_argument("JPCommon labels have not been generated");
        if (jp.label->size <= 2) return out;

        const double frameMs = 1000.0 * out.frame_seconds;
        double elapsedMs = 0.0;
        BuildSegments(*jp.label, out, [&](const JPCommonLabelPhoneme* phone) {
            PhoneRule rule{"sil", silenceMs, false};
            if (phone) {
                if (std::string_view(phone->phoneme) == JPCOMMON_PHONEME_SHORT_PAUSE)
                    rule = {"pau", pauseMs, false};
                else
                    rule = SpeechRule(*phone, speed);
            }
            // 個別に長さを丸めず、累積終了時刻を丸めて発話全体のずれを抑える。
            elapsedMs += rule.ms;
            const auto end = static_cast<std::size_t>(std::llround(elapsedMs / frameMs));
            const auto frames = (std::max)(end, out.f0.size() + 1) - out.f0.size();
            const auto begin = out.f0.size();
            out.f0.insert(out.f0.end(), frames, rule.voiced ? baseHz : 0.0);
            ApplyMicroprosody(out, rule, begin);
            return frames;
        });
        ApplyAccentPitch(out);
        ApplyUtteranceDeclination(out);
        ApplySentenceEnding(out, *jp.label);
        std::string error;
        if (!out.Validate(&error)) throw std::runtime_error(error);
        return out;
    }

} // namespace nesora
