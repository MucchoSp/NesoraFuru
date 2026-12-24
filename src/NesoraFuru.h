// 音諳零号機四型
// 音諳ふる

#pragma once

#include <iostream>
#include <fstream>
#include <cmath>
#include <memory>
#include <vector>
#include <string>
#include <map>

#include <nlohmann/json.hpp>

#include "NesoraSynthesize.h"
#include "NesoraWave.h"
#include "NesoraType.h"

#ifndef NESORA_FURU
#define NESORA_FURU

namespace nesora {

	template<typename T>
	inline T pow2(T x) { return x * x; }

	// 音声波形のデータ
	struct WaveData {
		std::vector<double> wave;
		double samplingFrequency;
	};


	inline void from_json(const nlohmann::json& j, NesoraFormantData& p) {
		if (!j.contains("frequency")) {
			std::cout << "frequencyがないよ" << std::endl;
			return;
		}
		if (!j.contains("intensity")) {
			std::cout << "intensityがないよ" << std::endl;
			return;
		}
		if (!j.contains("width")) {
			std::cout << "widthがないよ" << std::endl;
			return;
		}
		p.f = j.at("frequency").get<double>();
		p.h = j.at("intensity").get<double>();
		p.w = j.at("width").get<double>();
	}

	inline void from_json(const nlohmann::json& j, NesoraTimeVariable<double>& p) {
		if (!j.contains("time")) {
			std::cout << "timeがないよ" << std::endl;
			return;
		}
		if (!j.contains("value")) {
			std::cout << "valueがないよ" << std::endl;
			return;
		}

		p.time = j.at("time").get<double>();
		p.v = j.at("value").get<double>();
	}

	inline void from_json(const nlohmann::json& j, NesoraTimeVariable<NesoraSynthesizeVowelVector>& p) {
		if (!j.contains("time")) {
			std::cout << "timeがないよ" << std::endl;
			return;
		}
		if (!j.contains("vector")) {
			std::cout << "vectorがないよ" << std::endl;
			return;
		}

		p.time = j.at("time").get<double>();
		p.v = j.at("vector").get<std::array<double, 3>>();
	}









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

	// OpenJTalkとのやり取り
	class NesoraAnalyzer {
	public:

		NesoraAnalyzer(const std::string& dictionary, const std::string& voice);
		~NesoraAnalyzer();

		int SetAnalyzer(const std::string& dictionary, const std::string& voice);

		NesoraProsodyData Analyze(const std::string& script, double speed = 1.0);
		NesoraProsodyData AnalyzeAques(const std::string& kana, double speed = 1.0);
		
	private:
		
		NesoraProsodyData Synthesize(double speed);
		struct State;
		std::unique_ptr<State> state_;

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






	namespace NesoraVowelVectorConstant {
		const NesoraSynthesizeVowelVector A = std::array<double, 3>{ 1.0, 0.0, 0.0 };
		const NesoraSynthesizeVowelVector I = std::array<double, 3>{ 0.0, 1.0, 0.0 };
		const NesoraSynthesizeVowelVector U = std::array<double, 3>{ 0.0, 0.0, 0.0 };
		const NesoraSynthesizeVowelVector E = std::array<double, 3>{ 0.5, 1.0, 0.0 };
		const NesoraSynthesizeVowelVector O = std::array<double, 3>{ 0.5, 0.0, 0.0 };
		const NesoraSynthesizeVowelVector nasalN = std::array<double, 3>{ 1.0, 0.0, 1.0 };
		const NesoraSynthesizeVowelVector nasalM = std::array<double, 3>{ 0.0, 0.0, 1.0 };
		const NesoraSynthesizeVowelVector flapR = std::array<double, 3>{ 0.0, 1.0, 1.0 };
	}


	struct NesoraFuruConstantData {
		NesoraFuruConstantData()
			: vectors{}, volumes{}, fricatives{}, frequencys{}
		{
		}

		std::vector<NesoraTimeVariable<NesoraSynthesizeVowelVector>> vectors;
		std::vector<NesoraTimeVariable<double>> volumes, fricatives, frequencys;
		
		NesoraSynthesizeVector GenerateVector(double len) const;
	};


