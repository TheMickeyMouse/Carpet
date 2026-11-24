#pragma once
#include "El.h"
#include "Fonts/TextAlign.h"

namespace Carpet {
    class TextEl : public El {
    public:
        String text;
        float fontSize;
        u8 alignment = TextAlign::LEFT;
        bool wordWrap = false;
        fColor color = { 0 };

        TextEl() = default;
        ~TextEl() override = default;
        void Draw(Canvas& canvas) override;

        using Self = TextEl;
        static const ElMeta META;
        const ElMeta& GetMeta() const override { return META; }
    };
} // Carpet