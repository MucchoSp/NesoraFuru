#include "NesoraSynthesize.h"


#include <iostream>



namespace nesora {



	//	+---------------------------------------------------------------------------------------+
	//	|	音諳ベクトル合成		NesoraSynthesizeVector										|
	//	+---------------------------------------------------------------------------------------+

	NesoraSynthesizeVector::NesoraSynthesizeVector() {



	}

	void NesoraSynthesizeVector::SetVoice(const NesoraVoice& inVoice) {
		voice = inVoice;
	}

	void NesoraSynthesizeVector::SetVoice(const nsint idx, const NesoraSynthesizeFormantData& inVoice) {
		voice.vowelFormantCube[idx] = inVoice;
	}


	void NesoraSynthesizeVector::SetVowelVectors(NesoraTimeArray<NesoraSynthesizeVowelVector> vowelVectorDatas) {
		vowelVector = vowelVectorDatas;
	}

	void NesoraSynthesizeVector::SetFrequencys(NesoraTimeArray<nsfloat> frequencyDatas) {
		freq = frequencyDatas;
	}

	void NesoraSynthesizeVector::SetVolumes(NesoraTimeArray<nsfloat> volumeDatas) {
		vol = volumeDatas;
	}

	void NesoraSynthesizeVector::SetFricatives(NesoraTimeArray<nsfloat> fricativeDatas) {
		fric = fricativeDatas;
	}

	void NesoraSynthesizeVector::SetNasal(NesoraTimeArray<nsfloat> nasalDatas) {
		nasal = nasalDatas;
	}

	void NesoraSynthesizeVector::SetIntencitys(NesoraTimeArray<NesoraSynthesizeTimeVector> intencityDatas) {
		intencitys = intencityDatas;
	}

	void NesoraSynthesizeVector::SetEvenIntencitys(NesoraTimeArray<nsfloat> evenIntencityDatas) {
		evenIntencity = evenIntencityDatas;
	}

	void NesoraSynthesizeVector::SetOddIntencitys(NesoraTimeArray<nsfloat> oddIntencityDatas) {
		oddIntencity = oddIntencityDatas;
	}

	void NesoraSynthesizeVector::SetHarmonicsTilt(NesoraTimeArray<nsfloat> harmonicsTiltDatas) {
		harmonicsTilt = harmonicsTiltDatas;
	}

	void NesoraSynthesizeVector::SetFricativeLowpassHz(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeLowpassHz = valueDatas;
	}

	void NesoraSynthesizeVector::SetFricativeLowpassQ(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeLowpassQ = valueDatas;
	}

	void NesoraSynthesizeVector::SetFricativeHighpassHz(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeHighpassHz = valueDatas;
	}

	void NesoraSynthesizeVector::SetFricativeHighpassQ(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeHighpassQ = valueDatas;
	}

	void NesoraSynthesizeVector::SetJitter(NesoraTimeArray<nsfloat> jitterDatas) {
		jitter = jitterDatas;
	}

	void NesoraSynthesizeVector::SetSimmer(NesoraTimeArray<nsfloat> simmerDatas) {
		simmer = simmerDatas;
	}

	void NesoraSynthesizeVector::SetAlternation(NesoraTimeArray<nsfloat> alternationDatas) {
		alternation = alternationDatas;
	}

	void NesoraSynthesizeVector::SetCreakProsobability(NesoraTimeArray<nsfloat> creakProsobabilityDatas) {
		creakProsobability = creakProsobabilityDatas;
	}

	void NesoraSynthesizeVector::SetCreakIntencity(NesoraTimeArray<nsfloat> creakIntencityDatas) {
		creakIntencity = creakIntencityDatas;
	}


	void NesoraSynthesizeVector::AddVowelVectors(NesoraTimeVariable<NesoraSynthesizeVowelVector> vowelVectorDatas) {
		vowelVector.insert(vowelVectorDatas);
	}

	void NesoraSynthesizeVector::AddFrequencys(NesoraTimeVariable<nsfreq_t> frequencyDatas) {
		freq.insert(frequencyDatas);
	}

	void NesoraSynthesizeVector::AddVolumes(NesoraTimeVariable<nsfloat> volumeDatas) {
		vol.insert(volumeDatas);
	}

	void NesoraSynthesizeVector::AddFricatives(NesoraTimeVariable<nsfloat> fricativeDatas) {
		fric.insert(fricativeDatas);
	}

	void NesoraSynthesizeVector::AddNasal(NesoraTimeVariable<nsfloat> nasalDatas) {
		nasal.insert(nasalDatas);
	}

	void NesoraSynthesizeVector::AddIntencity(NesoraTimeVariable<NesoraSynthesizeTimeVector> intencityDatas) {
		intencitys.insert(intencityDatas);
	}

