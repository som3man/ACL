export module ACL.JSON:Parsing;

import :Object;

namespace ACL::JSON {
    export enum class ParsingError {
        NONE,
        INVALID_VALUE,
        INVALID_ARRAY,
        INVALID_SPECIAL_CHARACTER,
        INVALID_OBJECT,
        MANY_ROOTS,
        FAIL
    };

    export struct ParsingResult {
        Value root;

        ParsingError error;

        [[nodiscard]] constexpr bool isSuccess() const noexcept {
            return error == ParsingError::NONE;
        }

        [[nodiscard]] constexpr operator bool() const noexcept {
            return isSuccess();
        }
    };

    export constexpr ParsingResult Parse(StrView<> data) noexcept;

    constexpr ParsingError ReadValue(StrView<>& data, Value& value);

    constexpr ParsingError ReadArray(StrView<>& data, Array<Value>& array) {
        enum {
            SEARCH_VALUE,
            FINISH_VALUE
        } state = SEARCH_VALUE;

        ParsingError error = ParsingError::NONE;

        data.PopFront([&](char symbol) -> u32 {
            switch (state) {
            case SEARCH_VALUE:
                switch (symbol) {
                case ' ':
                case '\n':
                case '\r':
                case '\t':
                    break;
                case ']':
                    return 0;
                default:
                    error = ReadValue(data, array.EmplaceBack());
                    if (error != ParsingError::NONE)
                        return 0;
                    state = FINISH_VALUE;
                    break;
                }
                break;
            case FINISH_VALUE:
                switch (symbol) {
                case ' ':
                case '\r':
                case '\n':
                case '\t':
                    break;
                case ',':
                    state = SEARCH_VALUE;
                    break;
                case ']':
                    return 0;
                default:
                    error = ParsingError::INVALID_ARRAY;
                    return 0;
                }
                break;
            }

            return 1;
        });

        return error;
    }

    constexpr ParsingError ReadString(StrView<>& data, String& string) {
        enum {
            READ_STRING,
            READ_SPEC_CHAR
        } state = READ_STRING;

        ParsingError error = ParsingError::NONE;

        data.PopFront([&](char symbol) -> u32 {
            switch (state) {
            case READ_STRING:
                switch (symbol) {
                case '\"':
                    return 0;
                case '\\':
                    state = READ_SPEC_CHAR;
                    break;
                default:
                    string.EmplaceBack(symbol);
                    break;
                }
                break;
            case READ_SPEC_CHAR:
                switch (symbol) {
                case '\"':
                    string.EmplaceBack('\"');
                    state = READ_STRING;
                    break;
                case '/':
                    string.EmplaceBack('/');
                    state = READ_STRING;
                    break;
                case '\\':
                    string.EmplaceBack('\\');
                    state = READ_STRING;
                    break;
                case 'b':
                    string.EmplaceBack('\b');
                    state = READ_STRING;
                    break;
                case 'f':
                    string.EmplaceBack('\f');
                    state = READ_STRING;
                    break;
                case 'n':
                    string.EmplaceBack('\n');
                    state = READ_STRING;
                    break;
                case 'r':
                    string.EmplaceBack('\r');
                    state = READ_STRING;
                    break;
                case 't':
                    string.EmplaceBack('\t');
                    state = READ_STRING;
                    break;
                case 'u':
                    string.EmplaceBack('u');
                    state = READ_STRING;
                    break;
                default:
                    error = ParsingError::INVALID_SPECIAL_CHARACTER;
                    return 0;
                }
                break;
            }

            return 1;
        });

        return error;
    }

