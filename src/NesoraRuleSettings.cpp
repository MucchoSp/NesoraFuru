#include "NesoraProsody.h"
#include "NesoraRuleSettings.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>

namespace nesora {
    namespace {
        using Json = nlohmann::json;

        struct Parameter {
            double& target;
            double lower;
            double upper;
        };
        using Parameters = std::map<std::string_view, Parameter>;

        // 入れ子の表を先に取り出し、残ったキーはすべて数値パラメーターとして検査する。
        Json TakeSection(Json& parent, const char* key) {
            auto it = parent.find(key);
            if (it == parent.end()) return Json::object();
            if (!it->is_object())
                throw std::invalid_argument(std::string(key) + " must be an object");
            auto section = std::move(*it);
            parent.erase(it);
            return section;
        }

        void ReadNumbers(const Json& section, const std::string& name, const Parameters& fields) {
            for (const auto& [key, value] : section.items()) {
                const auto it = fields.find(key);
                const auto path = name + "." + key;
                if (it == fields.end()) throw std::invalid_argument("Unknown parameter: " + path);
                if (!value.is_number()) throw std::invalid_argument(path + " must be a number");
                const auto& field = it->second;
                const auto number = value.get<double>();
                if (!std::isfinite(number) || number < field.lower || number > field.upper)
                    throw std::invalid_argument(path + " must be in [" + std::to_string(field.lower)
                                                + ", " + std::to_string(field.upper) + "]");
                field.target = number;
            }
        }

        void ReadSettings(Json root, RuleProsodySettings& r) {
            if (!root.is_object()) throw std::invalid_argument("Expected a JSON object");
            for (const auto key : {"version", "formatVersion"}) {
                if (root.contains(key) && (!root.at(key).is_number_integer() || root.at(key) != 1))
                    throw std::invalid_argument("Expected prosody format version 1");
                root.erase(key);
            }
            if (root.contains("type") && root.at("type") != "rule")
                throw std::invalid_argument("Expected type 'rule'");
            root.erase("type");
            auto duration = TakeSection(root, "duration");
            auto pitch = TakeSection(root, "pitch");
            auto micro = TakeSection(root, "microprosody");
            if (!root.empty()) throw std::invalid_argument("Unknown parameter: " + root.begin().key());

            Parameters lengths, onsets, locals;
            for (auto& c : r.consonants) {
                lengths.emplace(c.name, Parameter{c.ms, 5, 1000});
                onsets.emplace(c.name, Parameter{c.onsetSt, -6, 6});
            }
            for (auto& v : r.vowels) {
                lengths.emplace(v.name, Parameter{v.ms, 5, 1000});
                if (v.voiced) locals.emplace(v.name, Parameter{v.localSt, -6, 6});
            }
            lengths.emplace(r.nasal.name, Parameter{r.nasal.ms, 5, 1000});
            lengths.emplace(r.closure.name, Parameter{r.closure.ms, 5, 1000});
            locals.emplace(r.nasal.name, Parameter{r.nasal.localSt, -6, 6});

            ReadNumbers(TakeSection(duration, "phoneMs"), "duration.phoneMs", lengths);
            ReadNumbers(duration, "duration", {
                {"silenceMs", {r.silenceMs, 5, 10000}},
                {"pauseMs", {r.pauseMs, 5, 10000}},
                {"referenceMs", {r.referenceMs, 0, 1000}},
                {"compensation", {r.compensation, 0, 1}},
                {"unvoicedScale", {r.unvoicedScale, 0.01, 4}},
                {"phraseEndScale", {r.phraseEndScale, 0.01, 4}},
                {"utteranceEndScale", {r.utteranceEndScale, 0.01, 4}},
                {"longVowelMs", {r.longVowelMs, 5, 1000}},
                {"minVowelMs", {r.minVowelMs, 5, 1000}},
                {"minConsonantMs", {r.minConsonantMs, 5, 1000}}
            });
            ReadNumbers(pitch, "pitch", {
                {"baseHz", {r.baseHz, 20, 2000}},
                {"highSt", {r.highSt, -24, 24}},
                {"lowSt", {r.lowSt, -24, 24}},
                {"declinationStPerSecond", {r.declinationStPerSecond, 0, 24}},
                {"maxDeclinationSt", {r.maxDeclinationSt, 0, 24}},
                {"fallPerMoraSt", {r.fallPerMoraSt, 0, 24}},
                {"maxPhraseFallSt", {r.maxPhraseFallSt, 0, 24}},
                {"downstepPerAccentSt", {r.downstepPerAccentSt, 0, 24}},
                {"maxDownstepSt", {r.maxDownstepSt, 0, 24}},
                {"questionSt", {r.questionSt, -24, 24}},
                {"statementSt", {r.statementSt, -24, 24}}
            });
            ReadNumbers(TakeSection(micro, "onsetSt"), "microprosody.onsetSt", onsets);
            ReadNumbers(TakeSection(micro, "localSt"), "microprosody.localSt", locals);
            ReadNumbers(micro, "microprosody", {
                {"strength", {r.strength, 0, 4}},
                {"decayMs", {r.decayMs, 0, 1000}},
                {"leadMs", {r.leadMs, 0, 1000}}
            });
        }
    }

    NesoraRuleProsodyGenerator::NesoraRuleProsodyGenerator() {
        static const auto defaults = std::make_shared<const RuleProsodySettings>();
        settings_ = defaults;
    }

    NesoraRuleProsodyGenerator::NesoraRuleProsodyGenerator(const std::string& prosodyPath) {
        std::ifstream file(std::filesystem::u8path(prosodyPath), std::ios::binary);
        if (!file) throw std::ios_base::failure("Cannot open prosody file: " + prosodyPath);
        auto settings = std::make_shared<RuleProsodySettings>();
        try {
            ReadSettings(Json::parse(file), *settings);
        }
        catch (const Json::exception& e) {
            throw std::invalid_argument(prosodyPath + ": " + e.what());
        }
        catch (const std::invalid_argument& e) {
            throw std::invalid_argument(prosodyPath + ": " + e.what());
        }
        settings_ = std::move(settings);
    }
} // namespace nesora