	void NesoraSynthesizeVector::AddEvenIntencity(NesoraTimeVariable<nsfloat> evenIntencityDatas) {
		evenIntencity.insert(evenIntencityDatas);
	}

	void NesoraSynthesizeVector::AddOddIntencity(NesoraTimeVariable<nsfloat> oddIntencityDatas) {
		oddIntencity.insert(oddIntencityDatas);
	}

	void NesoraSynthesizeVector::AddHarmonicsTilt(NesoraTimeVariable<nsfloat> harmonicsTiltDatas) {
		harmonicsTilt.insert(harmonicsTiltDatas);
	}

	void NesoraSynthesizeVector::AddFricativeLowpassHz(NesoraTimeVariable<nsfloat> valueData) {
		fricativeLowpassHz.insert(valueData);
	}

	void NesoraSynthesizeVector::AddFricativeLowpassQ(NesoraTimeVariable<nsfloat> valueData) {
		fricativeLowpassQ.insert(valueData);
	}

	void NesoraSynthesizeVector::AddFricativeHighpassHz(NesoraTimeVariable<nsfloat> valueData) {
		fricativeHighpassHz.insert(valueData);
	}

	void NesoraSynthesizeVector::AddFricativeHighpassQ(NesoraTimeVariable<nsfloat> valueData) {
		fricativeHighpassQ.insert(valueData);
	}

	void NesoraSynthesizeVector::AddJitter(NesoraTimeVariable<nsfloat> jitterDatas) {
		jitter.insert(jitterDatas);
	}

	void NesoraSynthesizeVector::AddSimmer(NesoraTimeVariable<nsfloat> simmerDatas) {
		simmer.insert(simmerDatas);
	}

	void NesoraSynthesizeVector::AddAlternation(NesoraTimeVariable<nsfloat> alternationDatas) {
		alternation.insert(alternationDatas);
	}

	void NesoraSynthesizeVector::AddCreakProsobability(NesoraTimeVariable<nsfloat> creakProsobabilityDatas) {
		creakProsobability.insert(creakProsobabilityDatas);
	}

	void NesoraSynthesizeVector::AddCreakIntencity(NesoraTimeVariable<nsfloat> creakIntencityDatas) {
		creakIntencity.insert(creakIntencityDatas);
	}


	void NesoraSynthesizeVector::AddVowelVector(nsfloat t, NesoraSynthesizeVowelVector vowelVectorData) {
		vowelVector.insert(t, vowelVectorData);
	}

	void NesoraSynthesizeVector::AddFrequency(nsfloat t, nsfreq_t frequencyData) {
		freq.insert(t, frequencyData);
	}

	void NesoraSynthesizeVector::AddVolume(nsfloat t, nsfloat volumeData) {
		vol.insert(t, volumeData);
	}

	void NesoraSynthesizeVector::AddFricative(nsfloat t, nsfloat fricativeDatas) {
		fric.insert(t, fricativeDatas);
	}

	void NesoraSynthesizeVector::AddNasal(nsfloat t, nsfloat nasalDatas) {
		nasal.insert(t, nasalDatas);
	}

	void NesoraSynthesizeVector::AddIntencity(nsfloat t, std::vector<nsfloat> intencityData) {
		intencitys.insert(t, intencityData);
	}

	void NesoraSynthesizeVector::AddEvenIntencity(nsfloat t, nsfloat evenIntencityData) {
		evenIntencity.insert(t, evenIntencityData);
	}

	void NesoraSynthesizeVector::AddOddIntencity(nsfloat t, nsfloat oddIntencityData) {
		oddIntencity.insert(t, oddIntencityData);
	}

	void NesoraSynthesizeVector::AddHarmonicsTilt(nsfloat t, nsfloat harmonicsTiltData) {
		harmonicsTilt.insert(t, harmonicsTiltData);
	}

	void NesoraSynthesizeVector::AddFricativeLowpassHz(nsfloat t, nsfloat value) {
		fricativeLowpassHz.insert(t, value);
	}

	void NesoraSynthesizeVector::AddFricativeLowpassQ(nsfloat t, nsfloat value) {
		fricativeLowpassQ.insert(t, value);
	}

	void NesoraSynthesizeVector::AddFricativeHighpassHz(nsfloat t, nsfloat value) {
		fricativeHighpassHz.insert(t, value);
	}

	void NesoraSynthesizeVector::AddFricativeHighpassQ(nsfloat t, nsfloat value) {
		fricativeHighpassQ.insert(t, value);
	}

	void NesoraSynthesizeVector::AddJitter(nsfloat t, nsfloat jitterData) {
		jitter.insert(t, jitterData);
	}

	void NesoraSynthesizeVector::AddSimmer(nsfloat t, nsfloat simmerData) {
		simmer.insert(t, simmerData);
	}

