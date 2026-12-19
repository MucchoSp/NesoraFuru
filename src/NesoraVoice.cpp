#include "NesoraFuru.h"
#include <cmath>

using namespace nesora;



NesoraSynthesizeVector NesoraFuruConstantData::GenerateVector(double len) const {
    NesoraSynthesizeVector out;

    for (const auto& vec : vectors) {
        if (vec.time < 0.0)
            out.AddVowelVector(len + vec.time, vec.v);
        else
            out.AddVowelVector(vec.time, vec.v);
    }

    for (const auto& vol : volumes) {
        if (vol.time < 0.0)
            out.AddVolume(len + vol.time, vol.v);
        else
            out.AddVolume(vol.time, vol.v);
    }

    for (const auto& fric : fricatives) {
        if (fric.time < 0.0)
            out.AddFricative(len + fric.time, fric.v);
        else
            out.AddFricative(fric.time, fric.v);
    }

    for (const auto& freq : frequencys) {
        if (freq.time < 0.0)
            out.AddFrequency(len + freq.time, freq.v);
        else
            out.AddFrequency(freq.time, freq.v);
    }

    return out;
}






int NesoraFuruVoice::LoadVoice(std::string filepath) {
    std::ifstream stream(filepath);

    if (!stream.is_open()) {
        //std::cout << "ファイルを開くのに失敗しちゃったよ" << std::endl;
        throw std::invalid_argument("ファイルを開くのに失敗しちゃったよ");
        return 1;
    }

    if (!nlohmann::json::accept(stream, true)) {
        //std::cout << "jsonのフォーマットが不正で読み込めなかったよ" << std::endl;
        throw std::invalid_argument("jsonのフォーマットが不正で読み込めなかったよ");
        return 1;
    }

    stream.seekg(0, std::ios::beg);

	nlohmann::json json = nlohmann::json::parse(stream);

    if (!json.contains("name")) {
        //std::cout << "nameがないよ" << std::endl;
        throw std::invalid_argument("nameがないよ");
        return 1;
    }
    if (!json.contains("version")) {
        //std::cout << "versionがないよ" << std::endl;
        throw std::invalid_argument("versionがないよ");
        return 1;
    }
    if (!json.contains("f0")) {
        //std::cout << "f0がないよ" << std::endl;
        throw std::invalid_argument("f0がないよ");
        return 1;
    }
    if (!json.contains("fricative")) {
        //std::cout << "fricativeがないよ" << std::endl;
        throw std::invalid_argument("fricativeがないよ");
        return 1;
    }
    if (!json.contains("formants")) {
        //std::cout << "formantsがないよ" << std::endl;
        throw std::invalid_argument("formantsがないよ");
        return 1;
    }
    if (!json.contains("consonants")) {
        //std::cout << "consonantsがないよ" << std::endl;
        throw std::invalid_argument("consonantsがないよ");
        return 1;
    }

    const double f0 = json.at("f0").get<double>();
    const double scale = json.value("intonationScale", 1.0);
    const bool match = json.value("matchVoiceF0", false);
    if (!std::isfinite(f0) || f0 <= 0.0)
        throw std::invalid_argument("f0には正の周波数（Hz）を指定してね");
    if (!std::isfinite(scale) || scale < 0.0)
        throw std::invalid_argument("intonationScaleには0以上を指定してね");

    data.name = json.at("name").get<std::string>();
    data.version = json.at("version").get<std::string>();
    data.f0 = f0;
    data.intonationScale = scale;
    data.matchVoiceF0 = match;
    data.fricative = json.at("fricative").get<double>();

    if (json.contains("harmonics")) {
        data.harmonicsIntencitys = json.at("harmonics").at("intencitys").get<std::vector<double>>();
        data.evenIntencity = json.at("harmonics").at("evenIntencity").get<double>();
        data.oddIntencity = json.at("harmonics").at("oddIntencity").get<double>();
        data.harmonicsTilt = json.at("harmonics").at("tilt").get<double>();
    }
    else {
        data.harmonicsIntencitys = {};
        data.evenIntencity = 1.0;
        data.oddIntencity = 1.0;
        data.harmonicsTilt = 1.0;
    }

    if (json.contains("phonation")) {
        data.jitter = json.at("phonation").at("jitter").get<double>();
        data.simmer = json.at("phonation").at("simmer").get<double>();
        data.alternation = json.at("phonation").at("alternation").get<double>();
        data.creakProsobability = json.at("phonation").at("creakProsobability").get<double>();
        data.creakIntencity = json.at("phonation").at("creakIntencity").get<double>();
    }
    else {
        data.jitter = 0.0;
        data.simmer = 0.0;
        data.alternation = 0.0;
        data.creakProsobability = 0.0;
        data.creakIntencity = 1.0;
    }

    if (json.contains("fricativeResponse")) {
        data.fricativeLowpassHz = json.at("fricativeResponse").at("lowpass").at("hz").get<double>();
        data.fricativeLowpassQ = json.at("fricativeResponse").at("lowpass").at("q").get<double>();
        data.fricativeHighpassHz = json.at("fricativeResponse").at("highPass").at("hz").get<double>();
        data.fricativeHighpassQ = json.at("fricativeResponse").at("highPass").at("q").get<double>();
    }
    else {
        data.fricativeLowpassHz = 1000.0;
        data.fricativeLowpassQ = 0.0;
        data.fricativeHighpassHz = 1000.0;
        data.fricativeHighpassQ = 0.0;
    }
    if (!std::isfinite(data.fricativeLowpassHz) || data.fricativeLowpassHz <= 0.0)
        throw std::invalid_argument("fricativeResponse.lowpass.hzには正の周波数を指定してね");
    if (!std::isfinite(data.fricativeLowpassQ) || data.fricativeLowpassQ < 0.0)
        throw std::invalid_argument("fricativeResponse.lowpass.qには0以上を指定してね");
    if (!std::isfinite(data.fricativeHighpassHz) || data.fricativeHighpassHz <= 0.0)
        throw std::invalid_argument("fricativeResponse.highPass.hzには正の周波数を指定してね");
    if (!std::isfinite(data.fricativeHighpassQ) || data.fricativeHighpassQ < 0.0)
        throw std::invalid_argument("fricativeResponse.highPass.qには0以上を指定してね");

    std::array<std::string, 8> vowel_list = { "u","i","A","a","m","m","n","n" };
    for (int i = 0;i < vowel_list.size();i++) {
        const size_t formantNum = json.at("formants").at(vowel_list[i]).size();
        data.voice.vowelFormantCube[i].buffer.resize(formantNum);
        for (size_t j = 0;j < formantNum;j++) {
            data.voice.vowelFormantCube[i].buffer[j].f = json.at("formants").at(vowel_list[i])[j].at("frequency").get<double>();
            data.voice.vowelFormantCube[i].buffer[j].h = json.at("formants").at(vowel_list[i])[j].at("intencity").get<double>();
            data.voice.vowelFormantCube[i].buffer[j].w = json.at("formants").at(vowel_list[i])[j].at("width").get<double>();
        }
    }

    data.constants = json.at("consonants").get<std::map<std::string, NesoraFuruConstantData>>();

    return 0;
}

