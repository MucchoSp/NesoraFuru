// 韻律関係
// Copyright (c) MucchoSP. All right reserved.
#pragma once

#include <cstdio>
#include <jpcommon.h>
#include <memory>

#include <fstream>
#include <cmath>
#include <vector>
#include <string>

#include <nlohmann/json.hpp>

#include "NesoraType.h"
#include "NesoraGenericClass.h"

#ifndef NESORA_FURU_PROSODY
#define NESORA_FURU_PROSODY

namespace nesora {

	struct NesoraSegment {
		std::string text;
		size_t begin_frame, end_frame;
	};

	struct NesoraAccentPhrase {
		int nucleus;
		bool starts_breath_group;
		std::vector<NesoraSegment> moras;
	};

	struct NesoraProsodyData {
		double frame_seconds;
		size_t frame_size;
		std::vector<NesoraSegment> phones;
		std::vector<NesoraAccentPhrase> phrases;
		std::vector<double> f0;

		void SetPhoneLength(size_t index, size_t frame_count);
		void SetMoraLength(size_t phrase_index, size_t mora_index, size_t frame_count);
		void ResizeRegion(size_t begin, size_t end, size_t new_length);

		bool Validate(std::string* error = nullptr) const;
	};

	struct RuleProsodySettings;

	// JPCommon_make_label 済みの発話を、HTS モデルなしで韻律に変換する。
	class NesoraRuleProsodyGenerator {
	public:
		NesoraRuleProsodyGenerator();
		explicit NesoraRuleProsodyGenerator(const std::string& prosodyPath);
		NesoraProsodyData Analyze(const JPCommon& jp, double speed = 1.0) const;

	private:
		std::shared_ptr<const RuleProsodySettings> settings_;
	};

	using NesorRuleaProsodyGenerater = NesoraRuleProsodyGenerator;

	// OpenJTalkとのやり取り
	class NesoraAnalyzer {
	public:

		NesoraAnalyzer(const std::string& dictionary, const std::string& voice);
		NesoraAnalyzer(const std::string& dictionary, const NesoraRuleProsodyGenerator& generator);
		~NesoraAnalyzer();

		int SetAnalyzer(const std::string& dictionary, const std::string& voice);
		int SetAnalyzer(const std::string& dictionary, const NesoraRuleProsodyGenerator& generator);

		NesoraProsodyData Analyze(const std::string& script, double speed = 1.0);
		NesoraProsodyData AnalyzeAques(const std::string& kana, double speed = 1.0);

	private:

		NesoraProsodyData Synthesize(double speed);
		NesoraProsodyData SynthesizeHTS(double speed);
		struct State;
		std::unique_ptr<State> state_;

		NesoraRuleProsodyGenerator ruleAnalyzer;

		enum class Analyzer {
			NONE,
			HTS,
			NESORA_RULE
		} nowAnalyzer = Analyzer::NONE;

	};

	inline void from_json(const nlohmann::json& j, NesoraSegment& p) {
		if (!j.contains("text")) {
			throw std::invalid_argument("textがないよ");
			return;
		}
		if (!j.contains("begin_frame")) {
			throw std::invalid_argument("begin_frameがないよ");
			return;
		}
		if (!j.contains("end_frame")) {
			throw std::invalid_argument("end_frameがないよ");
			return;
		}

		p.text = j.at("text").get<std::string>();
		p.begin_frame = j.at("begin_frame").get<size_t>();
		p.end_frame = j.at("end_frame").get<size_t>();
	}

	inline void from_json(const nlohmann::json& j, NesoraAccentPhrase& p) {
		if (!j.contains("nucleus")) {
			throw std::invalid_argument("nucleusがないよ");
			return;
		}
		if (!j.contains("starts_breath_group")) {
			throw std::invalid_argument("starts_breath_groupがないよ");
			return;
		}
		if (!j.contains("moras")) {
			throw std::invalid_argument("morasがないよ");
			return;
		}

		p.nucleus = j.at("nucleus").get<int>();
		p.starts_breath_group = j.at("starts_breath_group").get<bool>();
		p.moras = j.at("moras").get<std::vector<NesoraSegment>>();
	}

	inline void from_json(const nlohmann::json& j, NesoraProsodyData& p) {
		if (!j.contains("frame_seconds")) {
			throw std::invalid_argument("frame_secondsがないよ");
			return;
		}
		if (!j.contains("frame_size")) {
			throw std::invalid_argument("frame_sizeがないよ");
			return;
		}
		if (!j.contains("phones")) {
			throw std::invalid_argument("phonesがないよ");
			return;
		}
		if (!j.contains("phrases")) {
			throw std::invalid_argument("phrasesがないよ");
			return;
		}
		if (!j.contains("f0")) {
			throw std::invalid_argument("f0がないよ");
			return;
		}

		p.frame_seconds = j.at("frame_seconds").get<double>();
		p.frame_size = j.at("frame_size").get<size_t>();
		p.phones = j.at("phones").get<std::vector<NesoraSegment>>();
		p.phrases = j.at("phrases").get<std::vector<NesoraAccentPhrase>>();
		p.f0 = j.at("f0").get<std::vector<double>>();
	}

	inline void to_json(nlohmann::json& j, const NesoraSegment& p) {
		j = nlohmann::json{
			{ "text", p.text },
			{ "begin_frame", p.begin_frame },
			{ "end_frame", p.end_frame }
		};
	}

	inline void to_json(nlohmann::json& j, const NesoraAccentPhrase& p) {
		j = nlohmann::json{
			{ "nucleus", p.nucleus },
			{ "starts_breath_group", p.starts_breath_group },
			{ "moras", p.moras }
		};
	}

	inline void to_json(nlohmann::json& j, const NesoraProsodyData& p) {
		j = nlohmann::json{
			{ "frame_seconds", p.frame_seconds },
			{ "frame_size", p.frame_size },
			{ "phones", p.phones },
			{ "phrases", p.phrases },
			{ "f0", p.f0 }
		};
	}

}// namespace nesora

#endif // NESORA_FURU_PROSODY