    constexpr ParsingError ReadObject(StrView<>& data, Object& object) {
        enum {
            SEARCH_FIELD_NAME,
            READ_FIELD_NAME,
            FINISH_FIELD_NAME,
            SEARCH_FIELD_VALUE,
            FINISH_FIELD_VALUE
        } state = SEARCH_FIELD_NAME;

        ParsingError error = ParsingError::NONE;

        data.PopFront([&](char symbol) -> u32 {
            switch (state) {
            case SEARCH_FIELD_NAME:
                switch (symbol) {
                case ' ':
                case '\r':
                case '\n':
                case '\t':
                    break;
                case '\"':
                    state = READ_FIELD_NAME;
                    break;
                case '}':
                    return 0;
                default:
                    error = ParsingError::INVALID_OBJECT;
                    return 0;
                }
                break;
            case READ_FIELD_NAME:
                error = ReadString(data, object.fields.EmplaceBack().name);
                if (error != ParsingError::NONE)
                    return 0;
                state = FINISH_FIELD_NAME;
                break;
            case FINISH_FIELD_NAME:
                switch (symbol) {
                case ':':
                    state = SEARCH_FIELD_VALUE;
                    break;
                case ' ':
                case '\r':
                case '\n':
                case '\t':
                    break;
                default:
                    error = ParsingError::INVALID_OBJECT;
                    return 0;
                }
                break;
            case SEARCH_FIELD_VALUE:
                switch (symbol) {
                case ' ':
                case '\r':
                case '\n':
                case '\t':
                    break;
                default:
                    error = ReadValue(data, object.fields.back()->value);
                    if (error != ParsingError::NONE)
                        return 0;
                    state = FINISH_FIELD_VALUE;
                    break;
                }
                break;
            case FINISH_FIELD_VALUE:
                switch (symbol) {
                case ' ':
                case '\r':
                case '\n':
                case '\t':
                    break;
                case '}':
                    return 0;
                case ',':
                    state = SEARCH_FIELD_NAME;
                    break;
                default:
                    error = ParsingError::INVALID_OBJECT;
                    return 0;
                }
            }

            return 1;
        });

        return error;
    }

    constexpr ParsingError ReadValue(StrView<>& data, Value& value) {
        if (!data) {
            value = Null();

            return ParsingError::NONE;
        }

        switch (*data.front()) {
        case '\"':
            data.CutFront(1);
            return ReadString(data, value.SetString());
        case '[':
            data.CutFront(1);
            return ReadArray(data, value.SetArray());
        case '{':
            data.CutFront(1);
            return ReadObject(data, value.SetObject());
        default:
            break;
        }

        if (*data.front() >= '0' && *data.front() <= '9') {
            auto r = data >> value.SetNumber(0.0);

            if (r.getLength() < data.getLength())
                data.CutFront(data.getLength() - r.getLength() - 1);

            return ParsingError::NONE;
        }

        if (data.viewTo(4) == "null") {
            value = Null();

            data.CutFront(3);

            return ParsingError::NONE;
        }

        if (data.viewTo(4) == "true") {
            value = true;

            data.CutFront(3);

            return ParsingError::NONE;
        }

        if (data.viewTo(5) == "false") {
            value = false;

            data.CutFront(4);

            return ParsingError::NONE;
        }

        return ParsingError::INVALID_VALUE;
    }

    export constexpr ParsingResult Parse(StrView<> data) noexcept {
        ParsingResult result = {};

        bool rootIsFound = false;

        try {
            data.PopFront([&](char symbol) -> u32 {
                switch (symbol) {
                default:
                    if (rootIsFound) {
                        result.error = ParsingError::MANY_ROOTS;
                        return 0;
                    }
                    rootIsFound = true;
                    result.error = ReadValue(data, result.root);
                    if (result.error != ParsingError::NONE)
                        return 0;
                case ' ':
                case '\r':
                case '\n':
                case '\t':
                    break;
                }

                return 1;
            });
        }
        catch (...) {
            result.error = ParsingError::FAIL;
        }

        return result;
    }

    consteval bool ParseTest() {
        StrView<> data = "{"
        "\"array\" : [ 0, 1, 2, 3, true ],"
        "\"string\" : \"\\tA string.\\n\","
        "\"object\": { \"data\":null }"
        "}";

        auto result = Parse(data);

        if (!result || !result.root.isObject())
            return false;

        auto& fs = result.root.getObject()->fields;

        Array<Value> array = {
            0.0, 1.0, 2.0, 3.0, true
        };

        if (fs[0]->name != "array" || !fs[0]->value.isArray())
            return false;

        if (*fs[0]->value.getArray() != array)
            return false;

        StrView<> string = "\tA string.\n";

        if (fs[1]->name != "string" || !fs[1]->value.isString())
            return false;

        if (*fs[1]->value.getString() != string)
            return false;

        if (fs[2]->name != "object" || !fs[2]->value.isObject())
            return false;

        if (fs[2]->value.getObject()->fields[0]->name != "data")
            return false;

        if (!fs[2]->value.getObject()->fields[0]->value.isNull())
            return false;

        return true;
    }

    static_assert(ParseTest());
}