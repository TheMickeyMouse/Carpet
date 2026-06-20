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
        if (allowed & (1 << Length::AUTO) && Expect("auto")) return { Length::AUTO };
        if (allowed & (1 << Length::GROW) && Expect("grow")) return { Length::GROW };
        if (allowed & (1 << Length::FIT)  && Expect("fit"))  return { Length::FIT };
        if (Expect("inherit")) return { Length::INHERIT };
        return nullptr;
    }

    Option<float> ElParsing::Context::TryParsePureLength() {
        if (const auto x = TryParseLength(0)) return **x;
        else return nullptr;
    }

    Option<QuadDir> ElParsing::Context::TryParseQuad(bool allowsAuto) {
        Length sides[4] = {};
        int i = 0;
        for (; i < 4; ++i) {
            Option oneSide = TryParseLength(BIT_FLAG<Length::PERCENT> | (allowsAuto ? BIT_FLAG<Length::AUTO> : 0));
            if (oneSide) sides[i] = *oneSide;
            else break;
        }
        switch (i) {
            case 1: return QuadDir { sides[0] };
            case 2: return QuadDir { sides[0], sides[1] };
            case 3: return QuadDir { sides[0], sides[1], sides[2] };
            case 4: return QuadDir { sides[0], sides[1], sides[2], sides[3] };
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
            return innerString.Escape();
        }
        return nullptr;
    }

    Option<LayoutDirection::E> ElParsing::Context::TryParseLayoutDir() {
        if (Expect("row"))    return LayoutDirection::LEFT_TO_RIGHT;
        if (Expect("column")) return LayoutDirection::TOP_TO_BOTTOM;
        if (Expect("inherit")) return LayoutDirection::INHERIT;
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
}