	inline void from_json(const nlohmann::json& j, NesoraFuruConstantData& p) {
		if (!j.contains("vowelVetors")) {
			std::cout << "vowelVetorsがないよ" << std::endl;
			return;
		}
		if (!j.contains("volumes")) {
			std::cout << "volumesがないよ" << std::endl;
			return;
		}
		if (!j.contains("fricatives")) {
			std::cout << "fricativesがないよ" << std::endl;
			return;
		}
		if (!j.contains("frequencys")) {
			std::cout << "frequencysがないよ" << std::endl;
			return;
		}

		p.vectors = j.at("vowelVetors").get<std::vector<NesoraTimeVariable<NesoraSynthesizeVowelVector>>>();
		p.volumes = j.at("volumes").get<std::vector<NesoraTimeVariable<double>>>();
		p.fricatives = j.at("fricatives").get<std::vector<NesoraTimeVariable<double>>>();
		p.frequencys = j.at("frequencys").get<std::vector<NesoraTimeVariable<double>>>();
	}

	struct NesoraFuruVoiceData {
		NesoraFuruVoiceData()
			: name{}, version{}, voice{}, constants{}, f0(0.0), harmonicsIntensitys{}
		{
		}

		std::string name;
		std::string version;
		NesoraVoice voice;
		std::map<std::string, NesoraFuruConstantData> constants;
		double f0;
		double intonationScale = 1.0;
		bool matchVoiceF0 = false;
		double fricative;

		std::vector<double> harmonicsIntensitys;
		double evenIntensity;
		double oddIntensity;
		double harmonicsTilt;

		double fricativeLowpassHz;
		double fricativeLowpassQ;
		double fricativeHighpassHz;
		double fricativeHighpassQ;

		double jitter;
		double shimmer;
		double alternation;
		double creakProbability;
		double creakIntensity;
	};

	void AdjustPitch(std::vector<double>& curve, const NesoraFuruVoiceData& voice);

	// 声
	class NesoraFuruVoice {
	public:

		NesoraFuruVoice()
			: data{}
		{
		}

		int LoadVoice(std::string filepath);
		int LoadVoiceFromJson(nlohmann::json json);

		void SetNesoraFuru();

		NesoraFuruVoiceData GetData() {
			return data;
		}

		const NesoraFuruVoiceData GetData() const {
			return data;
		}


		NesoraTimeArray<NesoraSynthesizeVowelVector> GenerateFromants(std::vector<NesoraSegment> segments, size_t frame_size, double sampling_frequency);
		NesoraTimeArray<double> GenerateFricatives(std::vector<NesoraSegment> segments, size_t frame_size, double sampling_frequency, double fric);
		NesoraTimeArray<double> GenerateVolumes(std::vector<NesoraSegment> segments, size_t frame_size, double sampling_frequency, double volume);
		NesoraSynthesizeVector GenerateSynthesizeVector(NesoraProsodyData prosodyData, bool adjustPitch = true);

	private:

		NesoraFuruVoiceData data;

	};



	// 合成器
	// 最終目標
	class NesoraFuru {
	public:

		NesoraFuru() = default;
		~NesoraFuru() = default;

		// 日本語の文章を入力して合成をする
		std::vector<double> Synthesize(std::string script, bool adjustPitch = true);
		std::vector<double> SynthesizeAques(std::string script, bool adjustPitch = true);
		std::vector<double> SynthesizeFromProsody(NesoraProsodyData script, bool adjustPitch = true);

		NesoraProsodyData AnalyzeProsody(std::string script);
		NesoraProsodyData AnalyzeAquesProsody(std::string script);

		void SetVoice(const NesoraFuruVoice& nesoraFuruVocie) {
			voice = nesoraFuruVocie;
		}
		int LoadVoice(std::string filepath) {
			return voice.LoadVoice(filepath);
		}
		int LoadVoiceFromJson(nlohmann::json voiceJson) {
			return voice.LoadVoiceFromJson(voiceJson);
		}
		void SetAnalyzer(const std::string& dictionary, const std::string& model) {
			analyzer = std::make_unique<NesoraAnalyzer>(dictionary, model);
		}

		void SetSamplingFrequency(double smpl) {
			samplingFrequency = smpl;
		}
		double GetSamplingFrequency() const {
			return samplingFrequency;
		}

		NesoraFuruVoice GetVoice() {
			return voice;
		}
		const NesoraFuruVoice GetVoice() const {
			return voice;
		}

	private:

		NesoraFuruVoice voice;
		NesoraSynthesizeFormant synthesizer;
		std::unique_ptr<NesoraAnalyzer> analyzer;

		double samplingFrequency = 48000.0;

	};

}// namespace NesoraFuru

#endif // NESORA_FURU