	void NesoraSynthesizeVector::AddAlternation(nsfloat t, nsfloat alternationData) {
		alternation.insert(t, alternationData);
	}

	void NesoraSynthesizeVector::AddCreakProsobability(nsfloat t, nsfloat creakProsobabilityData) {
		creakProsobability.insert(t, creakProsobabilityData);
	}

	void NesoraSynthesizeVector::AddCreakIntencity(nsfloat t, nsfloat creakIntencityData) {
		creakIntencity.insert(t, creakIntencityData);
	}


	NesoraSynthesizeFormant NesoraSynthesizeVector::SynthesizeFormant() {
		outputFormant.SetFrequencys(freq);
		outputFormant.SetVolumes(vol);
		outputFormant.SetFricatives(fric);

		for (const auto& vv : vowelVector.GetBuffer()) {
			NesoraSynthesizeFormantData formant = WeightCalc(
				WeightCalc(
					WeightCalc(voice.vowelFormantCube[0], voice.vowelFormantCube[2], vv.v.x),
					WeightCalc(voice.vowelFormantCube[1], voice.vowelFormantCube[3], vv.v.x),
					vv.v.y),
				WeightCalc(
					WeightCalc(voice.vowelFormantCube[4], voice.vowelFormantCube[6], vv.v.x),
					WeightCalc(voice.vowelFormantCube[5], voice.vowelFormantCube[7], vv.v.x),
					vv.v.y), 
				vv.v.z);
			outputFormant.AddFormant(vv.time, formant);
		}

		outputFormant.SetIntencitys(intencitys);
		outputFormant.SetEvenIntencitys(evenIntencity);
		outputFormant.SetOddIntencitys(oddIntencity);
		outputFormant.SetHarmonicsTilt(harmonicsTilt);
		outputFormant.SetFricativeLowpassHz(fricativeLowpassHz);
		outputFormant.SetFricativeLowpassQ(fricativeLowpassQ);
		outputFormant.SetFricativeHighpassHz(fricativeHighpassHz);
		outputFormant.SetFricativeHighpassQ(fricativeHighpassQ);
		outputFormant.SetJitter(jitter);
		outputFormant.SetSimmer(simmer);
		outputFormant.SetAlternation(alternation);
		outputFormant.SetCreakProsobability(creakProsobability);
		outputFormant.SetCreakIntencity(creakIntencity);

		return outputFormant;
	}

	void NesoraSynthesizeVector::push_back(const NesoraSynthesizeVector& invec) {
		nsfloat backtime = vowelVector.GetMaxTime();
		vowelVector.push_back(invec.vowelVector, backtime);
		freq.push_back(invec.freq, backtime);
		vol.push_back(invec.vol, backtime);
		fric.push_back(invec.fric, backtime);
		nasal.push_back(invec.nasal, backtime);
		intencitys.push_back(invec.intencitys, backtime);
		evenIntencity.push_back(invec.evenIntencity, backtime);
		oddIntencity.push_back(invec.oddIntencity, backtime);
		harmonicsTilt.push_back(invec.harmonicsTilt, backtime);
		fricativeLowpassHz.push_back(invec.fricativeLowpassHz, backtime);
		fricativeLowpassQ.push_back(invec.fricativeLowpassQ, backtime);
		fricativeHighpassHz.push_back(invec.fricativeHighpassHz, backtime);
		fricativeHighpassQ.push_back(invec.fricativeHighpassQ, backtime);
		jitter.push_back(invec.jitter, backtime);
		simmer.push_back(invec.simmer, backtime);
		alternation.push_back(invec.alternation, backtime);
		creakProsobability.push_back(invec.creakProsobability, backtime);
		creakIntencity.push_back(invec.creakIntencity, backtime);
		std::cout << vowelVector.GetMaxTime() << std::endl;
	}







	NesoraSynthesizeVowelVector::NesoraSynthesizeVowelVector() {

	}

	NesoraSynthesizeVowelVector::NesoraSynthesizeVowelVector(std::array<double, 3> v) {
		x = v[0];
		y = v[1];
		z = v[2];
	}

	const NesoraSynthesizeVowelVector NesoraSynthesizeVowelVector::operator*(const nsfloat& t) const {
		NesoraSynthesizeVowelVector out = *this;
		out.x *= t;
		out.y *= t;
		out.z *= t;
		return out;
	}

	const NesoraSynthesizeVowelVector NesoraSynthesizeVowelVector::operator/(const nsfloat& t) const {
		NesoraSynthesizeVowelVector out = *this;
		out.x /= t;
		out.y /= t;
		out.z /= t;
		return out;
	}

