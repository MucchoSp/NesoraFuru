#pragma once

#include <string_view>
#include <vector>

namespace nesora {
    struct PhoneRule {
        std::string_view name;
        double ms;
        bool voiced;
        double onsetSt = 0.0;  // 子音から同一モーラの母音に引き継ぐ補正量（半音）
        double localSt = 0.0;  // 母音・撥音自体の短い変化（半音）
    };

    // ルール韻律の組み込み値。時間は ms、音程差は半音。
    struct RuleProsodySettings {
        double silenceMs = 100.0;
        double pauseMs = 180.0;
        double referenceMs = 50.0;
        double compensation = 0.6;
        double unvoicedScale = 0.65;
        double phraseEndScale = 1.12;
        double utteranceEndScale = 1.35;
        double longVowelMs = 115.0;
        double minVowelMs = 20.0;
        double minConsonantMs = 30.0;

        double baseHz = 200.0;
        double highSt = 2.0;
        double lowSt = -2.0;
        double declinationStPerSecond = 1.2;
        double maxDeclinationSt = 3.0;
        double fallPerMoraSt = 0.5;
        double maxPhraseFallSt = 1.5;
        double downstepPerAccentSt = 0.8;
        double maxDownstepSt = 2.4;
        double questionSt = 4.5;
        double statementSt = -2.0;

        double strength = 1.0;
        double decayMs = 45.0;
        double leadMs = 15.0;

        PhoneRule nasal{"N", 110.0, true, 0.0, -0.30};
        PhoneRule closure{"cl", 95.0, false};
        std::vector<PhoneRule> consonants = {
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

        std::vector<PhoneRule> vowels = {
            {"a", 100, true}, {"i", 85, true, 0.0, 0.25}, {"u", 85, true, 0.0, 0.20},
            {"e", 95, true, 0.0, 0.06}, {"o", 100, true, 0.0, 0.04},
            {"A", 100, false}, {"I", 85, false}, {"U", 85, false}, {"E", 95, false}, {"O", 100, false}
        };
    };
} // namespace nesora
