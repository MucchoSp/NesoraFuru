#pragma once
#include <string>
#include <string_view>

namespace nesora::reading {
    // text2mecab の全角化後に扱う。日時や演算子だけ補い、数と助数詞は辞書に任せる。
    using View = std::u32string_view;
    inline bool Digit(char32_t c) { return U'０' <= c && c <= U'９'; }
    inline bool Latin(char32_t c) {
        return (U'Ａ' <= c && c <= U'Ｚ') || (U'ａ' <= c && c <= U'ｚ');
    }
    inline char32_t At(View s, size_t i) { return i < s.size() ? s[i] : 0; }
    inline bool KanjiNumber(char32_t c) {
        return View(U"〇零一二三四五六七八九十百千万億兆").find(c) != View::npos;
    }
    inline bool Minus(char32_t c) { return c == U'−' || c == U'－'; }
    inline size_t DigitsEnd(View s, size_t i) {
        while (Digit(At(s, i))) ++i;
        return i;
    }
    inline int Value(View s) {
        int n = 0;
        for (auto c : s) n = n * 10 + (c - U'０');
        return n;
    }
    inline View TrimZeros(View s) {
        while (s.size() > 1 && s.front() == U'０') s.remove_prefix(1);
        return s;
    }

    inline bool Date(int year, int month, int day) {
        constexpr int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
        const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        return year > 0 && month >= 1 && month <= 12 && day >= 1 &&
               day <= days[month] + (month == 2 && leap);
    }

    // 先頭に続く区切りをまとめて見る。連続する電話番号、URL や型番の途中からは変換しない。
    inline bool Compound(View s, size_t& i, size_t end, std::u32string& out) {
        const auto sep = At(s, end);
        if (sep != U'：' && sep != U'／' && !Minus(sep)) return false;
        const auto a = s.substr(i, end - i);
        const auto second = DigitsEnd(s, end + 1);
        const auto b = s.substr(end + 1, second - end - 1);
        if (b.empty()) return false;
        const auto next = At(s, second);
        const bool triple = next == sep;
        const auto last = triple ? DigitsEnd(s, second + 1) : second;
        const auto c = triple ? s.substr(second + 1, last - second - 1) : View{};
        const auto after = At(s, last);
        if (after == U'：' || after == U'／' || Minus(after) || Latin(after) || after == U'．')
            return false;
        if (sep == U'：') {
            if (a.size() > 2 || b.size() != 2 || (triple && c.size() != 2)) return false;
            if (Value(a) > 24 || Value(b) > 59 || Value(c) > 59 ||
                (Value(a) == 24 && (Value(b) || Value(c)))) return false;
            out += TrimZeros(a);
            out += U'時';
            if (Value(b) || triple) {
                out += TrimZeros(b);
                out += U'分';
            }
            if (triple) {
                out += TrimZeros(c);
                out += U'秒';
            }
            i = last;
            return true;
        }
        if (triple) {
            if (a.size() != 4 || b.size() > 2 || c.size() > 2 ||
                !Date(Value(a), Value(b), Value(c))) return false;
            out += a;
            out += U'年';
            out += TrimZeros(b);
            out += U'月';
            out += TrimZeros(c);
            out += U'日';
        } else if (sep == U'／') {
            // 年なしでは分数を基本とし、日付の手掛かりがある場合だけ月日にする。
            const auto tail = s.substr(last);
            auto prefix = s.substr(0, i);
            if (!prefix.empty() && View(U"はが：").find(prefix.back()) != View::npos) prefix.remove_suffix(1);
            const auto ends = [&](View word) {
                return prefix.size() >= word.size() && prefix.substr(prefix.size()-word.size()) == word;
            };
            const bool calendar = ends(U"日付") || ends(U"締切") || ends(U"締め切り") || ends(U"予定日") ||
                ends(U"開催日") || ends(U"今日") || ends(U"明日") ||
                tail.substr(0, 2) == U"まで" ||
                (after == U'（' && View(U"月火水木金土日").find(At(s, last+1)) != View::npos) ||
                (after == U'に' && View(U"会集出開帰行発到着予変登締実").find(At(s, last+1)) != View::npos);
            if (calendar && a.size() <= 2 && b.size() <= 2 && Date(2000, Value(a), Value(b))) {
                out += TrimZeros(a);
                out += U'月';
                out += TrimZeros(b);
                out += U'日';
            } else {
                if (TrimZeros(b) == U"０") return false;
                out += b;
                out += U"ブンノ";
                out += a;
            }
        } else return false;
        i = last;
        return true;
    }