	const NesoraSynthesizeVowelVector NesoraSynthesizeVowelVector::operator+(const NesoraSynthesizeVowelVector& t) const {
		NesoraSynthesizeVowelVector out = *this;
		out.x += t.x;
		out.y += t.y;
		out.z += t.z;
		return out;
	}

	const NesoraSynthesizeVowelVector NesoraSynthesizeVowelVector::operator-(const NesoraSynthesizeVowelVector& t) const {
		NesoraSynthesizeVowelVector out = *this;
		out.x -= t.x;
		out.y -= t.y;
		out.z -= t.z;
		return out;
	}

	const bool NesoraSynthesizeVowelVector::operator==(const NesoraSynthesizeVowelVector& t) const {
		if ((*this).x != t.x) return false;
		if ((*this).y != t.y) return false;
		if ((*this).z != t.z) return false;
		return true;
	}

	const bool NesoraSynthesizeVowelVector::operator!=(const NesoraSynthesizeVowelVector& t) const {
		if ((*this).x != t.x) return true;
		if ((*this).y != t.y) return true;
		if ((*this).z != t.z) return true;
		return false;
	}





	const NesoraSynthesizeTimeVector NesoraSynthesizeTimeVector::operator*(const nsfloat&t) const {
		NesoraSynthesizeTimeVector out = *this;
		for (auto& a : out.buffer)
			a *= t;
		return out;
	}

	const NesoraSynthesizeTimeVector NesoraSynthesizeTimeVector::operator/(const nsfloat& t) const {
		NesoraSynthesizeTimeVector out = *this;
		for (auto& a : out.buffer)
			a /= t;
		return out;
	}

	const NesoraSynthesizeTimeVector NesoraSynthesizeTimeVector::operator+(const NesoraSynthesizeTimeVector& t) const {
		NesoraSynthesizeTimeVector out = *this;
		for (size_t i = 0;i < std::max(out.buffer.size(), t.buffer.size());i++)
			out.buffer[i] += t.buffer[i];
		return out;
	}

	const NesoraSynthesizeTimeVector NesoraSynthesizeTimeVector::operator-(const NesoraSynthesizeTimeVector& t) const {
		NesoraSynthesizeTimeVector out = *this;
		for (size_t i = 0;i < std::max(out.buffer.size(), t.buffer.size());i++)
			out.buffer[i] -= t.buffer[i];
		return out;
	}

	const bool NesoraSynthesizeTimeVector::operator==(const NesoraSynthesizeTimeVector& t) const {
		for (size_t i = 0;i < std::max((*this).buffer.size(), t.buffer.size());i++)
			if ((*this).buffer[i] != t.buffer[i])return false;
		return true;
	}

	const bool NesoraSynthesizeTimeVector::operator!=(const NesoraSynthesizeTimeVector& t) const {
		for (size_t i = 0;i < std::max((*this).buffer.size(), t.buffer.size());i++)
			if ((*this).buffer[i] != t.buffer[i])return true;
		return false;
	}










	//	+---------------------------------------------------------------------------------------+
	//	|	音諳フォルマント合成	NesoraSynthesizeFormant										|
	//	+---------------------------------------------------------------------------------------+

	NesoraSynthesizeFormant::NesoraSynthesizeFormant() {

	}



	void NesoraSynthesizeFormant::SetFormants(NesoraTimeArray<NesoraSynthesizeFormantData> formantDatas) {
		formants = formantDatas;
	}

	void NesoraSynthesizeFormant::SetFrequencys(NesoraTimeArray<nsfloat> frequencyDatas) {
		freq = frequencyDatas;
	}

	void NesoraSynthesizeFormant::SetVolumes(NesoraTimeArray<nsfloat> volumeDatas) {
		vol = volumeDatas;
	}

	void NesoraSynthesizeFormant::SetFricatives(NesoraTimeArray<nsfloat> fricativeDatas) {
		fric = fricativeDatas;
	}

	void NesoraSynthesizeFormant::SetNasal(NesoraTimeArray<nsfloat> nasalDatas) {
		nasal = nasalDatas;
	}

	void NesoraSynthesizeFormant::SetIntencitys(NesoraTimeArray<NesoraSynthesizeTimeVector> intencityDatas) {
		intencitys = intencityDatas;
	}

	void NesoraSynthesizeFormant::SetEvenIntencitys(NesoraTimeArray<nsfloat> evenIntencityDatas) {
		evenIntencity = evenIntencityDatas;
	}

	void NesoraSynthesizeFormant::SetOddIntencitys(NesoraTimeArray<nsfloat> oddIntencityDatas) {
		oddIntencity = oddIntencityDatas;
	}

	void NesoraSynthesizeFormant::SetHarmonicsTilt(NesoraTimeArray<nsfloat> harmonicsTiltDatas) {
		harmonicsTilt = harmonicsTiltDatas;
	}

