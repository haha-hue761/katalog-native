#include "native_scanner.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

namespace godot {

static std::string to_lower_ascii(std::string s) {
    for (char &c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return s;
}

static std::string classify_ext(const std::string &ext_dot) {
    std::string e = ext_dot;
    if (!e.empty() && e[0] == '.') e.erase(0, 1);
    e = to_lower_ascii(e);
    if (e == "png" || e == "jpg" || e == "jpeg" || e == "webp" || e == "gif" || e == "bmp" || e == "heic") return "photo";
    if (e == "mp4" || e == "mkv" || e == "avi" || e == "mov" || e == "webm" || e == "3gp") return "video";
    if (e == "mp3" || e == "wav" || e == "ogg" || e == "flac" || e == "m4a" || e == "aac" || e == "opus") return "audio";
    if (e == "zip" || e == "rar" || e == "7z" || e == "tar" || e == "gz" || e == "xz") return "zip";
    if (e == "apk") return "apk";
    if (e == "txt" || e == "md" || e == "json" || e == "cfg" || e == "gd" || e == "py" || e == "html" ||
        e == "js" || e == "css" || e == "xml" || e == "ini" || e == "log" || e == "pdf" || e == "doc" || e == "docx") return "doc";
    return "file";
}

// Быстрый 64-битный потоковый хэш FNV-1a (читает чанками по 256 КБ)
static uint64_t hash_file_fnv1a(const fs::path &p) {
    std::ifstream in(p, std::ios::binary);
    if (!in.is_open()) return 0;
    uint64_t hash = 14695981039346656037ULL;
    std::vector<char> buf(262144);
    while (in.read(buf.data(), static_cast<std::streamsize>(buf.size())) || in.gcount() > 0) {
        std::streamsize n = in.gcount();
        for (std::streamsize i = 0; i < n; ++i) {
            hash ^= static_cast<uint8_t>(buf[static_cast<size_t>(i)]);
            hash *= 1099511628211ULL;
        }
    }
    return hash;
}

void NativeScanner::_bind_methods() {
    ClassDB::bind_method(D_METHOD("scan_directory", "path"), &NativeScanner::scan_directory);
    ClassDB::bind_method(D_METHOD("analyze_storage", "root_path", "max_depth"), &NativeScanner::analyze_storage, DEFVAL(6));
    ClassDB::bind_method(D_METHOD("fast_copy_file", "src", "dst"), &NativeScanner::fast_copy_file);
}

Array NativeScanner::scan_directory(const String &p_path) const {
    Array result;
    std::error_code ec;
    fs::path dir_path(p_path.utf8().get_data());

    if (!fs::exists(dir_path, ec) || !fs::is_directory(dir_path, ec)) {
        return result;
    }

    for (const auto &entry : fs::directory_iterator(dir_path, fs::directory_options::skip_permission_denied, ec)) {
        std::error_code item_ec;
        bool is_dir = entry.is_directory(item_ec);
        uint64_t fsize = 0;
        if (!is_dir) {
            fsize = entry.file_size(item_ec);
            if (item_ec) fsize = 0;
        }
        auto ftime = entry.last_write_time(item_ec);
        int64_t unix_time = item_ec ? 0 : static_cast<int64_t>(ftime.time_since_epoch().count());

        std::string full_str = entry.path().string();
        std::string name_str = entry.path().filename().string();

        Dictionary d;
        d["id"] = String::utf8(full_str.c_str());
        d["name"] = String::utf8(name_str.c_str());
        d["full_path"] = String::utf8(full_str.c_str());
        d["is_dir"] = is_dir;
        d["size"] = static_cast<int64_t>(fsize);
        d["time"] = unix_time;
        d["source"] = String("fs");
        result.push_back(d);
    }
    return result;
}

Dictionary NativeScanner::analyze_storage(const String &p_root_path, int p_max_depth) const {
    Dictionary report;
    std::error_code ec;
    fs::path root(p_root_path.utf8().get_data());

    int64_t cat_photo = 0, cat_video = 0, cat_audio = 0, cat_doc = 0, cat_apk = 0, cat_zip = 0, cat_file = 0;
    int64_t total_scanned = 0;
    int64_t file_count = 0;

    fs::space_info sp = fs::space(root, ec);
    int64_t free_bytes = ec ? 0 : static_cast<int64_t>(sp.available);
    int64_t total_bytes = ec ? 0 : static_cast<int64_t>(sp.capacity);

    struct FileRec {
        std::string path;
        std::string name;
        int64_t size;
    };
    std::vector<FileRec> all_files;
    std::unordered_map<int64_t, std::vector<std::string>> size_buckets;
    Array empty_dirs;

    auto walk = [&](auto &&self, const fs::path &cur, int depth) -> bool {
        if (depth > p_max_depth || file_count > 50000) return true;
        std::error_code dir_ec;
        bool has_any = false;
        for (const auto &entry : fs::directory_iterator(cur, fs::directory_options::skip_permission_denied, dir_ec)) {
            has_any = true;
            std::string name = entry.path().filename().string();
            if (name.empty() || name[0] == '.') continue;
            if (depth == 0 && name == "Android") continue;

            std::error_code item_ec;
            if (entry.is_directory(item_ec)) {
                self(self, entry.path(), depth + 1);
            } else if (entry.is_regular_file(item_ec)) {
                int64_t sz = static_cast<int64_t>(entry.file_size(item_ec));
                if (item_ec) continue;
                std::string cat = classify_ext(entry.path().extension().string());
                if (cat == "photo") cat_photo += sz;
                else if (cat == "video") cat_video += sz;
                else if (cat == "audio") cat_audio += sz;
                else if (cat == "doc") cat_doc += sz;
                else if (cat == "apk") cat_apk += sz;
                else if (cat == "zip") cat_zip += sz;
                else cat_file += sz;

                total_scanned += sz;
                file_count++;

                std::string full = entry.path().string();
                all_files.push_back({full, name, sz});
                if (sz >= 2048) {
                    size_buckets[sz].push_back(full);
                }
            }
        }
        if (!has_any && depth > 0 && empty_dirs.size() < 200) {
            empty_dirs.push_back(String::utf8(cur.string().c_str()));
        }
        return has_any;
    };

    if (fs::exists(root, ec) && fs::is_directory(root, ec)) {
        walk(walk, root, 0);
    }

    // Топ-20 самых больших файлов
    std::sort(all_files.begin(), all_files.end(), [](const FileRec &a, const FileRec &b) {
        return a.size > b.size;
    });
    Array largest;
    for (size_t i = 0; i < std::min<size_t>(20, all_files.size()); ++i) {
        Dictionary d;
        d["path"] = String::utf8(all_files[i].path.c_str());
        d["name"] = String::utf8(all_files[i].name.c_str());
        d["size"] = all_files[i].size;
        largest.push_back(d);
    }

    // Поиск дубликатов по размеру + 64-bit FNV-1a
    Array duplicates;
    for (const auto &kv : size_buckets) {
        if (kv.second.size() < 2) continue;
        std::unordered_map<uint64_t, std::vector<std::string>> by_hash;
        for (const std::string &p : kv.second) {
            uint64_t h = hash_file_fnv1a(fs::path(p));
            if (h != 0) by_hash[h].push_back(p);
        }
        for (const auto &hkv : by_hash) {
            if (hkv.second.size() >= 2 && duplicates.size() < 40) {
                Dictionary grp;
                Array paths_arr;
                for (const std::string &p : hkv.second) {
                    paths_arr.push_back(String::utf8(p.c_str()));
                }
                grp["size"] = kv.first;
                grp["paths"] = paths_arr;
                duplicates.push_back(grp);
            }
        }
    }

    report["photo"] = cat_photo;
    report["video"] = cat_video;
    report["audio"] = cat_audio;
    report["doc"] = cat_doc;
    report["apk"] = cat_apk;
    report["zip"] = cat_zip;
    report["file"] = cat_file;
    report["total_scanned"] = total_scanned;
    report["file_count"] = file_count;
    report["free_bytes"] = free_bytes;
    report["total_bytes"] = total_bytes;
    report["largest_files"] = largest;
    report["empty_dirs"] = empty_dirs;
    report["duplicates"] = duplicates;
    return report;
}

bool NativeScanner::fast_copy_file(const String &p_src, const String &p_dst) const {
    std::ifstream in(p_src.utf8().get_data(), std::ios::binary);
    if (!in.is_open()) return false;
    std::ofstream out(p_dst.utf8().get_data(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    std::vector<char> buf(2097152); // 2 МБ буфер
    while (in.read(buf.data(), static_cast<std::streamsize>(buf.size())) || in.gcount() > 0) {
        out.write(buf.data(), in.gcount());
        if (!out.good()) return false;
    }
    return true;
}

} // namespace godot
