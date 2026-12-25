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

	NesoraAnalyzer::NesoraAnalyzer(const std::string& dictionary, const std::string& voice)
        : state_(std::make_unique<State>()) {
        if (!Mecab_load(&state_->mecab, dictionary.c_str()))
            throw std::runtime_error("Cannot load Open JTalk dictionary: " + dictionary);
        std::string path = voice;
        char* models[] = { path.data() };  // hts_engine 1.10 takes char**
        if (!HTS_Engine_load(&state_->engine, models, 1))
            throw std::runtime_error("Cannot load HTS voice: " + voice);
        if (std::strcmp(HTS_Engine_get_fullcontext_label_format(&state_->engine), "HTS_TTS_JPN") != 0)
            throw std::invalid_argument("Expected a Japanese HTS_TTS_JPN voice");
    }

    int NesoraAnalyzer::SetAnalyzer(const std::string& dictionary, const std::string& voice) {
        if (!Mecab_load(&state_->mecab, dictionary.c_str()))
            throw std::runtime_error("Cannot load Open JTalk dictionary: " + dictionary);
        std::string path = voice;
        char* models[] = { path.data() };  // hts_engine 1.10 takes char**
        if (!HTS_Engine_load(&state_->engine, models, 1))
            throw std::runtime_error("Cannot load HTS voice: " + voice);
        if (std::strcmp(HTS_Engine_get_fullcontext_label_format(&state_->engine), "HTS_TTS_JPN") != 0)
            throw std::invalid_argument("Expected a Japanese HTS_TTS_JPN voice");
        nowAnalyzer = Analyzer::HTS;
        return 0;
    }

    int NesoraAnalyzer::SetAnalyzer(const std::string& dictionary, const NesorRuleaProsodyGenerater& voice) {
        if (!Mecab_load(&state_->mecab, dictionary.c_str()))
            throw std::runtime_error("Cannot load Open JTalk dictionary: " + dictionary);

        ruleAnalyzer = voice;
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
        // 入力で無声化を指定した母音は、その区間の F0 も無声とする。
        for (const auto& p : out.phones) {
            if (p.text == "I" || p.text == "U")
                std::fill(out.f0.begin() + p.begin_frame, out.f0.begin() + p.end_frame, 0.0);
        }
        return out;
    }

    NesoraProsodyData NesoraAnalyzer::Synthesize(double speed) {
        if (nowAnalyzer == Analyzer::HTS)
            return SynthesizeHTS(speed);
        if (nowAnalyzer == Analyzer::NONE)
            return {};

        return ruleAnalyzer.Analyze(&s.jp, speed);
    }

    NesoraProsodyData NesoraAnalyzer::SynthesizeHTS(double speed) {
        if (!std::isfinite(speed) || speed < 0.25 || speed > 4.0)
            throw std::invalid_argument("Sample supports speed from 0.25 to 4.0");
        auto& s = *state_;
        auto* engine = &s.engine;
        NesoraProsodyData out{};
        out.frame_seconds = static_cast<double>(HTS_Engine_get_fperiod(engine))
                        / HTS_Engine_get_sampling_frequency(engine);
        out.frame_size = HTS_Engine_get_fperiod(engine);
        if (!s.jp.head) return out;
        JPCommon_make_label(&s.jp);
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

        // 1 ラベル = 1 音素。ラベル列の両端には sil が追加される。
        auto* phone = s.jp.label->phoneme_head;
        const auto states_per_phone = HTS_Engine_get_nstate(engine);
        std::size_t frame = 0, state = 0;
        for (int i = 0; i < count; ++i) {
            const auto begin = frame;
            for (std::size_t j = 0; j < states_per_phone; ++j)
                frame += HTS_Engine_get_state_duration(engine, state++);
            if (i == 0 || i == count - 1) {
                out.phones.push_back({ "sil", begin, frame });
                continue;
            }
            out.phones.push_back({ phone->phoneme, begin, frame });
            auto* mora = phone->up;   // pau には所属モーラがない
            if (mora) {
                auto* phrase = mora->up->up;
                if (phone == phrase->head->head->head)
                    out.phrases.push_back({ phrase->accent, phrase == phrase->up->head,{} });
                auto& moras = out.phrases.back().moras;
                if (phone == mora->head)
                    moras.push_back({ mora->mora, begin, frame });
                else
                    moras.back().end_frame = frame;
            }
            phone = phone->next;
        }
        if (frame != frame_count)
            throw std::runtime_error("Phone durations and F0 length disagree");
        return out;
    }









    NesoraProsodyData NesorRuleaProsodyGenerater::Analyze(const JPCommon& jp, double speed = 1.0) {

    }


} // namespace NesoraFuru