void NesoraFuruVoice::SetNesoraFuru() {

}



NesoraTimeArray<NesoraSynthesizeVowelVector> NesoraFuruVoice::GenerateFromants(std::vector<NesoraSegment> segments, size_t frame_size, double sampling_frequency) {
    NesoraTimeArray<NesoraSynthesizeVowelVector> formants;
    const size_t paddingTime = 44;

    formants[0] = NesoraVowelVectorConstant::A;
    for (const auto& p : segments) {
        if (p.text == "a" or p.text == "A") {
            formants[p.begin_frame * frame_size] = NesoraVowelVectorConstant::A;
            formants[p.end_frame * frame_size - paddingTime] = NesoraVowelVectorConstant::A;
        }
        else if (p.text == "i" or p.text == "I") {
            formants[p.begin_frame * frame_size] = NesoraVowelVectorConstant::I;
            formants[p.end_frame * frame_size - paddingTime] = NesoraVowelVectorConstant::I;
        }
        else if (p.text == "u" or p.text == "U") {
            formants[p.begin_frame * frame_size] = NesoraVowelVectorConstant::U;
            formants[p.end_frame * frame_size - paddingTime] = NesoraVowelVectorConstant::U;
        }
        else if (p.text == "e" or p.text == "E") {
            formants[p.begin_frame * frame_size] = NesoraVowelVectorConstant::E;
            formants[p.end_frame * frame_size - paddingTime] = NesoraVowelVectorConstant::E;
        }
        else if (p.text == "o" or p.text == "O") {
            formants[p.begin_frame * frame_size] = NesoraVowelVectorConstant::O;
            formants[p.end_frame * frame_size - paddingTime] = NesoraVowelVectorConstant::O;
        }
        else if (p.text == "N") {
            formants[p.begin_frame * frame_size] = NesoraVowelVectorConstant::nasalN;
            formants[p.end_frame * frame_size - paddingTime] = NesoraVowelVectorConstant::nasalN;
        }
        else if (p.text == "pau" or p.text == "sil" or p.text == "cl") {
        }
        else {
            const auto constant = data.constants.find(p.text);

            if (constant == data.constants.end()) {
                std::cout << p.text << " を何て読めばいいか分からないかも" << std::endl;
            }
            else {
                for (const auto& vec : (*constant).second.vectors) {
                    if (vec.time < 0.0)
                        formants[p.end_frame * frame_size + vec.time * sampling_frequency] = vec.v;
                    else
                        formants[p.begin_frame * frame_size + vec.time * sampling_frequency] = vec.v;
                }
            }
        }
    }

    return formants;
}


