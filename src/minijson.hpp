// Leitor de JSON mínimo (objetos, listas, textos, números, true/false/null) para os .json de zumbis.
#pragma once
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

struct JVal {
    enum Type { Null, Num, Str, Arr, Obj, Bool } type = Null;
    double num = 0;
    std::string str;
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;

    const JVal* Get(const char* k) const {
        for (const auto& kv : obj)
            if (kv.first == k) return &kv.second;
        return nullptr;
    }
    double Num_(const char* k, double d = 0) const {
        const JVal* v = Get(k);
        return v && v->type == Num ? v->num : d;
    }
    std::string Str_(const char* k) const {
        const JVal* v = Get(k);
        return v && v->type == Str ? v->str : std::string();
    }
};

class JsonParser {
public:
    static bool Parse(const std::string& s, JVal& out) {
        JsonParser p(s);
        p.Ws();
        return p.Value(out);
    }

private:
    explicit JsonParser(const std::string& s) : s_(s) {}
    const std::string& s_;
    size_t i_ = 0;
    void Ws() {
        while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\n' || s_[i_] == '\r' || s_[i_] == '\t')) i_++;
    }
    bool Str(std::string& o) {
        if (i_ >= s_.size() || s_[i_] != '"') return false;
        i_++;
        while (i_ < s_.size() && s_[i_] != '"') {
            if (s_[i_] == '\\' && i_ + 1 < s_.size()) {
                i_++;
                char c = s_[i_];
                o += (c == 'n') ? '\n' : (c == 't') ? '\t' : c;  // \uXXXX não é usado nestes arquivos
            } else o += s_[i_];
            i_++;
        }
        i_++;
        return true;
    }
    bool Value(JVal& v) {
        Ws();
        if (i_ >= s_.size()) return false;
        char c = s_[i_];
        if (c == '{') {
            v.type = JVal::Obj;
            i_++;
            Ws();
            if (s_[i_] == '}') { i_++; return true; }
            for (;;) {
                Ws();
                std::string k;
                if (!Str(k)) return false;
                Ws();
                if (s_[i_++] != ':') return false;
                JVal x;
                if (!Value(x)) return false;
                v.obj.emplace_back(std::move(k), std::move(x));
                Ws();
                if (s_[i_] == ',') { i_++; continue; }
                if (s_[i_] == '}') { i_++; return true; }
                return false;
            }
        }
        if (c == '[') {
            v.type = JVal::Arr;
            i_++;
            Ws();
            if (s_[i_] == ']') { i_++; return true; }
            for (;;) {
                JVal x;
                if (!Value(x)) return false;
                v.arr.push_back(std::move(x));
                Ws();
                if (s_[i_] == ',') { i_++; continue; }
                if (s_[i_] == ']') { i_++; return true; }
                return false;
            }
        }
        if (c == '"') { v.type = JVal::Str; return Str(v.str); }
        if (s_.compare(i_, 4, "true") == 0) { v.type = JVal::Bool; v.num = 1; i_ += 4; return true; }
        if (s_.compare(i_, 5, "false") == 0) { v.type = JVal::Bool; i_ += 5; return true; }
        if (s_.compare(i_, 4, "null") == 0) { i_ += 4; return true; }
        char* e = nullptr;
        v.num = std::strtod(s_.c_str() + i_, &e);
        if (e == s_.c_str() + i_) return false;
        v.type = JVal::Num;
        i_ = size_t(e - s_.c_str());
        return true;
    }
};