	void NesoraSynthesizeFormant::SetFricativeLowpassHz(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeLowpassHz = valueDatas;
	}

	void NesoraSynthesizeFormant::SetFricativeLowpassQ(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeLowpassQ = valueDatas;
	}

	void NesoraSynthesizeFormant::SetFricativeHighpassHz(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeHighpassHz = valueDatas;
	}

	void NesoraSynthesizeFormant::SetFricativeHighpassQ(NesoraTimeArray<nsfloat> valueDatas) {
		fricativeHighpassQ = valueDatas;
	}

	void NesoraSynthesizeFormant::SetJitter(NesoraTimeArray<nsfloat> jitterDatas) {
		jitter = jitterDatas;
	}

	void NesoraSynthesizeFormant::SetSimmer(NesoraTimeArray<nsfloat> simmerDatas) {
		simmer = simmerDatas;
	}

	void NesoraSynthesizeFormant::SetAlternation(NesoraTimeArray<nsfloat> alternationDatas) {
		alternation = alternationDatas;
	}

	void NesoraSynthesizeFormant::SetCreakProsobability(NesoraTimeArray<nsfloat> creakProsobabilityDatas) {
		creakProsobability = creakProsobabilityDatas;
	}

	void NesoraSynthesizeFormant::SetCreakIntencity(NesoraTimeArray<nsfloat> creakIntencityDatas) {
		creakIntencity = creakIntencityDatas;
	}


	void NesoraSynthesizeFormant::AddFormant(NesoraTimeVariable<NesoraSynthesizeFormantData> formantDatas) {
		formants.insert(formantDatas);
	}

	void NesoraSynthesizeFormant::AddFrequency(NesoraTimeVariable<nsfreq_t> frequencyDatas) {
		freq.insert(frequencyDatas);
	}

	void NesoraSynthesizeFormant::AddVolume(NesoraTimeVariable<nsfloat> volumeDatas) {
		vol.insert(volumeDatas);
	}

	void NesoraSynthesizeFormant::AddFricative(NesoraTimeVariable<nsfloat> fricativeDatas) {
		fric.insert(fricativeDatas);
	}

	void NesoraSynthesizeFormant::AddNasal(NesoraTimeVariable<nsfloat> nasalDatas) {
		nasal.insert(nasalDatas);
	}

	void NesoraSynthesizeFormant::AddIntencity(NesoraTimeVariable<NesoraSynthesizeTimeVector> intencityDatas) {
		intencitys.insert(intencityDatas);
	}

	void NesoraSynthesizeFormant::AddEvenIntencity(NesoraTimeVariable<nsfloat> evenIntencityDatas) {
		evenIntencity.insert(evenIntencityDatas);
	}

	void NesoraSynthesizeFormant::AddOddIntencity(NesoraTimeVariable<nsfloat> oddIntencityDatas) {
		oddIntencity.insert(oddIntencityDatas);
	}

	void NesoraSynthesizeFormant::AddHarmonicsTilt(NesoraTimeVariable<nsfloat> harmonicsTiltDatas) {
		harmonicsTilt.insert(harmonicsTiltDatas);
	}

	void NesoraSynthesizeFormant::AddFricativeLowpassHz(NesoraTimeVariable<nsfloat> valueData) {
		fricativeLowpassHz.insert(valueData);
	}

	void NesoraSynthesizeFormant::AddFricativeLowpassQ(NesoraTimeVariable<nsfloat> valueData) {
		fricativeLowpassQ.insert(valueData);
	}

	void NesoraSynthesizeFormant::AddFricativeHighpassHz(NesoraTimeVariable<nsfloat> valueData) {
		fricativeHighpassHz.insert(valueData);
	}

	void NesoraSynthesizeFormant::AddFricativeHighpassQ(NesoraTimeVariable<nsfloat> valueData) {
		fricativeHighpassQ.insert(valueData);
	}

	void NesoraSynthesizeFormant::AddJitter(NesoraTimeVariable<nsfloat> jitterDatas) {
		jitter.insert(jitterDatas);
	}

	void NesoraSynthesizeFormant::AddSimmer(NesoraTimeVariable<nsfloat> simmerDatas) {
		simmer.insert(simmerDatas);
	}

	void NesoraSynthesizeFormant::AddAlternation(NesoraTimeVariable<nsfloat> alternationDatas) {
		alternation.insert(alternationDatas);
	}

	void NesoraSynthesizeFormant::AddCreakProsobability(NesoraTimeVariable<nsfloat> creakProsobabilityDatas) {
		creakProsobability.insert(creakProsobabilityDatas);
	}

	void NesoraSynthesizeFormant::AddCreakIntencity(NesoraTimeVariable<nsfloat> creakIntencityDatas) {
		creakIntencity.insert(creakIntencityDatas);
	}


