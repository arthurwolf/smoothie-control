cmake_minimum_required(VERSION 3.20)
project(smoothie_control_guest_sdk C)
add_library(sc_guest STATIC src/json.c src/runtime.c src/operations.c)
target_include_directories(sc_guest PUBLIC include)
target_compile_features(sc_guest PUBLIC c_std_11)
target_compile_options(sc_guest PRIVATE -ffreestanding -fno-builtin -fvisibility=hidden)
# Consumer provides application hooks and links a module; this static SDK is not a runnable plugin.
target_link_options(sc_guest INTERFACE -nostdlib -Wl,--no-entry -Wl,--export-memory -Wl,--max-memory=2097152 -Wl,-z,stack-size=32768)
