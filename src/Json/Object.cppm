export module ACL.JSON:Object;

import ACL.Main;
import ACL.String;

namespace ACL {
    namespace JSON {}
}

namespace ACL::JSON {
    export struct Null {};

    export class Value;

    export struct Object {
        struct Field;

        Array<Field> fields;

        constexpr Object() noexcept;

        constexpr Object(const Object& other) noexcept;

        constexpr Object(Object&& other) noexcept;

        constexpr ~Object() noexcept;

        constexpr Object& operator =(const Object& other) noexcept;

        constexpr Object& operator =(Object&& other) noexcept;

        [[nodiscard]] constexpr bool isEmpty() const noexcept {
            return fields.isVoid();
        }

        [[nodiscard]] constexpr operator bool() const noexcept {
            return fields;
        }

        [[nodiscard]] constexpr Optional<Field&> GetField(const StrView<>& name) noexcept;

        [[nodiscard]] constexpr Optional<const Field&> GetField(const StrView<>& name) const noexcept;

        [[nodiscard]] constexpr bool operator ==(const Object& other) const noexcept;

        [[nodiscard]] constexpr bool operator !=(const Object& other) const noexcept;
    };

    export class Value {
        using Data = Union<Null, bool, double, String, Object, Array<Value>>;

        Data data = Null();

    public:
        constexpr Value() noexcept {};

        constexpr Value(Null) noexcept {};

        constexpr Value(bool value) noexcept : data(value) {};

        constexpr Value(double value) noexcept : data(value) {};

        constexpr Value(const String& string) noexcept : data(String(string)) {};

        constexpr Value(String&& string) noexcept : data(String(Move(string))) {};

        constexpr Value(const Object& object) noexcept : data(Object(object)) {};

        constexpr Value(Object&& object) noexcept : data(Object(Move(object))) {};

        constexpr Value(const Array<Value>& other) noexcept;

        constexpr Value(Array<Value>&& other) noexcept;

        constexpr Value(const Value& other) noexcept;

        constexpr Value(Value&& other) noexcept;

        constexpr ~Value() noexcept;

        constexpr Value& operator =(const Value& other) noexcept;

        constexpr Value& operator =(Value&& other) noexcept;

        template <typename Type, typename... Args>
        constexpr Type& Set(Args&&... args) noexcept {
            return data.template Set<Type>(Forward<Args>(args)...);
        }

        constexpr void SetNull() noexcept {
            Set<Null>();
        }

        constexpr bool& SetBool(bool value = false) noexcept {
            return Set<bool>(value);
        }

        constexpr double& SetNumber(double value = 0.0) noexcept {
            return Set<double>(value);
        }

        template <typename... Args>
        constexpr String& SetString(Args&&... args) noexcept {
            return Set<String>(Forward<Args>(args)...);
        }

        template <typename... Args>
        constexpr Object& SetObject(Args&&... args) noexcept {
            return Set<Object>(Forward<Args>(args)...);
        }

        template <typename... Args>
        constexpr Array<Value>& SetArray(Args&&... args) noexcept {
            return Set<Array<Value>>(Forward<Args>(args)...);
        }

        template <typename Type>
        [[nodiscard]] constexpr bool is() const noexcept {
            return data.template is<Type>();
        }

        [[nodiscard]] constexpr bool isNull() const noexcept {
            return is<Null>();
        }

        [[nodiscard]] constexpr bool isBool() const noexcept {
            return is<bool>();
        }

        [[nodiscard]] constexpr bool isNumber() const noexcept {
            return is<double>();
        }

        [[nodiscard]] constexpr bool isString() const noexcept {
            return is<String>();
        }

        [[nodiscard]] constexpr bool isObject() const noexcept {
            return is<Object>();
        }

        [[nodiscard]] constexpr bool isArray() const noexcept {
            return is<Array<Value>>();
        }

        template <typename Type>
        [[nodiscard]] constexpr Optional<Type&> get() noexcept {
            return data.template get<Type>();
        }

        template <typename Type>
        [[nodiscard]] constexpr Optional<const Type&> get() const noexcept {
            return data.template get<Type>();
        }

        [[nodiscard]] constexpr Optional<bool&> getBool() noexcept {
            return get<bool>();
        }

        [[nodiscard]] constexpr Optional<const bool&> getBool() const noexcept {
            return get<bool>();
        }

        [[nodiscard]] constexpr Optional<double&> getNumber() noexcept {
            return get<double>();
        }

        [[nodiscard]] constexpr Optional<const double&> getNumber() const noexcept {
            return get<double>();
        }

        [[nodiscard]] constexpr Optional<String&> getString() noexcept {
            return get<String>();
        }

        [[nodiscard]] constexpr Optional<const String&> getString() const noexcept {
            return get<String>();
        }