	void NesoraSynthesizeFormant::AddFormant(nsfloat t, NesoraSynthesizeFormantData formantData) {
		formants.insert(t, formantData);
	}

	void NesoraSynthesizeFormant::AddFrequency(nsfloat t, nsfreq_t frequencyData) {
		freq.insert(t, frequencyData);
	}

	void NesoraSynthesizeFormant::AddVolume(nsfloat t, nsfloat volumeData) {
		vol.insert(t, volumeData);
	}

	void NesoraSynthesizeFormant::AddFricative(nsfloat t, nsfloat fricativeData) {
		fric.insert(t, fricativeData);
	}

	void NesoraSynthesizeFormant::AddNasal(nsfloat t, nsfloat nasalDatas) {
		nasal.insert(t, nasalDatas);
	}

	void NesoraSynthesizeFormant::AddIntencity(nsfloat t, std::vector<nsfloat> intencityData) {
		intencitys.insert(t, intencityData);
	}

	void NesoraSynthesizeFormant::AddEvenIntencity(nsfloat t, nsfloat evenIntencityData) {
		evenIntencity.insert(t, evenIntencityData);
	}

	void NesoraSynthesizeFormant::AddOddIntencity(nsfloat t, nsfloat oddIntencityData) {
		oddIntencity.insert(t, oddIntencityData);
	}

	void NesoraSynthesizeFormant::AddHarmonicsTilt(nsfloat t, nsfloat harmonicsTiltData) {
		harmonicsTilt.insert(t, harmonicsTiltData);
	}

	void NesoraSynthesizeFormant::AddFricativeLowpassHz(nsfloat t, nsfloat value) {
		fricativeLowpassHz.insert(t, value);
	}

	void NesoraSynthesizeFormant::AddFricativeLowpassQ(nsfloat t, nsfloat value) {
		fricativeLowpassQ.insert(t, value);
	}

	void NesoraSynthesizeFormant::AddFricativeHighpassHz(nsfloat t, nsfloat value) {
		fricativeHighpassHz.insert(t, value);
	}

	void NesoraSynthesizeFormant::AddFricativeHighpassQ(nsfloat t, nsfloat value) {
		fricativeHighpassQ.insert(t, value);
	}

	void NesoraSynthesizeFormant::AddJitter(nsfloat t, nsfloat jitterData) {
		jitter.insert(t, jitterData);
	}

	void NesoraSynthesizeFormant::AddSimmer(nsfloat t, nsfloat simmerData) {
		simmer.insert(t, simmerData);
	}

	void NesoraSynthesizeFormant::AddAlternation(nsfloat t, nsfloat alternationData) {
		alternation.insert(t, alternationData);
	}

	void NesoraSynthesizeFormant::AddCreakProsobability(nsfloat t, nsfloat creakProsobabilityData) {
		creakProsobability.insert(t, creakProsobabilityData);
	}

	void NesoraSynthesizeFormant::AddCreakIntencity(nsfloat t, nsfloat creakIntencityData) {
		creakIntencity.insert(t, creakIntencityData);
	}