NesoraTimeArray<double> NesoraFuruVoice::GenerateFricatives(std::vector<NesoraSegment> segments, size_t frame_size, double sampling_frequency, double fric) {
    NesoraTimeArray<double> fricatives;
    const size_t paddingTime = 88;

    fricatives[0] = 0;
    for (const auto& p : segments) {
        if (p.text == "a" or p.text == "i" or p.text == "u" or p.text == "e" or p.text == "o" or p.text == "N") {
            fricatives[p.begin_frame * frame_size] = fric;
            fricatives[p.end_frame * frame_size - paddingTime] = fric;
        }
        else if (p.text == "A" or p.text == "I" or p.text == "U" or p.text == "E" or p.text == "O") {
            fricatives[p.begin_frame * frame_size] = 1.0;
            fricatives[p.end_frame * frame_size - paddingTime] = 1.0;
        }
        else if (p.text == "pau" or p.text == "sil" or p.text == "cl") {
        }
        else {
            const auto constant = data.constants.find(p.text);

            if (constant == data.constants.end()) {
                std::cout << p.text << " を何て読めばいいか分からないかも" << std::endl;
            }
            else {
                for (const auto& vec : (*constant).second.fricatives) {
                    if (vec.time < 0.0)
                        fricatives[p.end_frame * frame_size + vec.time * sampling_frequency] = vec.v;
                    else
                        fricatives[p.begin_frame * frame_size + vec.time * sampling_frequency] = vec.v;
                }
            }
        }
    }

    return fricatives;
}

