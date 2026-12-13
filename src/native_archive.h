#ifndef KATALOG_NATIVE_ARCHIVE_H
#define KATALOG_NATIVE_ARCHIVE_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class NativeArchive : public RefCounted {
    GDCLASS(NativeArchive, RefCounted)

protected:
    static void _bind_methods();

public:
    NativeArchive() = default;
    ~NativeArchive() = default;

    bool is_libarchive_enabled() const;
    Array list_entries(const String &p_archive_path) const;
    bool extract_all(const String &p_archive_path, const String &p_dest_dir) const;
};

} // namespace godot

#endif // KATALOG_NATIVE_ARCHIVE_H
