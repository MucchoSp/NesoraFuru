#include "NesoraFuru.h"
#include <algorithm>
#include <cmath>
#include <type_traits>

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
    std::ifstream stream(std::filesystem::u8path(filepath));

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
    return LoadVoiceFromJson(json);
}

static NesoraFuruVoiceData ParseVoice(nlohmann::json& json) {
    if (!json.is_object()) throw std::invalid_argument("Expected a voice object");
    if (json.contains("formatVersion")) {
        const auto& version = json.at("formatVersion");
        if (!version.is_number_integer() || (version != 1 && version != 2))
            throw std::invalid_argument("Unsupported voice format version");
    }
    // 旧版の合成パラメーターも読み込む。両方あれば現行の値を優先する。
    auto alias = [](nlohmann::json& obj, const char* oldKey, const char* key) {
        if (!obj.contains(key) && obj.contains(oldKey)) obj[key] = obj.at(oldKey);
    };
    if (json.contains("consonants"))
        for (auto& sound : json.at("consonants")) {
            alias(sound, "vowelVetors", "vowelVectors");
            alias(sound, "frequencys", "frequencies");
        }
    if (json.contains("formants"))
        for (auto& bank : json.at("formants"))
            for (auto& point : bank) alias(point, "intencity", "intensity");
    if (json.contains("harmonics")) {
        auto& h = json.at("harmonics");
        alias(h, "intensitys", "intensities");
        alias(h, "intencitys", "intensities");
        alias(h, "evenIntencity", "evenIntensity");
        alias(h, "oddIntencity", "oddIntensity");
    }
    if (json.contains("fricativeResponse")) alias(json.at("fricativeResponse"), "lowpass", "lowPass");
    if (json.contains("phonation")) {
        auto& p = json.at("phonation");
        alias(p, "simmer", "shimmer");
        alias(p, "creakProsobability", "creakProbability");
        alias(p, "creakIntencity", "creakIntensity");
    }
    if (!json.contains("name")) {
        throw std::invalid_argument("nameがないよ");
    }
    if (!json.contains("version")) {
        throw std::invalid_argument("versionがないよ");
    }
    if (!json.contains("f0")) {
        throw std::invalid_argument("f0がないよ");
    }
    if (!json.contains("fricative")) {
        throw std::invalid_argument("fricativeがないよ");
    }
    if (!json.contains("formants")) {
        throw std::invalid_argument("formantsがないよ");
    }
    if (!json.contains("consonants")) {
        throw std::invalid_argument("consonantsがないよ");
    }

    const double f0 = json.at("f0").get<double>();
    const double scale = json.value("intonationScale", 1.0);
    const bool match = json.value("matchVoiceF0", false);
    if (!std::isfinite(f0) || f0 <= 0.0)
        throw std::invalid_argument("f0には正の周波数（Hz）を指定してね");
    if (!std::isfinite(scale) || scale < 0.0)
        throw std::invalid_argument("intonationScaleには0以上を指定してね");

    NesoraFuruVoiceData data;
    data.name = json.at("name").get<std::string>();
    data.version = json.at("version").get<std::string>();
    data.f0 = f0;
    data.intonationScale = scale;
    data.matchVoiceF0 = match;
    data.fricative = json.at("fricative").get<double>();

    if (json.contains("harmonics")) {
        if (json.at("harmonics").contains("intensities")) {
            data.harmonicsIntensitys = json.at("harmonics").at("intensities").get<std::vector<double>>();
        }
        else {
            data.harmonicsIntensitys = {};
        }
        if (json.at("harmonics").contains("evenIntensity")) {
            data.evenIntensity = json.at("harmonics").at("evenIntensity").get<double>();
        }
        else {
            data.evenIntensity = 1.0;
        }
        if (json.at("harmonics").contains("oddIntensity")) {
            data.oddIntensity = json.at("harmonics").at("oddIntensity").get<double>();
        }
        else {
            data.oddIntensity = 1.0;
        }
        if (json.at("harmonics").contains("tilt")) {
            data.harmonicsTilt = json.at("harmonics").at("tilt").get<double>();
        }
        else {
            data.harmonicsTilt = 1.0;
        }
    }
    else {
        data.harmonicsIntensitys = {};
        data.evenIntensity = 1.0;
        data.oddIntensity = 1.0;
        data.harmonicsTilt = 1.0;
    }

    if (json.contains("phonation")) {
        if (json.at("phonation").contains("jitter")) {
        data.jitter = json.at("phonation").at("jitter").get<double>();
        }
        else {
            data.jitter = 0.0;
        }
        if (json.at("phonation").contains("shimmer")) {
        data.shimmer = json.at("phonation").at("shimmer").get<double>();
        }
        else {
            data.shimmer = 0.0;
        }
        if (json.at("phonation").contains("alternation")) {
        data.alternation = json.at("phonation").at("alternation").get<double>();
        }
        else {
            data.alternation = 1.0;
        }
        if (json.at("phonation").contains("creakProbability")) {
        data.creakProbability = json.at("phonation").at("creakProbability").get<double>();
        }
        else {
            data.creakProbability = 0.0;
        }
        if (json.at("phonation").contains("creakIntensity")) {
        data.creakIntensity = json.at("phonation").at("creakIntensity").get<double>();
        }
        else {
            data.creakIntensity = 1.0;
        }
    }
    else {
        data.jitter = 0.0;
        data.shimmer = 0.0;
        data.alternation = 1.0;
        data.creakProbability = 0.0;
        data.creakIntensity = 1.0;
    }

    if (json.contains("fricativeResponse")) {
        if (json.at("fricativeResponse").contains("lowPass")) {
            if (json.at("fricativeResponse").at("lowPass").contains("hz")) {
                data.fricativeLowpassHz = json.at("fricativeResponse").at("lowPass").at("hz").get<double>();
            }
            else {
                data.fricativeLowpassHz = 1000.0;
            }
            if (json.at("fricativeResponse").at("lowPass").contains("q")) {
                data.fricativeLowpassQ = json.at("fricativeResponse").at("lowPass").at("q").get<double>();
            }
            else {
                data.fricativeLowpassQ = 0.0;
            }
        }
        else {
            data.fricativeLowpassHz = 1000.0;
            data.fricativeLowpassQ = 0.0;
        }
        if (json.at("fricativeResponse").contains("highPass")) {
            if (json.at("fricativeResponse").at("highPass").contains("hz")) {
                data.fricativeHighpassHz = json.at("fricativeResponse").at("highPass").at("hz").get<double>();
            }
            else {
                data.fricativeHighpassHz = 1000.0;
            }
            if (json.at("fricativeResponse").at("highPass").contains("q")) {
                data.fricativeHighpassQ = json.at("fricativeResponse").at("highPass").at("q").get<double>();
            }
            else {
                data.fricativeHighpassQ = 0.0;
            }
        }
        else {
            data.fricativeHighpassHz = 1000.0;
            data.fricativeHighpassQ = 0.0;
        }
    }
    else {
        data.fricativeLowpassHz = 1000.0;
        data.fricativeLowpassQ = 0.0;
        data.fricativeHighpassHz = 1000.0;
        data.fricativeHighpassQ = 0.0;
    }
    if (!std::isfinite(data.fricativeLowpassHz) || data.fricativeLowpassHz <= 0.0)
        throw std::invalid_argument("fricativeResponse.lowPass.hzには正の周波数を指定してね");
    if (!std::isfinite(data.fricativeLowpassQ) || data.fricativeLowpassQ < 0.0)
        throw std::invalid_argument("fricativeResponse.lowPass.qには0以上を指定してね");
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
            data.voice.vowelFormantCube[i].buffer[j].h = json.at("formants").at(vowel_list[i])[j].at("intensity").get<double>();
            data.voice.vowelFormantCube[i].buffer[j].w = json.at("formants").at(vowel_list[i])[j].at("width").get<double>();
        }
    }

    data.constants = json.at("consonants").get<std::map<std::string, NesoraFuruConstantData>>();
    return data;
}

