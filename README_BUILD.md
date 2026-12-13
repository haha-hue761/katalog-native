# Katalog Native (C++ GDExtension для Godot 4.8)

Этот модуль переносит тяжёлые операции проводника **Katalog** на нативный C++17:
- `NativeScanner`: обход папок через `std::filesystem`, анализ памяти + поиск дубликатов (64-bit FNV-1a), потоковое копирование буфером 2 МБ.
- `NativeArchive`: чтение и распаковка `.rar`, `.7z`, `.tar.gz`, `.xz`, `.zip` (при сборке с `use_libarchive=yes`).

## Быстрая сборка через GitHub Actions (без установки NDK на телефон/ПК)
1. Залей содержимое этого архива в свой репозиторий на GitHub.
2. Открой вкладку **Actions** -> запусти workflow **Build Katalog Native GDExtension**.
3. Скачай готовый артефакт `libkatalog_native.android.template_release.arm64.so` и положи его в проект Katalog по пути `addons/katalog_native/bin/`.

## Локальная сборка (ПК / Linux / Windows)
1. Клонируй `godot-cpp` в корень этой папки:
   ```bash
   git clone --depth 1 https://github.com/godotengine/godot-cpp.git
   ```
2. Установи SCons:
   ```bash
   pip install scons
   ```
3. Собери библиотеку:
   - **Android (arm64):**
     ```bash
     scons platform=android arch=arm64 target=template_release -j4
     ```
   - **Android с поддержкой .rar / .7z / .tar.gz (`libarchive`):**
     ```bash
     scons platform=android arch=arm64 target=template_release use_libarchive=yes libarchive_include=/path/to/include libarchive_lib=/path/to/lib -j4
     ```
   - **Windows (x86_64):**
     ```bash
     scons platform=windows arch=x86_64 target=template_release -j4
     ```

## Подключение к Katalog v7
1. Скопируй папку `addons/katalog_native` (вместе с `katalog_native.gdextension` и скомпилированным `.so`/`.dll` в `bin/`) в корень проекта `Katalog_Godot48_v7`.
2. Скопируй `godot_bridge/native_bridge.gd` в папку `scripts/` проекта.
3. Перезапусти Godot — классы `NativeScanner` и `NativeArchive` подключатся автоматически.