	std::vector<nsfloat> NesoraSynthesizeFormant::MakeVoiceWave(const nsint& samplingFrequency) {
		const nsfloat samplingFrequency_inv = (nsfloat)1 / (nsfloat)samplingFrequency;
		const nsfloat maxFrequency = (nsfloat)samplingFrequency / (nsfloat)2;
		const size_t formantNum = formants.GetValue(0).buffer.size();
		const nsint time = (nsint)formants.GetMaxTime();
		std::vector<nsfloat> out(time);

		formants.StartSequentialOrder();
		freq.StartSequentialOrder();
		vol.StartSequentialOrder();
		fric.StartSequentialOrder();

		intencitys.StartSequentialOrder();
		evenIntencity.StartSequentialOrder();
		oddIntencity.StartSequentialOrder();
		harmonicsTilt.StartSequentialOrder();

		fricativeLowpassHz.StartSequentialOrder();
		fricativeLowpassQ.StartSequentialOrder();
		fricativeHighpassHz.StartSequentialOrder();
		fricativeHighpassQ.StartSequentialOrder();

		jitter.StartSequentialOrder();
		simmer.StartSequentialOrder();
		alternation.StartSequentialOrder();
		creakProsobability.StartSequentialOrder();
		creakIntencity.StartSequentialOrder();

		std::vector<NesoraBandpassFilter> bpfilter;
		bpfilter.resize(formantNum);
		for (auto& b : bpfilter)b.SetSamplingFreq(samplingFrequency);
		NesoraLowpassFilter fricativeLowpassFilter;
		NesoraHighpassFilter fricativeHighpassFilter;
		fricativeLowpassFilter.SetSamplingFreq(samplingFrequency);
		fricativeHighpassFilter.SetSamplingFreq(samplingFrequency);

		std::vector<double> omega(maxFrequency / 100);
		double num = 0;
		double oldOmegIndex = 0;
		double nowjitter = 0.0, nowsimmer = 1.0;
		for (nsint i = 0;i < time;i++) {
			NesoraSynthesizeFormantData formant = formants.SequentialOrder();
			nsfloat v = vol.SequentialOrder();
			nsfloat fct = fric.SequentialOrder();
			nsfloat f = freq.SequentialOrder() + nowjitter;

			nsfloat lowpassHz = fricativeLowpassHz.SequentialOrder();
			nsfloat lowpassQ = fricativeLowpassQ.SequentialOrder();
			nsfloat highpassHz = fricativeHighpassHz.SequentialOrder();
			nsfloat highpassQ = fricativeHighpassQ.SequentialOrder();
			fricativeLowpassFilter.SetParameter(lowpassHz, lowpassQ);
			fricativeHighpassFilter.SetParameter(highpassHz, highpassQ);

			std::vector<nsfloat> ints = intencitys.SequentialOrder();
			nsfloat eveni = evenIntencity.SequentialOrder();
			nsfloat oddi = oddIntencity.SequentialOrder();
			nsfloat htilt = harmonicsTilt.SequentialOrder();

			nsfloat jit = jitter.SequentialOrder();
			nsfloat sim = simmer.SequentialOrder();
			nsfloat alt = alternation.SequentialOrder();
			nsfloat creakp = creakProsobability.SequentialOrder();
			nsfloat creaki = creakIntencity.SequentialOrder();

			if (v == 0)
				out[i] = 0;
			else {
				nsfloat fricativeOut = 0, voicedOut = 0;
				if (fct < 1) {
					for (nsfloat x = 0;x < maxFrequency / f and x < omega.size();x++) {
						omega[x] += std::modf(f * x * samplingFrequency_inv, &num);
						nsfloat fx = 0.0;
						for (nsuint j = 0;j < formant.buffer.size();j++) {
							const nsfloat x_minus_f_per_w = ((x * f) - formant.buffer[j].f) / formant.buffer[j].w;
							fx += formant.buffer[j].h * std::exp(-x_minus_f_per_w * x_minus_f_per_w);
						}
						voicedOut += std::pow(10, (nsfloat)9 * (fx - (nsfloat)1) * (nsfloat)0.5) * std::sin(PI2 * (nsfloat)omega[x]) * (((int)x % 2) == 0 ? eveni : oddi);
						if (x < ints.size())
							voicedOut *= ints[x];
					}
				}

				if (fct > 0) {
					nsfloat whiteNoise = (nsfloat)rand() / (nsfloat)RAND_MAX;
					for (nsuint j = 0;j < formantNum;j++) {
						bpfilter[j].SetParameter(formant.buffer[j].f, formant.buffer[j].w / (formant.buffer[j].f * 4));
						fricativeOut += bpfilter[j].Filter(whiteNoise) * formant.buffer[j].h;
					}
					fricativeOut = fricativeHighpassFilter.Filter(fricativeLowpassFilter.Filter(fricativeOut));
				}
				out[i] = (voicedOut * (1 - fct) + fricativeOut * fct) * (v * nowsimmer);
			}

			nsfloat nowOmega0Int = 0;
			nsfloat nowOmega0Deciaml = std::modf(omega[1], &nowOmega0Int);
			if(oldOmegIndex != (int)nowOmega0Int) {
				nowjitter = jit * (nsfloat)rand() / (nsfloat)RAND_MAX;
				nowsimmer = (1.0 - (sim * (nsfloat)rand() / (nsfloat)RAND_MAX)) * ((1.0 - (1.0 - alt) * ((int)nowOmega0Int % 2))) * ((rand() < RAND_MAX * creakp) ? creaki : 1.0);
				oldOmegIndex = (int)nowOmega0Int;
			}
		}

		

		return out;
	}

