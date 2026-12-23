#include "storage.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace ekg3ds {
namespace storage {

namespace {

void mkdir_p(const std::string& path) {
    mkdir(path.c_str(), 0777);
}

bool read_file_text(const std::string& path, std::string& out) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream ss;
    ss << ifs.rdbuf();
    out = ss.str();
    return true;
}

struct JVal {
    enum class Type { Null, Bool, Int, String, Array, Object };
    Type type = Type::Null;
    bool b = false;
    int64_t i = 0;
    std::string s;
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;

    const JVal* get(const std::string& key) const noexcept {
        if (type != Type::Object) return nullptr;
        for (const auto& kv : obj) if (kv.first == key) return &kv.second;
        return nullptr;
    }
    int64_t get_int(const std::string& key, int64_t def = 0) const noexcept {
        const JVal* v = get(key);
        return (v && v->type == Type::Int) ? v->i : def;
    }
    bool get_bool(const std::string& key, bool def = false) const noexcept {
        const JVal* v = get(key);
        return (v && v->type == Type::Bool) ? v->b : def;
    }
};

class JsonParser {
public:
    explicit JsonParser(const std::string& src) : s_(src) {}
    bool parse(JVal& out) {
        skip_ws();
        if (!parse_val(out)) return false;
        skip_ws();
        return pos_ == s_.size();
    }
private:
    const std::string& s_;
    size_t pos_ = 0;
    void skip_ws() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t' || s_[pos_] == '\r' || s_[pos_] == '\n')) ++pos_;
    }
    bool match(char c) {
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == c) { ++pos_; return true; }
        return false;
    }
    bool parse_str(std::string& out) {
        skip_ws();
        if (pos_ >= s_.size() || s_[pos_] != '"') return false;
        ++pos_;
        out.clear();
        while (pos_ < s_.size()) {
            char c = s_[pos_++];
            if (c == '"') return true;
            if (c == '\\' && pos_ < s_.size()) { out.push_back(s_[pos_++]); }
            else out.push_back(c);
        }
        return false;
    }
    bool parse_val(JVal& out) {
        skip_ws();
        if (pos_ >= s_.size()) return false;
        char c = s_[pos_];
        if (c == '"') { out.type = JVal::Type::String; return parse_str(out.s); }
        if (c == '{') {
            ++pos_;
            out.type = JVal::Type::Object;
            if (match('}')) return true;
            for (;;) {
                std::string k;
                if (!parse_str(k) || !match(':')) return false;
                JVal v;
                if (!parse_val(v)) return false;
                out.obj.emplace_back(std::move(k), std::move(v));
                if (match('}')) return true;
                if (!match(',')) return false;
            }
        }
        if (c == '[') {
            ++pos_;
            out.type = JVal::Type::Array;
            if (match(']')) return true;
            for (;;) {
                JVal elem;
                if (!parse_val(elem)) return false;
                out.arr.push_back(std::move(elem));
                if (match(']')) return true;
                if (!match(',')) return false;
            }
        }
        if (s_.compare(pos_, 4, "true") == 0)  { pos_ += 4; out.type = JVal::Type::Bool; out.b = true; return true; }
        if (s_.compare(pos_, 5, "false") == 0) { pos_ += 5; out.type = JVal::Type::Bool; out.b = false; return true; }
        if (s_.compare(pos_, 4, "null") == 0)  { pos_ += 4; out.type = JVal::Type::Null; return true; }
        if (c == '-' || (c >= '0' && c <= '9')) {
            size_t st = pos_;
            if (s_[pos_] == '-') ++pos_;
            while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') ++pos_;
            if (pos_ == st || (pos_ == st + 1 && s_[st] == '-')) return false;
            out.type = JVal::Type::Int;
            out.i = std::strtoll(s_.substr(st, pos_ - st).c_str(), nullptr, 10);
            return true;
        }
        return false;
    }
};

} // namespace

void ensure_directories(const std::string& root_dir) {
    if (root_dir.rfind("sdmc:/3ds/", 0) == 0) mkdir_p("sdmc:/3ds");
    mkdir_p(root_dir);
}

bool atomic_write_text(const std::string& path, const std::string& content) {
    std::string tmp_path = path + ".tmp";
    FILE* f = std::fopen(tmp_path.c_str(), "wb");
    if (!f) return false;
    bool ok = true;
    if (!content.empty()) ok = (std::fwrite(content.data(), 1, content.size(), f) == content.size());
    if (ok && std::fflush(f) != 0) ok = false;
    if (ok) fsync(fileno(f));
    std::fclose(f);
    if (!ok) { std::remove(tmp_path.c_str()); return false; }
    std::remove(path.c_str());
    if (std::rename(tmp_path.c_str(), path.c_str()) != 0) {
        std::remove(tmp_path.c_str());
        return false;
    }
    return true;
}

