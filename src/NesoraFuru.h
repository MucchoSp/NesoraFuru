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
#include "NesoraProsody.h"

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

		void SetRuleAnalyzer(const std::string& dictionary) {
			analyzer = std::make_unique<NesoraAnalyzer>(dictionary, NesoraRuleProsodyGenerator{});
		}
		void SetRuleAnalyzer(const std::string& dictionary, const std::string& prosodyPath) {
			analyzer = std::make_unique<NesoraAnalyzer>(dictionary, NesoraRuleProsodyGenerator(prosodyPath));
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
