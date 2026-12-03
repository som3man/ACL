// SPDX-License-Identifier: MIT
// Copyright (c) 2026 som3man

module;

#include <cmath>

export module ACL.String:Conversion;

import ACL.Main;
import :Instance;

namespace ACL {
    export template <typename Type>
    struct ToString {};

    template <typename Type> requires(isInteger<Type> && isUnsigned<Type>)
    struct ToString<Type> {
        Type value;

        u8 base;
    };

    export template <typename Type> requires(isInteger<Type> && isUnsigned<Type>)
    constexpr String& operator <<(String& string, ToString<Type> toString) {
        if (!toString.value)
            return string << '0';

        if (toString.base < 2)
            toString.base = 2;
        else if (toString.base > 16)
            toString.base = 16;

        constexpr char syms[] = "0123456789ABCDEF";

        char rstr[32] = {};

        char* i = rstr;

        while (toString.value && i < rstr + 32) {
            *i = syms[toString.value % toString.base];

            toString.value /= 10;

            i += 1;
        }

        while (i != rstr) {
            i -= 1;

            string.EmplaceBack(*i);
        }

        return string;
    }

    export template <typename Type> requires(isInteger<Type>)
    constexpr String& operator <<(String& string, Type number) {
        if constexpr (isUnsigned<Type>)
            return string << ToString<Type>(number, 10);
        else {
            if (number < 0) {
                number = -number;

                string << '-';
            }

            return string << static_cast<u64>(number);
        }
    }

    template <typename Type> requires(isFloat<Type>)
    struct ToString<Type> {
        Type value;

        u8 precision;

        char separator;
    };

    export template <typename Type> requires(isFloat<Type>)
    constexpr String& operator <<(String& string, ToString<Type> toString) {
        if (std::isnan(toString.value))
            return string << "nan";

        if (std::isinf(toString.value)) {
            if (toString.value < 0.0)
                string << '-';

            return string << "infinity";
        }

        if (toString.value < 0.0) {
            toString.value = -toString.value;

            string << '-';
        }

        auto whole = static_cast<u64>(toString.value);

        string << whole << toString.separator;

        if (!toString.precision)
            return string;
        else if (toString.precision == u8max)
            toString.precision -= 1;

        toString.precision += 1;
        
        auto frac = static_cast<u64>(toString.value * toString.precision);

        frac -= whole * toString.precision;

        if (frac % 10 >= 5)
            frac += 10;

        frac /= 10;

        return string << frac;
    }

    export template <typename Type> requires(isFloat<Type>)
    constexpr String& operator <<(String& string, Type number) {
        return string << ToString<Type>(number, 2, '.');
    }

    template <typename Char, typename Type>
    constexpr void ReadInteger(StrView<Char>& string, Type& number) {
        if (!string)
            return;

        number = 0;

        bool isNeg = false;

        if (*string.front() == '-') {
            if constexpr (isUnsigned<Type>)
                return;

            isNeg = true;

            string = string.viewFrom(1);
        }

        string.PopFront([&](Char symbol) -> u32 {
            if (symbol < Char('0') || symbol > Char('9'))
                return 0;

            number *= 10;

            number += symbol - Char('0');

            return 1;
        });

        if constexpr (!isUnsigned<Type>) {
            if (isNeg)
                number = -number;
        }
    }

    export template <typename Char, typename Type> requires(isInteger<Type>)
    constexpr StrView<Char> operator >>(StrView<Char> string, Type& number) {
        if (!string)
            return string;

        ReadInteger(string, number);

        if (!string || (*string.front() != 'e' && *string.front() != 'E'))
            return string;

        string.CutFront(1);

        u32 exp = 0;

        ReadInteger(string, exp);

        while (exp) {
            exp -= 1;

            number *= 10;
        }

        return string;
    }

    consteval bool StrToIntTest() {
        StrView str = "-2026";

        i32 number = 0;

        str >> number;

        if (number != -2026)
            return false;

        str = "7E4";

        str >> number;

        if (number != 70000)
            return false;

        return true;
    }

    static_assert(StrToIntTest());

    export template <typename Char, typename Type> requires(isFloat<Type>)
    constexpr StrView<Char> operator >>(StrView<Char> string, Type& number) {
        if (!string)
            return string;

        i64 whole = 0;

        ReadInteger(string, whole);

        number = whole;

        if (!string)
            return string;

        if (*string.front() == '.') {
            u64 frac = 0;

            string.CutFront(1);

            size l = string.getLength();

            ReadInteger(string, frac);

            if (l != string.getLength()) {
                size c = l - string.getLength();

                u64 e = 1;

                while (c) {
                    c -= 1;

                    e *= 10;
                }

                number += static_cast<Type>(frac) / e;
            }
        }

        if (!string || (*string.front() != 'e' && *string.front() != 'E'))
            return string;

        i64 exp = 0;

        string.CutFront(1);

        ReadInteger(string, exp);

        bool negExp = exp < 0;

        if (negExp)
            exp = -exp;

        u64 e = 1;

        while (exp) {
            exp -= 1;

            e *= 10;
        }

        if (negExp)
            number /= e;
        else
            number *= e;

        return string;
    }

    export template <typename Type>
    constexpr String& operator <<(String& string, const Range<Type>& range) {
        string << '[' << range.getLength() << "]{ ";

        if (range) {
            string << range.begin()[0];

            for (size i = 1; i < range.getLength(); i++)
                string << ", " << range.begin()[i];
        }

        return string << " }";
    }

    export template <typename Type, size capacity>
    constexpr String& operator <<(String& string, const Many<Type, capacity>& many) {
        return string << many.range();
    }

    export template <typename Type>
    constexpr String& operator <<(String& string, const Array<Type>& array) {
        return string << array.range();
    }

    export template <typename Type>
    constexpr String& operator <<(String& string, const Optional<Type>& optional) {
        if (optional)
            return string << *optional;
        else
            return string << "void";
    }

    export template <typename... Types>
    constexpr String& operator <<(String& string, const Union<Types...>& data) {
        return data.template Visit<String&>([&](const Types& value) -> String& {
            return string << value;
        }...);
    }

    export template <typename Type, typename Error>
    constexpr String& operator <<(String& string, const Result<Type, Error>& result) {
        result.Use([&](const Type& value) {
            string << value;
        }).Else([&](const Error& error) -> Result<Type, Error> {
            string << error;

            return result;
        });

        return string;
    }

    export template <typename... Types>
    constexpr String& operator <<(String& string, const PolyPtr<Types...>& polyPtr) {
        polyPtr.Visit(
            [&]() {
                string << "void";
            },
            [&](const Types& value) {
                string << value;
            }...
        );

        return string;
    }

    export template <typename Type>
    constexpr String& operator <<(String& string, const Heap<Type>& heap) {
        return string << heap.get();
    }

    export template <typename Type>
    constexpr String& operator <<(String& string, const Shared<Type>& shared) {
        return string << shared.get();
    }
}