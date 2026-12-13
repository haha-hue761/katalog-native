#include "native_archive.h"

#include <filesystem>
#include <fstream>
#include <vector>

#ifdef KATALOG_USE_LIBARCHIVE
#include <archive.h>
#include <archive_entry.h>
#endif

namespace fs = std::filesystem;

namespace godot {

void NativeArchive::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_libarchive_enabled"), &NativeArchive::is_libarchive_enabled);
    ClassDB::bind_method(D_METHOD("list_entries", "archive_path"), &NativeArchive::list_entries);
    ClassDB::bind_method(D_METHOD("extract_all", "archive_path", "dest_dir"), &NativeArchive::extract_all);
}

bool NativeArchive::is_libarchive_enabled() const {
#ifdef KATALOG_USE_LIBARCHIVE
    return true;
#else
    return false;
#endif
}

Array NativeArchive::list_entries(const String &p_archive_path) const {
    Array result;
#ifdef KATALOG_USE_LIBARCHIVE
    struct archive *a = archive_read_new();
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);

    if (archive_read_open_filename(a, p_archive_path.utf8().get_data(), 65536) == ARCHIVE_OK) {
        struct archive_entry *entry = nullptr;
        while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
            Dictionary d;
            const char *pathname = archive_entry_pathname(entry);
            d["path"] = pathname ? String::utf8(pathname) : String("");
            d["size"] = static_cast<int64_t>(archive_entry_size(entry));
            d["is_dir"] = (archive_entry_filetype(entry) == AE_IFDIR);
            result.push_back(d);
            archive_read_data_skip(a);
        }
    }
    archive_read_free(a);
#endif
    return result;
}

bool NativeArchive::extract_all(const String &p_archive_path, const String &p_dest_dir) const {
#ifdef KATALOG_USE_LIBARCHIVE
    struct archive *a = archive_read_new();
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);

    if (archive_read_open_filename(a, p_archive_path.utf8().get_data(), 65536) != ARCHIVE_OK) {
        archive_read_free(a);
        return false;
    }

    fs::path dest_root(p_dest_dir.utf8().get_data());
    std::error_code ec;
    fs::create_directories(dest_root, ec);

    struct archive_entry *entry = nullptr;
    std::vector<char> buf(131072);

    while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
        const char *rel = archive_entry_pathname(entry);
        if (!rel) continue;
        fs::path out_path = dest_root / fs::path(rel);

        if (archive_entry_filetype(entry) == AE_IFDIR) {
            fs::create_directories(out_path, ec);
        } else {
            fs::create_directories(out_path.parent_path(), ec);
            std::ofstream out(out_path, std::ios::binary | std::ios::trunc);
            if (out.is_open()) {
                la_ssize_t r = 0;
                while ((r = archive_read_data(a, buf.data(), buf.size())) > 0) {
                    out.write(buf.data(), r);
                }
            }
        }
    }
    archive_read_free(a);
    return true;
#else
    (void)p_archive_path;
    (void)p_dest_dir;
    return false;
#endif
}

} // namespace godot
