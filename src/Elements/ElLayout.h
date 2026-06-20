#pragma once

#include "../Common.h"
#include "Utils/Math/Vector.h"

namespace Carpet {
    enum InheritLit { Inherit = 8 };

    struct LayoutDirection {
        enum E : u8 {
            TOP_TO_BOTTOM,
            LEFT_TO_RIGHT,
            INHERIT = Inherit,
        };
        static E Inherit(E self, E inherit) {
            return self == INHERIT ? inherit : self;
        }
    };

    struct Length {
        // by default, if type == EXACT, the number is minValue
        float value = 0.0f;
        enum Unit : u8 {
            PIXELS, PERCENT, GROW, AUTO, FIT, INHERIT = Inherit, BAD_VALUE = 255
        } unit = INHERIT;
        Length() = default;
        Length(Unit unit) : unit(unit) {}
        Length(float value, Unit unit = PIXELS) : value(value), unit(unit) {}

        bool operator==(const Length& other) const = default;
        bool operator==(Unit u) const { return unit == u; }
        const float& operator*() const { return value; }
        float& operator*() { return value; }

        Length Inherit(Length parentLength) const;

        // assumes only PIXELS or AUTO, returns empty, unused space
        static float Split(Length& left, Length& right, float space);

        static constexpr const char* UNIT_NAMES[] = {
            "px", "%", "grow", "auto", "fit", "inherit"
        };
    };
    template <Length::Unit ...Us> using LengthMustBe = Length;

    enum Direction : u8 {
        TOP, RIGHT, BTM, LEFT
    };
    static constexpr const char* DIRECTION_NAMES[] = {
        "TOP", "RIGHT", "BTM", "LEFT"
    };

    struct QuadDir {
        float values[4] = {};
        Length::Unit units[4] = {};

        QuadDir() = default;
        QuadDir(Length x) : QuadDir(x, x, x, x) {}
        QuadDir(Length y, Length x) : QuadDir(y, x, y, x) {}
        QuadDir(Length top, Length x, Length btm) : QuadDir(top, x, btm, x) {}
        QuadDir(Length top, Length right, Length btm, Length left)
            : values { *top, *right, *btm, *left }, units { top.unit, right.unit, btm.unit, left.unit } {}

        Length Get(Direction dir)     const { return { values[dir], units[dir] }; }
        float  GetVal(Direction dir)  const { return values[dir]; }
        Length::Unit GetUnit(Direction dir) const { return units[dir]; }
        Length operator[](Direction dir) const { return Get(dir); }

        void Set(Direction dir, Length len) {
            values[dir] = len.value;
            units[dir] = len.unit;
        }

        QuadDir Inherit(const QuadDir& parentVal) const;
        float X() const { return GetVal(RIGHT) + GetVal(LEFT); }
        float Y() const { return GetVal(TOP)   + GetVal(BTM); }
        fv2 TotalSize() const { return { X(), Y() }; }
        fv2 TopLeft()   const { return { GetVal(LEFT), GetVal(TOP) }; }

        void AssumeIsFixed() const;
        void AssumeIsFixedOrAuto() const;
    };

    struct ElLayout {
        Length width = Length::AUTO, height = Length::AUTO;
        QuadDir padding;
        QuadDir margin;
        Length gapSize = 0; // not inherited
        LayoutDirection::E layoutDir = LayoutDirection::INHERIT;

        // <-                   -> margin
        //   <----------------->   width
        //   <--->         <--->   padding
        //
        // +---------------------+ < outer box/size
        // | +-----------------+ | < box/size
        // | |   +---------+   | | < inner box/size
        // | |   | content |   | |
        // | |   +---------+   | |
        // | +-----------------+ |
        // +---------------------+

        fv2 Size() const { return { *width, *height }; }
        fv2 InnerSize() const { return Size() - padding.TotalSize(); }
        float InnerWidth()  const { return *width - padding.X(); }
        float InnerHeight() const { return *height - padding.X(); }
        fv2 OuterSize() const { return Size() + margin.TotalSize(); }

        ElLayout InheritFrom(const ElLayout& inheritLayout) const;
        void Resolve(const ElLayout& outerLayout);
    };
} // Carpet