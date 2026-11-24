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

    Size Size::Inherit(const Size& parentVal) const {
        return {
            .width  = uWidth  == Length::INHERIT ? parentVal.width : width,
            .height = uHeight == Length::INHERIT ? parentVal.height : height,
            .uWidth  = uWidth  == Length::INHERIT ? parentVal.uWidth : uWidth,
            .uHeight = uHeight == Length::INHERIT ? parentVal.uHeight : uHeight,
        };
    }

    ElLayout ElLayout::InheritFrom(const ElLayout& inheritLayout) const {
        // kills % and INHERIT values
        return {
            .size   = size.Inherit(inheritLayout.size),
            .padding = padding,
            .margin  = margin,
            .gapSize = gapSize,
            .layoutDir = Axis::Inherit(layoutDir, inheritLayout.layoutDir),
        };
    }

    void ElLayout::Resolve(const ElLayout& outerLayout) {
        // RULES:
        // margin-left + width + margin-right = parent-inner-width
        // if AUTO competes with AUTO, the one with higher priority is set to expand, while the other 0.
        // priority: width-fixed > margin-fixed > width-auto > margin-auto

        auto [remWidth, remHeight] = outerLayout.size.Total() - outerLayout.padding.Total();
        // x-direction
        if (size.uWidth == Length::AUTO) {
            // width takes over, so width = rem-width - margins
            // if margins == AUTO, then replace with 0 (margins low priority)
            margin.isAutoX = false;
            size.width = remWidth - margin.values[LEFT] - margin.values[RIGHT];
        } else {
            // margin-left + margin-right = rem-width - width
            // margins try to gobble up remaining space if its AUTO
            remWidth -= size.width;
            if (margin.isAutoX) {
                margin.values[LEFT] = margin.values[RIGHT] = remWidth / 2.0f;
            }
        }

        // same process for y-direction
        if (size.uHeight == Length::AUTO) {
            size.height = remHeight - margin.values[TOP] - margin.values[BTM];
        } else {
            remHeight -= size.height;
            if (margin.isAutoY) {
                margin.values[TOP] = margin.values[RIGHT] = remHeight / 2.0f;
            }
        }
        // nothing should be AUTO after this
        margin.isAutoX = false;
        margin.isAutoY = false;
    }
} // Carpet