#pragma once

#include "../Common.h"
#include "Utils/Math/Vector.h"

namespace Carpet {
    enum InheritLit { Inherit = 8 };

    struct Axis {
        enum E : u8 {
            X,
            Y,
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

        static constexpr const char* UNIT_NAMES[] = {
            "px", "%", "grow", "auto", "fit", "inherit"
        };
    };
    template <Length::Unit ...Us> using LengthMustBe = Length;

    enum Direction {
        TOP, RIGHT, BTM, LEFT
    };
    inline Axis::E IntoAxis(Direction d) { return d == TOP || d == BTM ? Axis::Y : Axis::X; }
    static constexpr const char* DIRECTION_NAMES[] = {
        "TOP", "RIGHT", "BTM", "LEFT"
    };

    struct Padding {
        float values[4] = {}; // 0 = top, 1 = right, 2 = btm, 3 = left
        float& operator[](Direction dir) { return values[dir]; }
        const float& operator[](Direction dir) const { return values[dir]; }
        float X() const { return values[1] + values[3]; }
        float Y() const { return values[0] + values[2]; }
        fv2 Total() const { return { X(), Y() }; }
        fv2 TopLeft() const { return { values[0], values[3] }; }
    };

    struct Margin {
        float values[4] = {};
        bool isAutoX = false, isAutoY = false;

        bool IsAutoAlong(Axis::E axis) const { return axis == Axis::X ? isAutoX : isAutoY; }
        Length operator[](Direction dir) { return IsAutoAlong(IntoAxis(dir)) ? Length::AUTO : Length { values[dir] }; }
        const float& operator[](Direction dir) const { return values[dir]; }

        float X() const { return values[1] + values[3]; }
        float Y() const { return values[0] + values[2]; }
        fv2 Total() const { return { X(), Y() }; }
    };

    struct Size {
        // stores minimum and maximum constraints
        float width = 0, height = 0;
        Length::Unit uWidth = Length::PIXELS, uHeight = Length::PIXELS;

        Size Inherit(const Size& parentVal) const;
        fv2 Total() const { return { width, height }; }
        void SetWidth(Length w) { width = w.value; uWidth = w.unit; }
        void SetHeight(Length h) { height = h.value; uHeight = h.unit; }

        float& operator[](Axis::E axis) { return axis == Axis::X ? width : height; }
    };

    // struct QuadDir {
    //     float values[4] = {};
    //     Length::Unit units[4] = {};
    //
    //     QuadDir() = default;
    //     QuadDir(Length x) : QuadDir(x, x, x, x) {}
    //     QuadDir(Length y, Length x) : QuadDir(y, x, y, x) {}
    //     QuadDir(Length top, Length x, Length btm) : QuadDir(top, x, btm, x) {}
    //     QuadDir(Length top, Length right, Length btm, Length left)
    //         : values { *top, *right, *btm, *left }, units { top.unit, right.unit, btm.unit, left.unit } {}
    //
    //     Length Get(Direction dir)     const { return { values[dir], units[dir] }; }
    //     float  GetVal(Direction dir)  const { return values[dir]; }
    //     Length::Unit GetUnit(Direction dir) const { return units[dir]; }
    //     Length operator[](Direction dir) const { return Get(dir); }
    //
    //     void Set(Direction dir, Length len) {
    //         values[dir] = len.value;
    //         units[dir] = len.unit;
    //     }
    //
    //     QuadDir Inherit(const QuadDir& parentVal) const;
    //     float X() const { return GetVal(RIGHT) + GetVal(LEFT); }
    //     float Y() const { return GetVal(TOP)   + GetVal(BTM); }
    //     float SizeAlong(Axis::E ax) const { return ax == Axis::X ? X() : Y(); }
    //     fv2 TotalSize() const { return { X(), Y() }; }
    //     fv2 TopLeft()   const { return { GetVal(LEFT), GetVal(TOP) }; }
    //
    //     void AssumeIsFixed() const;
    //     void AssumeIsFixedOrAuto() const;
    // };

    struct ElLayout {
        Size size = { 0, 0, Length::AUTO, Length::AUTO };
        Padding padding;
        Margin margin;
        Length gapSize = 0; // not inherited
        Axis::E layoutDir = Axis::INHERIT;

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

        fv2 InnerSize() const { return size.Total() - padding.Total(); }
        fv2 OuterSize() const { return size.Total() + margin.Total(); }

        ElLayout InheritFrom(const ElLayout& inheritLayout) const;
        void Resolve(const ElLayout& outerLayout);
    };
} // Carpet