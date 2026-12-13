#ifndef KATALOG_NATIVE_SCANNER_H
#define KATALOG_NATIVE_SCANNER_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class NativeScanner : public RefCounted {
    GDCLASS(NativeScanner, RefCounted)

protected:
    static void _bind_methods();

public:
    NativeScanner() = default;
    ~NativeScanner() = default;

    // Мгновенное чтение папки через std::filesystem
    Array scan_directory(const String &p_path) const;

    // Быстрый рекурсивный анализ памяти + поиск дубликатов (64-bit FNV-1a)
    Dictionary analyze_storage(const String &p_root_path, int p_max_depth = 6) const;

    // Быстрое потоковое копирование файла (буфер 2 МБ)
    bool fast_copy_file(const String &p_src, const String &p_dst) const;
};

} // namespace godot

#endif // KATALOG_NATIVE_SCANNER_H
