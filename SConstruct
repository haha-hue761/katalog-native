#!/usr/bin/env python
import os
import sys

env = SConscript("godot-cpp/SConstruct")

# Опция для подключения libarchive (.rar, .7z, .tar.gz, .xz, .zip)
use_libarchive = ARGUMENTS.get("use_libarchive", "no").lower() in ("1", "yes", "true")

env.Append(CPPPATH=["src/"])
env.Append(CXXFLAGS=["-std=c++17"])

if use_libarchive:
    env.Append(CPPDEFINES=["KATALOG_USE_LIBARCHIVE"])
    env.Append(LIBS=["archive"])
    libarchive_inc = ARGUMENTS.get("libarchive_include", "")
    libarchive_lib = ARGUMENTS.get("libarchive_lib", "")
    if libarchive_inc:
        env.Append(CPPPATH=[libarchive_inc])
    if libarchive_lib:
        env.Append(LIBPATH=[libarchive_lib])

sources = Glob("src/*.cpp")

target_name = "addons/katalog_native/bin/libkatalog_native{}{}".format(
    env["suffix"], env["SHLIBSUFFIX"]
)

library = env.SharedLibrary(target=target_name, source=sources)
Default(library)
