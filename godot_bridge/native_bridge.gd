class_name NativeBridge
extends RefCounted

# Автоматически использует C++ GDExtension (NativeScanner / NativeArchive),
# если скомпилированные .so/.dll лежат в addons/katalog_native/bin/.

static func has_native_scanner() -> bool:
	return ClassDB.class_exists(&"NativeScanner")

static func has_native_archive() -> bool:
	return ClassDB.class_exists(&"NativeArchive")

static func scan_directory_fast(path: String) -> Array:
	if has_native_scanner():
		var scanner: Object = ClassDB.instantiate(&"NativeScanner")
		return scanner.call(&"scan_directory", path)
	return []

static func analyze_storage_fast(root_path: String, max_depth: int = 6) -> Dictionary:
	if has_native_scanner():
		var scanner: Object = ClassDB.instantiate(&"NativeScanner")
		return scanner.call(&"analyze_storage", root_path, max_depth)
	return {}

static func fast_copy(src: String, dst: String) -> bool:
	if has_native_scanner():
		var scanner: Object = ClassDB.instantiate(&"NativeScanner")
		return bool(scanner.call(&"fast_copy_file", src, dst))
	return false

static func extract_any_archive(archive_path: String, dest_dir: String) -> bool:
	if has_native_archive():
		var arc: Object = ClassDB.instantiate(&"NativeArchive")
		if bool(arc.call(&"is_libarchive_enabled")):
			return bool(arc.call(&"extract_all", archive_path, dest_dir))
	return false
