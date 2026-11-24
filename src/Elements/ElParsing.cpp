#include "ElParsing.h"

namespace Carpet {
    Option<float> ElParsing::Context::TryParseNum() {
        while (Chr::IsWhitespace(currentStr.First())) currentStr.Advance(1);
        if (!currentStr) return nullptr;

        const auto [i, val] = Text::ParsePartial<float>(currentStr);
        if (i) currentStr.Advance(*i);
        return val;
    }

    Option<Length> ElParsing::Context::TryParseLength(u32 allowed) {
        // TODO: make this inherit parent
        static constexpr float ONE_EM = 19.0f;

        if (const auto v = TryParseNum()) {
            if (Expect("px")) return { *v };
            if (Expect("em")) return { *v * ONE_EM };
            if (allowed & (1 << Length::PERCENT) && Expect("%")) return {{ *v, Length::PERCENT }};
            return { *v };
        }
        if (allowed & (1 << Length::AUTO)    && Expect("auto")) return { Length::AUTO };
        if (allowed & (1 << Length::GROW)    && Expect("grow")) return { Length::GROW };
        if (allowed & (1 << Length::FIT)     && Expect("fit"))  return { Length::FIT };
        if (allowed & (1 << Length::INHERIT) && Expect("inherit")) return { Length::INHERIT };
        return nullptr;
    }

    Option<float> ElParsing::Context::TryParsePureLength() {
        if (const auto x = TryParseLength(0)) return **x;
        else return nullptr;
    }

    Option<Padding> ElParsing::Context::TryParsePadding() {
        float sides[4] = {};
        int i = 0;
        for (; i < 4; ++i) {
            Option oneSide = TryParsePureLength();
            if (oneSide) sides[i] = *oneSide;
            else break;
        }
        switch (i) {
            case 1: return Padding { sides[0], sides[0], sides[0], sides[0] };
            case 2: return Padding { sides[0], sides[1], sides[0], sides[1] };
            case 3: return Padding { sides[0], sides[1], sides[2], 0 };
            case 4: return Padding { sides[0], sides[1], sides[2], sides[3] };
            default: return nullptr;
        }
    }

    Option<Margin> ElParsing::Context::TryParseMargin() {
        float sides[4] = {};
        bool isAuto[2] = {};
        int i = 0;
        for (; i < 4; ++i) {
            Option oneSide = TryParseLength(BIT_FLAG<Length::AUTO>);
            if (oneSide) {
                sides[i] = **oneSide;
                isAuto[i & 1] = oneSide->unit == Length::AUTO;
            } else break;
        }
        switch (i) {
            case 1: return Margin { sides[0], sides[0], sides[0], sides[0], isAuto[0], isAuto[0] };
            case 2: return Margin { sides[0], sides[1], sides[0], sides[1], isAuto[0], isAuto[1] };
            case 3: return Margin { sides[0], sides[1], sides[2], 0,        isAuto[0], isAuto[1] };
            case 4: return Margin { sides[0], sides[1], sides[2], sides[3], isAuto[0], isAuto[1] };
            default: return nullptr;
        }
    }

    Option<fv2> ElParsing::Context::TryParsePos() {
        Option<float> x = TryParsePureLength(); if (!x) return nullptr;
        Option<float> y = TryParsePureLength(); if (!y) return nullptr;
        return {{ *x, *y }};
    }

    Option<fColor> ElParsing::Context::TryParseColor() {
        if (!Expect("#")) return nullptr;
        for (const u32 testLength : { 8, 6, 4, 3 }) {
            if (currentStr.Length() < testLength) continue;
            if (const auto color = fColor::FromHex(currentStr.First(testLength))) {
                currentStr.Advance(testLength);
                return color;
            }
        }
        return nullptr;
    }

    Option<String> ElParsing::Context::TryParseString() {
        const char quote = currentStr.First();
        usize i = 1;
        if (quote != '"' && quote != '\'') return nullptr;
        while (i + 1 < currentStr.Length() && currentStr[i + 1] != quote && currentStr[i] != '\\') {
            ++i;
        }
        if (currentStr[i + 1] == quote) {
            const Str innerString = currentStr.Substr(1, i);
            currentStr.Advance(i + 2);
            return innerString.Unescape();
        }
        return nullptr;
    }

    Option<Axis::E> ElParsing::Context::TryParseAxis() {
        if (Expect("row"))    return Axis::X;
        if (Expect("column")) return Axis::Y;
        if (Expect("inherit")) return Axis::INHERIT;
        return nullptr;
    }

    Option<TextAlign::AlignOptions> ElParsing::Context::TryParseTextAlign() {
        if (Expect("left"))    return TextAlign::LEFT;
        if (Expect("right"))   return TextAlign::RIGHT;
        if (Expect("center"))  return TextAlign::CENTER;
        if (Expect("justify")) return TextAlign::JUSTIFY;
        return nullptr;
    }

    bool ElParsing::Context::Expect(Str word) {
        if (currentStr.StartsWith(word)) {
            currentStr.Advance(word.Length());
            return true;
        }
        return false;
    }

    bool ElParsing::Context::End() const {
        return currentStr.IsEmpty();
    }

    Option<bool> ElParsing::Context::TryParseBool() {
        if (Expect("0") || Expect("false")) return false;
        if (Expect("1") || Expect("true"))  return true;
        return nullptr;
    }
}
