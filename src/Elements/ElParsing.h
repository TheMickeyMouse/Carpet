#pragma once
#include "ElLayout.h"
#include "Fonts/TextAlign.h"

namespace Carpet {
    template <u32... Xs>
    static constexpr u32 PACK_OR = (... | Xs);
    template <u32... Bits>
    static constexpr u32 BIT_FLAG = PACK_OR<(1 << Bits)...>;

    struct ElParsing {
        struct Context {
            Str currentStr;

            bool Expect(Str word);
            bool End() const;

            Option<float> TryParseNum();
            // accpets '(<number> ?(px | em | %)) | grow | fit | auto | inherit'
            Option<Length> TryParseLength(u32 allowed = BIT_FLAG<Length::PERCENT, Length::AUTO, Length::GROW, Length::FIT>);
            // accpets '<number> ?(px | em)'
            Option<float> TryParsePureLength();
            // accepts '((<number> ?(px | em | %)) | auto){1, 4}'
            Option<QuadDir> TryParseQuad(bool allowsAuto);
            // accepts '((<number> ?(px | em))){2}'
            Option<fv2> TryParsePos();

            // accepts only '#[0-9a-fA-F]{3 | 4 | 6 | 8}' (hex code notation)
            Option<fColor> TryParseColor();

            // accepts '('|") .* \1' (classic strings)
            Option<String> TryParseString();

            // accepts 'row | column | inherit'
            Option<LayoutDirection::E> TryParseLayoutDir();
            // accpets 'left | right | center | justify'
            Option<TextAlign::AlignOptions> TryParseTextAlign();
        };
    };
}