bool save_all(const AppConfig& cfg, const UserStats& stats, const std::string& root_dir) {
    ensure_directories(root_dir);

    std::ostringstream coss;
    coss << "{\n"
         << "  \"schema_version\": " << cfg.schema_version << ",\n"
         << "  \"theme\": " << static_cast<int>(cfg.theme) << ",\n"
         << "  \"sound_enabled\": " << (cfg.sound_enabled ? "true" : "false") << ",\n"
         << "  \"monitor_beep\": " << (cfg.monitor_beep ? "true" : "false") << ",\n"
         << "  \"depth_3d\": " << (cfg.depth_3d ? "true" : "false") << ",\n"
         << "  \"speed_50mm\": " << (cfg.speed_50mm ? "true" : "false") << ",\n"
         << "  \"gain_idx\": " << static_cast<int>(cfg.gain_idx) << "\n"
         << "}\n";

    std::ostringstream soss;
    soss << "{\n"
         << "  \"schema_version\": " << kSchemaVersion << ",\n"
         << "  \"total_answered\": " << stats.total_answered << ",\n"
         << "  \"total_correct\": " << stats.total_correct << ",\n"
         << "  \"best_streak\": " << stats.best_streak << ",\n"
         << "  \"best_arcade\": " << stats.best_arcade_score << ",\n"
         << "  \"patterns\": [\n";
    for (size_t i = 0; i < stats.per_pattern.size(); ++i) {
        const auto& p = stats.per_pattern[i];
        soss << "    {\"id\":" << p.pattern_id
             << ",\"s\":" << p.seen
             << ",\"c\":" << p.correct
             << ",\"w\":" << p.wrong
             << ",\"f\":" << (p.favorite ? "true" : "false")
             << "}" << (i + 1 < stats.per_pattern.size() ? "," : "") << "\n";
    }
    soss << "  ]\n}\n";

    bool ok1 = atomic_write_text(root_dir + "/config.json", coss.str());
    bool ok2 = atomic_write_text(root_dir + "/stats.json", soss.str());
    return ok1 && ok2;
}

bool load_all(AppConfig& cfg, UserStats& stats, const std::string& root_dir) {
    ensure_directories(root_dir);
    bool any = false;

    std::string raw_cfg;
    if (read_file_text(root_dir + "/config.json", raw_cfg)) {
        JVal j;
        JsonParser p(raw_cfg);
        if (p.parse(j) && j.type == JVal::Type::Object) {
            cfg.theme         = static_cast<ThemeMode>(std::clamp<int64_t>(j.get_int("theme", 1), 0, kThemeCount - 1));
            cfg.sound_enabled = j.get_bool("sound_enabled", true);
            cfg.monitor_beep  = j.get_bool("monitor_beep", true);
            cfg.depth_3d      = j.get_bool("depth_3d", false);
            cfg.speed_50mm    = j.get_bool("speed_50mm", false);
            cfg.gain_idx      = static_cast<uint8_t>(std::clamp<int64_t>(j.get_int("gain_idx", 1), 0, 2));
            any = true;
        }
    }

    std::string raw_st;
    if (read_file_text(root_dir + "/stats.json", raw_st)) {
        JVal j;
        JsonParser p(raw_st);
        if (p.parse(j) && j.type == JVal::Type::Object) {
            stats.total_answered    = static_cast<uint32_t>(std::max<int64_t>(0, j.get_int("total_answered", 0)));
            stats.total_correct     = static_cast<uint32_t>(std::max<int64_t>(0, j.get_int("total_correct", 0)));
            stats.best_streak       = static_cast<uint32_t>(std::max<int64_t>(0, j.get_int("best_streak", 0)));
            stats.best_arcade_score = static_cast<uint32_t>(std::max<int64_t>(0, j.get_int("best_arcade", 0)));
            stats.per_pattern.clear();
            if (const JVal* arr = j.get("patterns"); arr && arr->type == JVal::Type::Array) {
                for (const auto& it : arr->arr) {
                    PatternStat ps{};
                    ps.pattern_id = static_cast<uint16_t>(std::max<int64_t>(0, it.get_int("id", 0)));
                    ps.seen       = static_cast<uint16_t>(std::max<int64_t>(0, it.get_int("s", 0)));
                    ps.correct    = static_cast<uint16_t>(std::max<int64_t>(0, it.get_int("c", 0)));
                    ps.wrong      = static_cast<uint16_t>(std::max<int64_t>(0, it.get_int("w", 0)));
                    ps.favorite   = it.get_bool("f", false);
                    if (ps.pattern_id != 0) stats.per_pattern.push_back(ps);
                }
            }
            any = true;
        }
    }
    return any;
}

} // namespace storage
} // namespace ekg3ds
