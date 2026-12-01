#pragma once
#include "../Common.h"
#include "ElParsing.h"
#include "Utils/HashMap.h"

namespace Carpet {
    class El;

    // a description of an 'el' subclass
    struct ElMeta {
        struct Field {
            // this is technically duplicating info but whatever
            String name;
            FnPtr<bool, El*, Str> setter;
            bool affectsLayout;
        };
        String clsName;
        HashMap<String, Field> fields = {};
        FnPtr<Box<El>> constructor = nullptr;
        OptRef<const ElMeta> derivedClass = nullptr;

        template <class T, class Base>
        static ElMeta NewClass(Str clsName, const ElMeta* address) {
            ElMeta meta = { .clsName = clsName, .constructor = [] () -> Box<El> { return Box<T>::Build(); } };
            if constexpr (!SameAs<Base, void>) {
                meta.derivedClass = Base::META;
            }
            RegisterClass(*address);
            return meta;
        }

        static HashMap<String, Ref<const ElMeta>> Classes;
        static void RegisterClass(const ElMeta& classMeta);

        Box<El> CreateInstance() const;

        void AddField(Str name, FnPtr<bool, El*, Str> setter, bool affectsLayout = false);

#define META_FSET(EXPR, PARSER, ...) [] (El* el, Str val) { \
    Self* subEl = dynamic_cast<Self*>(el); if (!subEl) return false; \
    ElParsing::Context ctx = { val }; \
    Option value = ctx.PARSER(__VA_ARGS__); if (!value || !ctx.End()) return false; \
    subEl->EXPR(value.Unwrap()); \
    return true; \
}
    };
} // Carpet