int NesoraFuruVoice::LoadVoiceFromJson(nlohmann::json json) {
    // 全項目を読み終えてから、例外の発生しない代入で現在の声を更新する。
    static_assert(std::is_nothrow_move_assignable_v<NesoraFuruVoiceData>);
    data = ParseVoice(json);
    return 0;
}

void NesoraFuruVoice::SetNesoraFuru() {

}



namespace {
    using Consonant = NesoraFuruConstantData;
    using Position = NesoraSynthesizeVowelVector;

    // 標準子音の未登録時だけ使う制御点。声のフォルマント・音源・フィルターはそのまま使う。
    // 時刻は秒。負の値は子音の終端からの距離を表す。
    Consonant Stop(Position place, bool voiced) {
        Consonant c;
        c.vectors = {{0, place}, {-0.010, place}};
        c.volumes = {{0, 0}, {-0.015, 0}, {-0.012, 1}, {-0.008, voiced ? 0.5 : 0.0}};
        c.fricatives = {{-0.015, voiced ? 0.5 : 1.0}, {-0.010, voiced ? 0.5 : 1.0}};
        return c;
    }

    Consonant Fricative(Position place, double noise, double delay = 0) {
        Consonant c;
        c.vectors = {{0, place}, {-0.010, place}};
        c.volumes = {{0, 0}, {delay + 0.003, 1}, {-0.010, 1}};
        if (delay > 0) c.volumes.insert(c.volumes.begin() + 1, {delay, 0});
        c.fricatives = {{0, noise}, {-0.010, noise}};
        return c;
    }

    Consonant Sonorant(Position place) {
        Consonant c;
        c.vectors = {{0, place}, {-0.010, place}};
        c.volumes = {{0, 1}, {-0.010, 1}};
        return c;
    }