	std::vector<nsfloat> NesoraSynthesizeFormant::MakePhonemeWave(const nsint& samplingFrequency) {
		const nsfloat samplingFrequency_inv = (nsfloat)1 / (nsfloat)samplingFrequency;
		const nsfloat maxFrequency = (nsfloat)samplingFrequency / (nsfloat)2;
		const size_t formantNum = formants.GetValue(0).buffer.size();
		const nsint time = (nsint)formants.GetMaxTime();
		std::vector<nsfloat> out(time);

		std::vector<NesoraBandpassFilter> bpfilter;
		bpfilter.resize(formantNum);
		for (auto& b : bpfilter)b.SetSamplingFreq(samplingFrequency);

		NesoraSynthesizeFormantData formant = formants.GetValue(0);
		nsfloat v = vol.GetValue(0);
		nsfloat fct = fric.GetValue(0);
		nsfloat f = freq.GetValue(0);

		std::vector<nsfloat> height;
		nsuint numx = 0;
		for (nsfloat i = 0;i < maxFrequency / f;i++) {
			nsfloat fx = 0.0;
			for (nsuint j = 0;j < formant.buffer.size();j++) {
				const nsfloat x_minus_f_per_w = ((i + 1) * f - formant.buffer[j].f) / formant.buffer[j].w;
				fx += formant.buffer[j].h * std::exp(-x_minus_f_per_w * x_minus_f_per_w);
			}
			height.push_back(std::pow(10, (nsfloat)9 * (fx - (nsfloat)1) * (nsfloat)0.5));
		}

		for (nsint i = 0;i < time;i++) {
			nsfloat fricativeOut = 0, voicedOut = 0;
			if (fct < 1) {
				nsuint numx = 0;
				for (nsfloat x = 0;x < maxFrequency / f;x++) {
					voicedOut += height[x] * std::sin((nsfloat)i * samplingFrequency_inv * PI2 * (x + 1) * f);
				}
			}

			if (fct > 0) {
				nsfloat whiteNoise = (nsfloat)rand() / (nsfloat)RAND_MAX;
				for (nsuint j = 0;j < formantNum / 2;j++) {
					bpfilter[j].SetParameter(formant.buffer[j].f, formant.buffer[j].w / (formant.buffer[j].f * 4));
					fricativeOut += bpfilter[j].Filter(whiteNoise) * formant.buffer[j].h;
				}

			}
			out[i] = (voicedOut * (1 - fct) + fricativeOut * fct) * v;
		}



		return out;
	}






	NesoraSynthesizeFormantData::NesoraSynthesizeFormantData()
		: buffer{}
	{
	}

	NesoraSynthesizeFormantData::NesoraSynthesizeFormantData(const NesoraSynthesizeFormantData& nssfd)
		: buffer(nssfd.buffer)
	{
	}

	NesoraSynthesizeFormantData& NesoraSynthesizeFormantData::operator=(const NesoraSynthesizeFormantData& nssfd) {
		if (this != &nssfd) {
			buffer = nssfd.buffer;
		}
		return *this;
	}

	NesoraVoice::NesoraVoice()
		: vowelFormantCube{}, maxFrequency(0), minFrequency(0)
	{
	}

	const NesoraSynthesizeFormantData NesoraSynthesizeFormantData::operator*(const nsfloat& t) const {
		NesoraSynthesizeFormantData out = *this;
		for (auto& b: out.buffer) {
			b.f *= t;
			b.h *= t;
			b.w *= t;
		}
		return out;
	}

	const NesoraSynthesizeFormantData NesoraSynthesizeFormantData::operator/(const nsfloat& t) const {
		nsfloat out = (nsfloat)1 / t;
		return *this * out;
	}

	const NesoraSynthesizeFormantData NesoraSynthesizeFormantData::operator+(const NesoraSynthesizeFormantData& t) const {
		NesoraSynthesizeFormantData out = *this;
		for (nsuint i = 0; i < t.buffer.size();i++) {
			out.buffer[i].f += t.buffer[i].f;
			out.buffer[i].h += t.buffer[i].h;
			out.buffer[i].w += t.buffer[i].w;
		}
		return out;
	}

	const NesoraSynthesizeFormantData NesoraSynthesizeFormantData::operator-(const NesoraSynthesizeFormantData& t) const {
		NesoraSynthesizeFormantData out = *this;
		for (nsuint i = 0; i < t.buffer.size();i++) {
			out.buffer[i].f -= t.buffer[i].f;
			out.buffer[i].h -= t.buffer[i].h;
			out.buffer[i].w -= t.buffer[i].w;
		}
		return out;
	}

	const bool NesoraSynthesizeFormantData::operator==(const NesoraSynthesizeFormantData& t) const {
		for (nsuint i = 0; i < t.buffer.size();i++) {
			if ((*this).buffer[i].f != t.buffer[i].f) return false;
			if ((*this).buffer[i].h != t.buffer[i].h) return false;
			if ((*this).buffer[i].w != t.buffer[i].w) return false;
		}
		return true;
	}

	const bool NesoraSynthesizeFormantData::operator!=(const NesoraSynthesizeFormantData& t) const {
		for (nsuint i = 0; i < t.buffer.size();i++) {
			if ((*this).buffer[i].f != t.buffer[i].f) return true;
			if ((*this).buffer[i].h != t.buffer[i].h) return true;
			if ((*this).buffer[i].w != t.buffer[i].w) return true;
		}
		return false;
	}






}//namespace nesora