NesoraTimeArray<double> NesoraFuruVoice::GenerateVolumes(std::vector<NesoraSegment> segments, size_t frame_size, double sampling_frequency, double volume) {
    NesoraTimeArray<double> volumes;
    const size_t paddingTime = 88;

    volumes[0] = 0;
    for (const auto& p : segments) {
        if (p.text == "a" or p.text == "i" or p.text == "u" or p.text == "e" or p.text == "o" or p.text == "N") {
            volumes[p.begin_frame * frame_size] = volume;
            volumes[p.end_frame * frame_size - paddingTime] = volume;
        }
        else if (p.text == "A" or p.text == "I" or p.text == "U" or p.text == "E" or p.text == "O") {
            volumes[p.begin_frame * frame_size] = volume;
            volumes[p.end_frame * frame_size - paddingTime] = volume;
        }
        else if (p.text == "pau" or p.text == "sil" or p.text == "cl") {
            volumes[p.begin_frame * frame_size] = 0;
            volumes[p.end_frame * frame_size - paddingTime] = 0;
        }
        else {
            const auto constant = data.constants.find(p.text);

            if (constant == data.constants.end()) {
                std::cout << p.text << " を何て読めばいいか分からないかも" << std::endl;
                std::cout << p.begin_frame << ":" << p.end_frame << std::endl;
            }
            else {
                for (const auto& vec : (*constant).second.volumes) {
                    if (vec.time < 0.0)
                        volumes[p.end_frame * frame_size + vec.time * sampling_frequency] = vec.v * volume;
                    else
                        volumes[p.begin_frame * frame_size + vec.time * sampling_frequency] = vec.v * volume;
                }
            }
        }
    }

    return volumes;
}


// 有声フレームの音程差を半音単位で伸縮し、Hzの算術平均を目標にそろえる。
static void AdjustPitch(std::vector<double>& curve, const NesoraFuruVoiceData& voice) {
    if (!voice.matchVoiceF0 && voice.intonationScale == 1.0)
        return;

    size_t count = 0;
    double mean = 0.0;
    double peak = 0.0;
    for (double hz : curve) {
        if (hz > 0.0) {
            mean += (hz - mean) / ++count;
            peak = std::max(peak, hz);
        }
    }
    if (count == 0)
        return;

    const double target = voice.matchVoiceF0 ? voice.f0 : mean;
    double weightSum = 0.0;
    for (double& hz : curve) {
        if (hz > 0.0) {
            hz = std::pow(hz / peak, voice.intonationScale);
            if (hz == 0.0)
                throw std::out_of_range("抑揚が大きすぎかも");
            weightSum += hz;
        }
    }
    const double meanWeight = weightSum / count;
    for (double& weight : curve) {
        if (weight > 0.0) {
            weight = (weight / meanWeight) * target;
            if (!std::isfinite(weight) || weight == 0.0)
                throw std::out_of_range("ピッチが表現可能な範囲を超えているかも");
        }
    }
}

NesoraSynthesizeVector NesoraFuruVoice::GenerateSynthesizeVector(NesoraProsodyData r) {
    NesoraSynthesizeVector svec;
    svec.SetVoice(data.voice);
    svec.AddIntencity(0, data.harmonicsIntencitys);
    svec.AddEvenIntencity(0, data.evenIntencity);
    svec.AddOddIntencity(0, data.oddIntencity);
    svec.AddHarmonicsTilt(0, data.harmonicsTilt);
    svec.AddFricativeLowpassHz(0, data.fricativeLowpassHz);
    svec.AddFricativeLowpassQ(0, data.fricativeLowpassQ);
    svec.AddFricativeHighpassHz(0, data.fricativeHighpassHz);
    svec.AddFricativeHighpassQ(0, data.fricativeHighpassQ);
    svec.AddJitter(0, data.jitter);
    svec.AddSimmer(0, data.simmer);
    svec.AddAlternation(0, data.alternation);
    svec.AddCreakProsobability(0, data.creakProsobability);
    svec.AddCreakIntencity(0, data.creakIntencity);

    AdjustPitch(r.f0, data);
    svec.AddFrequency(0, data.f0);
    for (size_t i = 0; i < r.f0.size(); i++) {
        if (r.f0[i] == 0)
            svec.AddFrequency(i * r.frame_size, data.f0);
        else
            svec.AddFrequency(i * r.frame_size, r.f0[i]);
    }

    svec.SetFricatives(GenerateFricatives(r.phones, r.frame_size, (double)r.frame_size / r.frame_seconds, data.fricative));
    svec.SetVolumes(GenerateVolumes(r.phones, r.frame_size, (double)r.frame_size / r.frame_seconds, 0.2));
    svec.SetVowelVectors(GenerateFromants(r.phones, r.frame_size, (double)r.frame_size / r.frame_seconds));

    return svec;
}

