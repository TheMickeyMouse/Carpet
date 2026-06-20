#include "ElLayout.h"

#include "Utils/Debug/Logger.h"

namespace Carpet {
    Length Length::Inherit(Length parentLength) const {
        switch (unit) {
            case INHERIT: return parentLength;
            // treat 'value' as a percentage/ratio
            case PERCENT: return { parentLength.value * value };
            default: return *this;
        }
    }

    float Length::Split(Length& left, Length& right, float space) {
        if (left == AUTO) {
            if (right == AUTO) {
                // split 50/50
                left = right = space / 2;
            } else {
                left = space - *right;
            }
            return 0;
        } else {
            if (right == AUTO) {
                right = space - *left;
                return 0;
            }
            return space - *left - *right;
        }
    }

    QuadDir QuadDir::Inherit(const QuadDir& parentVal) const {
        return {
            Get(TOP)  .Inherit(parentVal.Get(TOP)),
            Get(RIGHT).Inherit(parentVal.Get(RIGHT)),
            Get(BTM)  .Inherit(parentVal.Get(BTM)),
            Get(LEFT) .Inherit(parentVal.Get(LEFT)),
        };
    }

    void QuadDir::AssumeIsFixed() const {
        for (int i = 0; i < 4; ++i) {
            Debug::Assert(units[i] == Length::PIXELS,
                ".{} value is not resolved! (has units of '{}')", DIRECTION_NAMES[i], Length::UNIT_NAMES[units[i]]);
        }
    }

    void QuadDir::AssumeIsFixedOrAuto() const {
        for (int i = 0; i < 4; ++i) {
            Debug::Assert((units[i] == Length::PIXELS || units[i] == Length::AUTO),
                ".{} value is not resolved! (has units of '{}')", DIRECTION_NAMES[i], Length::UNIT_NAMES[units[i]]);
        }
    }

    ElLayout ElLayout::InheritFrom(const ElLayout& inheritLayout) const {
        // kills % and INHERIT values
        return {
            .width   = width.Inherit(inheritLayout.width),
            .height  = height.Inherit(inheritLayout.height),
            .padding = padding.Inherit(inheritLayout.padding),
            .margin  = margin.Inherit(inheritLayout.margin),
            .gapSize = gapSize,
            .layoutDir = LayoutDirection::Inherit(layoutDir, inheritLayout.layoutDir),
        };
    }

    void ElLayout::Resolve(const ElLayout& outerLayout) {
        // padding should only be in fixed pixels,
        // margin should be fixed pixels OR auto
        outerLayout.padding.AssumeIsFixed();
        outerLayout.margin.AssumeIsFixedOrAuto();

        // RULES:
        // margin-left + width + margin-right = parent-inner-width
        // if AUTO competes with AUTO, the one with higher priority is set to expand, while the other 0.
        // priority: width-fixed > margin-fixed > width-auto > margin-auto

        // x-direction
        float remWidth = outerLayout.InnerWidth();
        if (width == Length::AUTO) {
            // width takes over, so width = rem-width - margins
            // if margins == AUTO, then replace with 0 (margins low priority)
            margin.units[LEFT] = Length::PIXELS;
            margin.units[RIGHT] = Length::PIXELS;
            width = remWidth - margin.X();
        } else {
            // margin-left + margin-right = rem-width - width
            // margins try to gobble up remaining space if its AUTO
            remWidth -= *width;
            Length marginLeft = margin[LEFT], marginRight = margin[RIGHT];
            Length::Split(marginLeft, marginRight, remWidth);
            margin.Set(LEFT, marginLeft);            
            margin.Set(RIGHT, marginRight);            
        }

        // same process for y-direction
        float remHeight = outerLayout.InnerHeight();
        if (height == Length::AUTO) {
            margin.units[TOP] = Length::PIXELS;
            margin.units[BTM] = Length::PIXELS;
            height = remHeight - margin.Y();
        } else {
            remHeight -= *height;
            Length marginTop = margin[TOP], marginBtm = margin[BTM];
            Length::Split(marginTop, marginBtm, remHeight);
            margin.Set(TOP, marginTop);
            margin.Set(BTM, marginBtm);
        }
    }
} // Carpet