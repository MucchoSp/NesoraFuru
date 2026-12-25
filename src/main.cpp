// Im going to create a new Nesora Furu!!!
//

#ifdef _WIN32
#include <windows.h>
#pragma comment(lib, "winmm.lib")
#endif

#include "NesoraFuru.h"

int main(int argc, char** argv) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif

	std::cout << "Welcome to Nesora0-4" << std::endl;

	auto start = std::chrono::system_clock::now();
	try {
		std::string NesoraDirectory = "D:\\Nesora\\NesoraFuru\\";
		nesora::NesoraFuru furu;
		if (argc >= 2 && std::string(argv[1]) == "--rule") {
			const std::string dictionary = argc > 2 ? argv[2] : NesoraDirectory + "dictionaries\\open_jtalk_dic_utf_8-1.11";
			furu.SetRuleAnalyzer(dictionary);
			if (furu.LoadVoice(argc > 3 ? argv[3] : "../../../NesoraYura.json") != 0)
				throw std::runtime_error("声の読み込みに失敗しました。");
			// 固定の 200 Hz を試聴するため、声側の音程補正を無効にする。
			const auto text = furu.Synthesize("こんにちは、ねそらです。", false);
			const auto kana = furu.SynthesizeAques("アメ'ガ/フル。", false);
			if (text.empty() || kana.empty() ||
				!writeWavFile("RuleText.wav", text, 48000) ||
				!writeWavFile("RuleKana.wav", kana, 48000))
				throw std::runtime_error("ルール韻律の WAV を出力できませんでした。");
			return 0;
		}
        furu.SetAnalyzer(NesoraDirectory + "dictionaries\\open_jtalk_dic_utf_8-1.11",NesoraDirectory + "dictionaries\\MMDAgent_Example-1.8\\Voice\\mei\\mei_normal.htsvoice");
		furu.LoadVoice("../../../NesoraYura.json");
		writeWavFile("FuruOut.wav", furu.Synthesize("例えば、こういう日本語の文章を読み上げられるようにするために形態素解析をする必要があるんだけど、自前で作るのはありえん大変なので、OpenJTalkを使ったってわけ。"), 48000);
		writeWavFile("FuruOutATR503-4.wav", furu.Synthesize("物価の変動を考慮して、給付水準を決める必要がある。"), 48000);
	}
	catch (const std::exception& e) {
		std::cerr << "エラー: " << e.what() << '\n';
		return 1;
	}
	auto end = std::chrono::system_clock::now();
	std::cout << "time: " << (double)std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() / 1000.0 << " ms" << std::endl;

	return 0;
}
