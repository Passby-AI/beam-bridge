// Minimal RFC 8259 JSON value / parser / serializer in C++17 standard library only.
// Owned by integration (Ding Jianjie). Keeps BridgeProjectIO free of Qt and
// third-party JSON dependencies while matching Qt JSON's data model.
#ifndef BRIDGE_PROJECT_IO_JSON_H
#define BRIDGE_PROJECT_IO_JSON_H

#include <map>
#include <string>
#include <vector>

namespace Bridge
{
    namespace Json
    {
        enum class Type { Null, Bool, Number, String, Array, Object };

        class Value
        {
        public:
            using Array = std::vector<Value>;
            using Object = std::map<std::string, Value>;  // sorted keys -> deterministic output

            Value() = default;
            static Value makeNull();
            static Value makeBool(bool v);
            static Value makeNumber(double v);
            static Value makeString(const std::string& v);
            static Value makeArray();
            static Value makeObject();

            // Strict UTF-8 RFC 8259 parse; on failure returns Null and fills error.
            static Value parse(const std::string& text, std::string& error);

            // Compact JSON when indent < 0, otherwise pretty-print with `indent` spaces.
            std::string dump(int indent = -1) const;

            Type type() const { return type_; }
            bool isNull() const { return type_ == Type::Null; }
            bool isBool() const { return type_ == Type::Bool; }
            bool isNumber() const { return type_ == Type::Number; }
            bool isString() const { return type_ == Type::String; }
            bool isArray() const { return type_ == Type::Array; }
            bool isObject() const { return type_ == Type::Object; }

            bool asBool(bool fallback = false) const;
            double asDouble(double fallback = 0.0) const;
            const std::string& asString() const;
            const Array& asArray() const;
            const Object& asObject() const;
            Object& asObject();

            bool has(const std::string& key) const;
            const Value* find(const std::string& key) const;
            void set(const std::string& key, Value value);
            void push_back(Value value);

        private:
            Type type_ = Type::Null;
            bool bool_ = false;
            double number_ = 0.0;
            std::string string_;
            Array array_;
            Object object_;
        };

        // Rejects invalid byte sequences, overlong forms, surrogates and > U+10FFFF.
        bool isValidUtf8(const std::string& text);

        // Shortest %g text that round-trips to the same finite double.
        std::string formatNumber(double v);
    }
}
#endif