        [[nodiscard]] constexpr Optional<Object&> getObject() noexcept {
            return get<Object>();
        }

        [[nodiscard]] constexpr Optional<const Object&> getObject() const noexcept {
            return get<Object>();
        }

        [[nodiscard]] constexpr Optional<Array<Value>&> getArray() noexcept {
            return get<Array<Value>>();
        }

        [[nodiscard]] constexpr Optional<const Array<Value>&> getArray() const noexcept {
            return get<Array<Value>>();
        }

        template <typename Return = void, typename... Funcs>
        constexpr Return Visit(auto&& forNull, Funcs&&... other) {
            return data.template Visit<Return>(
                [&](Null) {
                    return forNull();
                },
                Forward<Funcs>(other)...
            );
        }

        template <typename Return = void, typename... Funcs>
        constexpr Return Visit(auto&& forNull, Funcs&&... other) const {
            return data.template Visit<Return>(
                [&](Null) -> Return {
                    return forNull();
                },
                Forward<Funcs>(other)...
            );
        }

        [[nodiscard]] constexpr bool operator ==(const Value& other) const noexcept;

        [[nodiscard]] constexpr bool operator !=(const Value& other) const noexcept {
            return !(*this == other);
        }
    };

    struct Object::Field {
        String name = {};

        Value value = {};

        constexpr Field() noexcept {};

        constexpr Field(String&& name, Value&& value) noexcept : name(Move(name)), value(Move(value)) {};

        constexpr Field(const Field& other) noexcept : name(other.name), value(other.value) {};

        constexpr Field(Field&& other) noexcept : name(Move(other.name)), value(Move(other.value)) {};

        constexpr ~Field() noexcept {};

        constexpr Field& operator =(const Field& other) noexcept {
            name = other.name;

            value = other.value;

            return *this;
        }

        constexpr Field& operator =(Field&& other) noexcept {
            name = Move(other.name);

            value = Move(other.value);

            return *this;
        }

        [[nodiscard]] constexpr bool operator ==(const Field& other) const noexcept {
            return value == other.value;
        }

        [[nodiscard]] constexpr bool operator !=(const Field& other) const noexcept {
            return value != other.value;
        }
    };

    constexpr Object::Object() noexcept : fields() {};

    constexpr Object::Object(const Object& other) noexcept : fields(other.fields) {};

    constexpr Object::Object(Object&& other) noexcept : fields(Move(other.fields)) {};

    constexpr Object::~Object() noexcept {};

    constexpr Object& Object::operator =(const Object& other) noexcept {
        fields = other.fields;

        return *this;
    }

    constexpr Object& Object::operator =(Object&& other) noexcept {
        fields = Move(other.fields);

        return *this;
    }

    constexpr Optional<Object::Field&> Object::GetField(const StrView<>& name) noexcept {
        for (auto& f : fields)
            if (f.name == name)
                return f;

        return {};
    }

    constexpr Optional<const Object::Field&> Object::GetField(const StrView<>& name) const noexcept {
        for (auto& f : fields)
            if (f.name == name)
                return f;

        return {};
    }

    constexpr bool Object::operator ==(const Object& other) const noexcept {
        return fields == other.fields;
    }

    constexpr bool Object::operator !=(const Object& other) const noexcept {
        return fields != other.fields;
    }

    constexpr Value::Value(const Array<Value>& other) noexcept : data(Array<Value>(other)) {}; 

    constexpr Value::Value(Array<Value>&& other) noexcept : data(Array<Value>(Move(other))) {};

    constexpr Value::Value(const Value& other) noexcept : data(other.data) {};

    constexpr Value::Value(Value&& other) noexcept : data(Move(other.data)) {};

    constexpr Value::~Value() noexcept {};

    constexpr Value& Value::operator =(const Value& other) noexcept {
        data = other.data;

        return *this;
    }

    constexpr Value& Value::operator =(Value&& other) noexcept {
        data = Move(other.data);

        return *this;
    }

    constexpr bool Value::operator ==(const Value& other) const noexcept {
        return Visit<bool>(
            [&]() -> bool {
                return other.isNull();
            },
            [&](bool value) -> bool {
                if (!other.isBool())
                    return false;

                return value == *other.getBool();
            },  
            [&](double value) -> bool {
                if (!other.isNumber())
                    return false;

                return value == *other.getNumber();
            },
            [&](const String& string) -> bool {
                if (!other.isString())
                    return false;

                return string == *other.getString();
            },
            [&](const Object& object) -> bool {
                if (!other.isObject())
                    return false;

                return object == *other.getObject();
            },
            [&](const Array<Value>& array) -> bool {
                if (!other.isArray())
                    return false;

                return array == *other.getArray();
            }
        );
    }
}