    inline bool RangeStart(View s) {
        if (s.empty()) return false;
        if (Digit(s.back())) return true;
        for (View unit : {U"℃", U"°Ｃ", U"度", U"％", U"円", U"時", U"分", U"日", U"人",
                          U"ｋｇ", U"ｃｍ", U"ｋｍ", U"ｍ", U"ｇ"}) {
            if (s.size() > unit.size() && s.substr(s.size()-unit.size()) == unit &&
                Digit(s[s.size()-unit.size()-1])) return true;
        }
        return false;
    }

    inline std::u32string Numbers(View s) {
        std::u32string out;
        for (size_t i = 0; i < s.size();) {
            const auto ch = s[i], prev = At(s, i - 1), next = At(s, i + 1);
            if (Digit(ch)) {
                const size_t end = DigitsEnd(s, i);
                if (!Latin(prev) && prev != U'．' && prev != U'／' && prev != U'：' &&
                    !(Minus(prev) && i >= 2 && (Digit(s[i-2]) || Latin(s[i-2]))) &&
                    Compound(s, i, end, out)) continue;
                const auto digits = s.substr(i, end - i);
                // 「０９時０５分」などはゼロの連続読みでアクセント核がずれる。
                const bool padded = digits.size() == 2 && digits.front() == U'０' &&
                    View(U"月日時分秒").find(At(s, end)) != View::npos && prev != U'．' && !Latin(prev);
                out += padded ? TrimZeros(digits) : digits;
                i = end;
                continue;
            }
            if (ch == U'分' && next == U'の' && (Digit(prev) || KanjiNumber(prev)) &&
                (Digit(At(s, i+2)) || KanjiNumber(At(s, i+2)))) {
                out += U"ブンノ";
                i += 2;
                continue;
            }
            if (Digit(prev) && (ch == U'℃' || (ch == U'°' && next == U'Ｃ'))) {
                out += U'度';
                i += ch == U'℃' ? 1 : 2;
                continue;
            }
            if (ch == U'＋' || Minus(ch) || ch == U'＝' || ch == U'＊' || ch == U'〜' || ch == U'～') {
                size_t l = i, r = i + 1;
                while (l && s[l-1] == U'　') --l;
                while (At(s, r) == U'　') ++r;
                const auto left = At(s, l-1), right = At(s, r);
                const bool number = Digit(left) || left == U'）';
                const bool operand = Digit(right) || right == U'（';
                const auto integerEnd = DigitsEnd(s, r);
                const bool decimal = At(s, integerEnd) == U'．' && Digit(At(s, integerEnd+1));
                size_t numberEnd = decimal ? DigitsEnd(s, integerEnd+1) : integerEnd;
                while (At(s, numberEnd) == U'　') ++numberEnd;
                View token;
                const bool signedNumber = (Minus(right) || right == U'＋') && Digit(At(s, r+1));
                if ((ch == U'〜' || ch == U'～') && (operand || signedNumber) && RangeStart(s.substr(0, l))) {
                    token = U"から";
                } else if (number && operand) {
                    if (ch == U'＝') token = decimal ? U"イコール　" : U"イコール";
                    else if (ch == U'＋') token = U"＋";
                    else if (ch == U'＊') token = U"×";
                    else if (Minus(ch)) {
                        // 単独の短い引き算と等式。番号のハイフンに「ひく」を補わない。
                        const bool expression = l <= 3 && numberEnd == s.size() &&
                            DigitsEnd(s, 0) == l && integerEnd-r <= 3 && s.front() != U'０' && right != U'０';
                        if (l != i || r != i+1 || expression || At(s, numberEnd) == U'＝')
                            token = U"ひく";
                    }
                } else if (operand && !Latin(left) && !KanjiNumber(left) && left != U'／' &&
                           !Minus(left) && left != U'＋') {
                    if (Minus(ch)) token = U"マイナス";
                    if (ch == U'＋') token = U"プラス";
                } else if (number && ch == U'＝' && signedNumber) token = U"イコール";
                if (!token.empty()) {
                    while (!out.empty() && out.back() == U'　') out.pop_back();
                    out += token;
                    i = r;
                    continue;
                }
            }
            out += ch;
            ++i;
        }
        return out;
    }
}
