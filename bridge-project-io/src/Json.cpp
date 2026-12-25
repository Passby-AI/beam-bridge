#include "Json.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace Bridge
{
    namespace Json
    {
        namespace
        {
            Value nullValue;

            class Parser
            {
            public:
                Parser(const std::string& text, std::string& error)
                    : s_(text), error_(error) {}

                Value parse()
                {
                    skipWs();
                    Value v = parseValue(0);
                    if (error_.empty())
                    {
                        skipWs();
                        if (i_ != s_.size())
                            fail("unexpected trailing content");
                    }
                    return error_.empty() ? v : Value();
                }

            private:
                const std::string& s_;
                std::string& error_;
                std::size_t i_ = 0;

                void fail(const std::string& msg)
                {
                    if (!error_.empty()) return;
                    std::size_t line = 1, col = 1;
                    for (std::size_t k = 0; k < i_ && k < s_.size(); ++k)
                    {
                        if (s_[k] == '\n') { ++line; col = 1; }
                        else ++col;
                    }
                    error_ = "line " + std::to_string(line) + " column " +
                             std::to_string(col) + ": " + msg;
                }

                void skipWs()
                {
                    while (i_ < s_.size() &&
                           (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r'))
                        ++i_;
                }

                bool consumeLiteral(const char* lit)
                {
                    const std::size_t n = std::strlen(lit);
                    if (s_.compare(i_, n, lit) != 0) return false;
                    i_ += n;
                    return true;
                }

                static void appendUtf8(std::string& out, unsigned int cp)
                {
                    if (cp <= 0x7F)
                        out.push_back(static_cast<char>(cp));
                    else if (cp <= 0x7FF)
                    {
                        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                    }
                    else if (cp <= 0xFFFF)
                    {
                        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                    }
                    else
                    {
                        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
                        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                    }
                }

                bool parseHex4(unsigned int& cp)
                {
                    if (i_ + 4 > s_.size()) return false;
                    cp = 0;
                    for (int k = 0; k < 4; ++k)
                    {
                        char c = s_[i_++];
                        cp <<= 4;
                        if (c >= '0' && c <= '9') cp |= static_cast<unsigned int>(c - '0');
                        else if (c >= 'a' && c <= 'f') cp |= static_cast<unsigned int>(c - 'a' + 10);
                        else if (c >= 'A' && c <= 'F') cp |= static_cast<unsigned int>(c - 'A' + 10);
                        else return false;
                    }
                    return true;
                }

                std::string parseString()
                {
                    std::string out;
                    if (i_ >= s_.size() || s_[i_] != '"') { fail("expected '\"'"); return out; }
                    ++i_;
                    while (i_ < s_.size())
                    {
                        unsigned char c = static_cast<unsigned char>(s_[i_++]);
                        if (c == '"') return out;
                        if (c < 0x20) { fail("unescaped control character in string"); return out; }
                        if (c != '\\') { out.push_back(static_cast<char>(c)); continue; }
                        if (i_ >= s_.size()) { fail("unterminated escape"); return out; }
                        char e = s_[i_++];
                        switch (e)
                        {
                        case '"': out.push_back('"'); break;
                        case '\\': out.push_back('\\'); break;
                        case '/': out.push_back('/'); break;
                        case 'b': out.push_back('\b'); break;
                        case 'f': out.push_back('\f'); break;
                        case 'n': out.push_back('\n'); break;
                        case 'r': out.push_back('\r'); break;
                        case 't': out.push_back('\t'); break;
                        case 'u':
                        {
                            unsigned int cp = 0;
                            if (!parseHex4(cp)) { fail("invalid \\u escape"); return out; }
                            if (cp >= 0xD800 && cp <= 0xDBFF)
                            {
                                if (i_ + 2 > s_.size() || s_[i_] != '\\' || s_[i_ + 1] != 'u')
                                {
                                    fail("missing low surrogate");
                                    return out;
                                }
                                i_ += 2;
                                unsigned int low = 0;
                                if (!parseHex4(low) || low < 0xDC00 || low > 0xDFFF)
                                {
                                    fail("invalid low surrogate");
                                    return out;
                                }
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                            }
                            else if (cp >= 0xDC00 && cp <= 0xDFFF)
                            {
                                fail("unexpected low surrogate");
                                return out;
                            }
                            appendUtf8(out, cp);
                            break;
                        }
                        default:
                            fail("invalid escape character");
                            return out;
                        }
                    }
                    fail("unterminated string");
                    return out;
                }

                Value parseNumber()
                {
                    const std::size_t start = i_;
                    if (i_ < s_.size() && s_[i_] == '-') ++i_;
                    if (i_ >= s_.size()) { fail("invalid number"); return Value(); }
                    if (s_[i_] == '0')
                    {
                        ++i_;
                        if (i_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[i_])))
                        { fail("leading zeros are not allowed"); return Value(); }
                    }
                    else if (s_[i_] >= '1' && s_[i_] <= '9')
                    {
                        while (i_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[i_]))) ++i_;
                    }
                    else { fail("invalid number"); return Value(); }

                    if (i_ < s_.size() && s_[i_] == '.')
                    {
                        ++i_;
                        if (i_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[i_])))
                        { fail("expected digit after '.'"); return Value(); }
                        while (i_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[i_]))) ++i_;
                    }
                    if (i_ < s_.size() && (s_[i_] == 'e' || s_[i_] == 'E'))
                    {
                        ++i_;
                        if (i_ < s_.size() && (s_[i_] == '+' || s_[i_] == '-')) ++i_;
                        if (i_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[i_])))
                        { fail("expected digit in exponent"); return Value(); }
                        while (i_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[i_]))) ++i_;
                    }

                    const std::string token = s_.substr(start, i_ - start);
                    char* end = nullptr;
                    const double v = std::strtod(token.c_str(), &end);
                    if (end != token.c_str() + token.size() || !std::isfinite(v))
                    { fail("non-finite or invalid number"); return Value(); }
                    return Value::makeNumber(v);
                }

                Value parseValue(int depth)
                {
                    if (depth > 128) { fail("maximum nesting depth exceeded"); return Value(); }
                    skipWs();
                    if (i_ >= s_.size()) { fail("unexpected end of input"); return Value(); }
                    switch (s_[i_])
                    {
                    case '{':
                    {
                        ++i_;
                        Value obj = Value::makeObject();
                        skipWs();
                        if (i_ < s_.size() && s_[i_] == '}') { ++i_; return obj; }
                        while (true)
                        {
                            skipWs();
                            std::string key = parseString();
                            if (!error_.empty()) return Value();
                            skipWs();
                            if (i_ >= s_.size() || s_[i_] != ':') { fail("expected ':'"); return Value(); }
                            ++i_;
                            Value val = parseValue(depth + 1);
                            if (!error_.empty()) return Value();
                            obj.set(key, val);
                            skipWs();
                            if (i_ >= s_.size()) { fail("unterminated object"); return Value(); }
                            if (s_[i_] == '}') { ++i_; return obj; }
                            if (s_[i_] != ',') { fail("expected ',' or '}'"); return Value(); }
                            ++i_;
                        }
                    }
                    case '[':
                    {
                        ++i_;
                        Value arr = Value::makeArray();
                        skipWs();
                        if (i_ < s_.size() && s_[i_] == ']') { ++i_; return arr; }
                        while (true)
                        {
                            Value val = parseValue(depth + 1);
                            if (!error_.empty()) return Value();
                            arr.push_back(val);
                            skipWs();
                            if (i_ >= s_.size()) { fail("unterminated array"); return Value(); }
                            if (s_[i_] == ']') { ++i_; return arr; }
                            if (s_[i_] != ',') { fail("expected ',' or ']'"); return Value(); }
                            ++i_;
                        }
                    }
                    case '"':
                        return Value::makeString(parseString());
                    case 't':
                        if (consumeLiteral("true")) return Value::makeBool(true);
                        fail("invalid literal");
                        return Value();
                    case 'f':
                        if (consumeLiteral("false")) return Value::makeBool(false);
                        fail("invalid literal");
                        return Value();
                    case 'n':
                        if (consumeLiteral("null")) return Value();
                        fail("invalid literal");
                        return Value();
                    default:
                        if (s_[i_] == '-' || std::isdigit(static_cast<unsigned char>(s_[i_])))
                            return parseNumber();
                        fail("unexpected character");
                        return Value();
                    }
                }
            };

            void writeString(std::string& out, const std::string& s)
            {
                out.push_back('"');
                for (unsigned char c : s)
                {
                    switch (c)
                    {
                    case '"': out += "\\\""; break;
                    case '\\': out += "\\\\"; break;
                    case '\b': out += "\\b"; break;
                    case '\f': out += "\\f"; break;
                    case '\n': out += "\\n"; break;
                    case '\r': out += "\\r"; break;
                    case '\t': out += "\\t"; break;
                    default:
                        if (c < 0x20)
                        {
                            char buf[8];
                            std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                            out += buf;
                        }
                        else out.push_back(static_cast<char>(c));
                    }
                }
                out.push_back('"');
            }

            void writeIndent(std::string& out, int indent, int level)
            {
                if (indent > 0) out.append(static_cast<std::size_t>(indent * level), ' ');
            }

            void writeValue(std::string& out, const Value& v, int indent, int level)
            {
                switch (v.type())
                {
                case Type::Null: out += "null"; break;
                case Type::Bool: out += v.asBool() ? "true" : "false"; break;
                case Type::Number: out += formatNumber(v.asDouble()); break;
                case Type::String: writeString(out, v.asString()); break;
                case Type::Array:
                {
                    const auto& items = v.asArray();
                    if (items.empty()) { out += "[]"; break; }
                    out += '[';
                    for (std::size_t k = 0; k < items.size(); ++k)
                    {
                        if (indent > 0) out += '\n';
                        writeIndent(out, indent, level + 1);
                        writeValue(out, items[k], indent, level + 1);
                        if (k + 1 < items.size()) out += ',';
                    }
                    if (indent > 0) { out += '\n'; writeIndent(out, indent, level); }
                    out += ']';
                    break;
                }
                case Type::Object:
                {
                    const auto& items = v.asObject();
                    if (items.empty()) { out += "{}"; break; }
                    out += '{';
                    bool first = true;
                    for (const auto& kv : items)
                    {
                        if (!first) out += ',';
                        first = false;
                        if (indent > 0) out += '\n';
                        writeIndent(out, indent, level + 1);
                        writeString(out, kv.first);
                        out += ':';
                        if (indent > 0) out += ' ';
                        writeValue(out, kv.second, indent, level + 1);
                    }
                    if (indent > 0) { out += '\n'; writeIndent(out, indent, level); }
                    out += '}';
                    break;
                }
                }
            }
        }

        Value Value::makeNull() { return Value(); }
        Value Value::makeBool(bool v) { Value x; x.type_ = Type::Bool; x.bool_ = v; return x; }
        Value Value::makeNumber(double v) { Value x; x.type_ = Type::Number; x.number_ = v; return x; }
        Value Value::makeString(const std::string& v) { Value x; x.type_ = Type::String; x.string_ = v; return x; }
        Value Value::makeArray() { Value x; x.type_ = Type::Array; return x; }
        Value Value::makeObject() { Value x; x.type_ = Type::Object; return x; }

        Value Value::parse(const std::string& text, std::string& error)
        {
            error.clear();
            if (!isValidUtf8(text)) { error = "input is not valid UTF-8"; return Value(); }
            Parser p(text, error);
            return p.parse();
        }

        std::string Value::dump(int indent) const
        {
            std::string out;
            writeValue(out, *this, indent < 0 ? 0 : indent, 0);
            return out;
        }

        bool Value::asBool(bool fallback) const
        { return type_ == Type::Bool ? bool_ : fallback; }

        double Value::asDouble(double fallback) const
        { return type_ == Type::Number ? number_ : fallback; }

        const std::string& Value::asString() const
        { return type_ == Type::String ? string_ : nullValue.string_; }

        const Value::Array& Value::asArray() const
        { return type_ == Type::Array ? array_ : nullValue.array_; }

        const Value::Object& Value::asObject() const
        { return type_ == Type::Object ? object_ : nullValue.object_; }

        Value::Object& Value::asObject()
        { return object_; }

        bool Value::has(const std::string& key) const
        { return type_ == Type::Object && object_.find(key) != object_.end(); }

        const Value* Value::find(const std::string& key) const
        {
            if (type_ != Type::Object) return nullptr;
            auto it = object_.find(key);
            return it == object_.end() ? nullptr : &it->second;
        }

        void Value::set(const std::string& key, Value value)
        {
            if (type_ != Type::Object) { type_ = Type::Object; object_.clear(); }
            object_[key] = std::move(value);
        }

        void Value::push_back(Value value)
        {
            if (type_ != Type::Array) { type_ = Type::Array; array_.clear(); }
            array_.push_back(std::move(value));
        }

        bool isValidUtf8(const std::string& text)
        {
            const std::size_t n = text.size();
            std::size_t i = 0;
            while (i < n)
            {
                unsigned char c = static_cast<unsigned char>(text[i]);
                if (c <= 0x7F) { ++i; continue; }
                std::size_t extra = 0;
                unsigned int cp = 0;
                if (c >= 0xC2 && c <= 0xDF) { extra = 1; cp = c & 0x1F; }
                else if (c >= 0xE0 && c <= 0xEF) { extra = 2; cp = c & 0x0F; }
                else if (c >= 0xF0 && c <= 0xF4) { extra = 3; cp = c & 0x07; }
                else return false;
                if (i + extra >= n) return false;
                for (std::size_t k = 1; k <= extra; ++k)
                {
                    unsigned char cc = static_cast<unsigned char>(text[i + k]);
                    if ((cc & 0xC0) != 0x80) return false;
                    cp = (cp << 6) | (cc & 0x3F);
                }
                if (extra == 1 && cp < 0x80) return false;
                if (extra == 2 && (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))) return false;
                if (extra == 3 && (cp < 0x10000 || cp > 0x10FFFF)) return false;
                i += extra + 1;
            }
            return true;
        }

        std::string formatNumber(double v)
        {
            if (!std::isfinite(v)) return "null";
            // Clean decimal %g that round-trips exactly to the same double.
            // Starting at 15 avoids exponent notation for values like 10 or 400.
            for (int prec = 15; prec <= 17; ++prec)
            {
                char buf[64];
                std::snprintf(buf, sizeof(buf), "%.*g", prec, v);
                if (std::strtod(buf, nullptr) == v) return std::string(buf);
            }
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%.17g", v);
            return std::string(buf);
        }
    }
}