    // 拗音・合拗音は前半の閉鎖や摩擦を残し、後半でイ・ウの位置を経て母音へ移る。
    Consonant Glide(Consonant c, Position target) {
        for (auto& p : c.volumes) if (p.time < 0) p.time -= 0.010;
        for (auto& p : c.vectors) if (p.time < 0) p.time -= 0.010;
        for (auto& p : c.fricatives) if (p.time < 0) p.time -= 0.010;
        c.volumes.push_back({-0.010, 1});
        c.vectors.push_back({-0.010, target});
        if (!c.fricatives.empty()) c.fricatives.push_back({-0.010, 0});
        return c;
    }

    const std::map<std::string, Consonant>& DefaultConsonants() {
        using namespace NesoraVowelVectorConstant;
        static const auto defaults = [] {
            std::map<std::string, Consonant> c = {
                {"k", Stop(A, false)}, {"g", Stop(A, true)},
                {"t", Stop(I, false)}, {"d", Stop(I, true)},
                {"p", Stop(U, false)}, {"b", Stop(U, true)},
                {"s", Fricative(I, 1)}, {"z", Fricative(I, 0.65)},
                {"sh", Fricative(E, 1)}, {"j", Fricative(E, 0.65, 0.010)},
                {"ch", Fricative(E, 1, 0.010)}, {"ts", Fricative(I, 1, 0.010)},
                {"h", Fricative(A, 1)}, {"f", Fricative(U, 1)}, {"v", Fricative(U, 0.55)},
                {"n", Sonorant(nasalN)}, {"m", Sonorant(nasalM)},
                {"r", Sonorant(flapR)}, {"y", Sonorant(I)}, {"w", Sonorant(U)}
            };
            c.at("r").volumes = {{0, 0}, {0.003, 0}, {-0.010, 1}};
            for (const std::string base : {"k", "g", "t", "d", "n", "m", "h", "p", "b", "r"})
                c.emplace(base + "y", Glide(c.at(base), I));
            for (const std::string base : {"k", "g"})
                c.emplace(base + "w", Glide(c.at(base), U));
            return c;
        }();
        return defaults;
    }

    template<class T>
    void AddConsonantTrack(const NesoraFuruVoiceData& voice, const NesoraSegment& p,
                           size_t frameSize, double rate,
                           std::vector<NesoraTimeVariable<T>> Consonant::* track,
                           NesoraTimeArray<T>& output, double gain = 1) {
        const auto found = voice.constants.find(p.text);
        const Consonant* sound;
        if (found != voice.constants.end()) {
            // 空のトラックも制作者の設定として尊重する。
            sound = &found->second;
        } else {
            const auto& defaults = DefaultConsonants();
            const auto fallback = defaults.find(p.text);
            if (fallback == defaults.end())
                throw std::invalid_argument("Unsupported consonant: " + p.text);
            sound = &fallback->second;
            // 手動で短くした子音でも補完点が隣の音素に出ないようにする。
            rate = (std::min)(rate, (p.end_frame - p.begin_frame) * frameSize / 0.030);
        }
        for (const auto& point : sound->*track) {
            const auto origin = point.time < 0 ? p.end_frame : p.begin_frame;
            output[origin * frameSize + point.time * rate] = point.v * gain;
        }
    }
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
            AddConsonantTrack(data, p, frame_size, sampling_frequency, &Consonant::vectors, formants);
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
            AddConsonantTrack(data, p, frame_size, sampling_frequency, &Consonant::fricatives, fricatives);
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
            AddConsonantTrack(data, p, frame_size, sampling_frequency, &Consonant::volumes, volumes, volume);
        }
    }

    return volumes;
}


// 有声フレームの音程差を半音単位で伸縮し、Hzの算術平均を目標にそろえる。
void nesora::AdjustPitch(std::vector<double>& curve, const NesoraFuruVoiceData& voice) {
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

NesoraSynthesizeVector NesoraFuruVoice::GenerateSynthesizeVector(NesoraProsodyData r, bool adjustPitch) {
    NesoraSynthesizeVector svec;
    svec.SetVoice(data.voice);
    svec.AddIntensity(0, data.harmonicsIntensitys);
    svec.AddEvenIntensity(0, data.evenIntensity);
    svec.AddOddIntensity(0, data.oddIntensity);
    svec.AddHarmonicsTilt(0, data.harmonicsTilt);
    svec.AddFricativeLowpassHz(0, data.fricativeLowpassHz);
    svec.AddFricativeLowpassQ(0, data.fricativeLowpassQ);
    svec.AddFricativeHighpassHz(0, data.fricativeHighpassHz);
    svec.AddFricativeHighpassQ(0, data.fricativeHighpassQ);
    svec.AddJitter(0, data.jitter);
    svec.AddShimmer(0, data.shimmer);
    svec.AddAlternation(0, data.alternation);
    svec.AddCreakProbability(0, data.creakProbability);
    svec.AddCreakIntensity(0, data.creakIntensity);

    if (adjustPitch)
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

