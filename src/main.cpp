// Im going to create a new Nesora Furu!!!
//

#ifdef _WIN32
#include <windows.h>
#pragma comment(lib, "winmm.lib")
#endif

#include "NesoraFuru.h"
#include <filesystem>

int main(int argc, char** argv) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif

	std::cout << "Welcome to Nesora0-4" << std::endl;

	auto start = std::chrono::system_clock::now();
	try {
		namespace fs = std::filesystem;
		nesora::NesoraFuru furu;
		const bool demo = argc >= 2 && std::string(argv[1]) == "--rule";
		if (demo) {
			const int first = demo ? 2 : 1;
			const auto dictionary = argc > first ? fs::path(argv[first])
				: fs::path("dictionaries") / "open_jtalk_dic_utf_8-1.11";
			const auto voice = argc > first + 1 ? fs::path(argv[first + 1])
				: fs::path("voices") / "NesoraYura" / "voices" / "default" / "voice.json";
			const auto rules = argc > first + 2 ? fs::path(argv[first + 2]) : voice.parent_path() / "prosody.json";
			if (argc > first + 2 || fs::exists(rules)) {
				furu.SetRuleAnalyzer(dictionary.string(), rules.u8string());
				std::cout << "韻律設定: " << rules.u8string() << '\n';
			}
			else {
				furu.SetRuleAnalyzer(dictionary.string());
			}
			if (furu.LoadVoice(voice.u8string()) != 0)
				throw std::runtime_error("声の読み込みに失敗しました。");
			if (demo) {
				// ルールで生成した F0 をそのまま試聴するため、声側の音程補正を無効にする。
				const auto text = furu.Synthesize("こんにちは、ねそらです。", false);
				const auto kana = furu.SynthesizeAques("アメ'ガ/フル。", false);
				const auto sentence = furu.Synthesize("朝の光が窓から差し込んで、部屋が明るくなりました。", false);
				const auto micro = furu.SynthesizeAques("カガカガ/タダタダ、キギキギ/タンタン。", false);
				// 文末記号だけを変えて語尾の下降・上昇を比較する。
				const auto statement = furu.Synthesize("明日は雨。", false);
				const auto question = furu.Synthesize("明日は雨？", false);
				// 同じ有核句を繰り返し、最後の休止でダウンステップが戻ることを試聴する。
				const auto steps = furu.SynthesizeAques("ア'メガ/ア'メガ/ア'メガ、ア'メガ。", false);
				// 同じ音素列で、核を 1、2、0（平板）の順に変える。
				std::vector<double> accent;
				for (const auto* phrase : { "ハ'シガ。", "ハシ'ガ。", "ハシガ。" }) {
					const auto samples = furu.SynthesizeAques(phrase, false);
					if (samples.empty()) throw std::runtime_error("アクセントの試聴音声を生成できませんでした。");
					if (!accent.empty()) accent.insert(accent.end(), 48000 / 5, 0.0);
					accent.insert(accent.end(), samples.begin(), samples.end());
				}
				if (text.empty() || kana.empty() || sentence.empty() || steps.empty() ||
					statement.empty() || question.empty() || micro.empty() ||
					!writeWavFile("RuleMicro.wav", micro, 48000) ||
					!writeWavFile("RuleStatement.wav", statement, 48000) ||
					!writeWavFile("RuleQuestion.wav", question, 48000) ||
					!writeWavFile("RuleText.wav", text, 48000) ||
					!writeWavFile("RuleKana.wav", kana, 48000) ||
					!writeWavFile("RuleSentence.wav", sentence, 48000) ||
					!writeWavFile("RuleDownstep.wav", steps, 48000) ||
					!writeWavFile("RuleAccent.wav", accent, 48000))
					throw std::runtime_error("ルール韻律の WAV を出力できませんでした。");
				return 0;
			}
		} else {
			furu.SetRuleAnalyzer("D:\\Nesora\\NesoraFuru\\dictionaries\\open_jtalk_dic_utf_8-1.11", "../../../prosody.json");
			furu.LoadVoice("../../../NesoraYura.json");
			writeWavFile("FuruOut.wav", furu.Synthesize("例えば、こういう日本語の文章を読み上げられるようにするために形態素解析をする必要があるんだけど、自前で作るのはありえん大変なので、OpenJTalkを使ったってわけ。"), 48000);
			writeWavFile("FuruOutATR503-4.wav", furu.Synthesize("物価の変動を考慮して、給付水準を決める必要がある。"), 48000);
		}
	}
	catch (const std::exception& e) {
		std::cerr << "エラー: " << e.what() << '\n';
		return 1;
	}
	auto end = std::chrono::system_clock::now();
	std::cout << "time: " << (double)std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0 << " ms" << std::endl;

	return 0;
}
