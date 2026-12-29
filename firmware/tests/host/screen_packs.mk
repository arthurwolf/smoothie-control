# Share engine objects within a remote sanitizer job. Keep each test's original link inputs.
ifndef NI_BUILD_REMOTE_JOB
$(error Remote ni-build job required)
endif
CXX := /usr/bin/g++
CXXFLAGS := -std=c++17 -g -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -pthread \
    -fsanitize=address,undefined -fno-omit-frame-pointer
CPPFLAGS := -Ifirmware/tests/host/include -Ifirmware/components/sc_platform/include \
    -Icontracts/native/include -Inative/core/include -Inative/core/src
storage := firmware/components/sc_platform/storage
core := $(wildcard native/core/src/*.cpp)
common := $(core) $(addprefix $(storage)/,compile_service.cpp native_compiler_backend.cpp content_files.cpp)
objects := $(addprefix pack-objects/,$(common:.cpp=.o))
loader := pack-objects/$(storage)/pack_loader.o pack-objects/$(storage)/pack_read_ahead.o
.DELETE_ON_ERROR:
# The remote dispatcher returns every generated file. Drop shared objects
# after make finishes linking the requested executables.
.INTERMEDIATE: $(objects) $(loader) pack-objects/$(storage)/screen_source.o \
    pack-objects/$(storage)/background_checker.o \
    $(addprefix pack-objects/firmware/tests/host/,compile_service.test.o pack_loader.test.o screen_source.test.o background_checker.test.o)

host-output/compile-service: pack-objects/firmware/tests/host/compile_service.test.o $(objects)
host-output/pack-loader: pack-objects/firmware/tests/host/pack_loader.test.o $(loader) $(objects)
host-output/screen-source: pack-objects/firmware/tests/host/screen_source.test.o \
    pack-objects/$(storage)/screen_source.o $(loader) $(objects)
host-output/background-checker: pack-objects/firmware/tests/host/background_checker.test.o \
    pack-objects/$(storage)/background_checker.o $(objects)

host-output/compile-service host-output/pack-loader host-output/screen-source host-output/background-checker:
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $^ -lcrypto -o $@

# The catalogue and importer use the same decoder and storage code. In
# combined runs share those objects with the screen compiler tests too.
catalogue := $(addprefix pack-objects/,$(core:.cpp=.o)) \
    pack-objects/$(storage)/content_files.o pack-objects/$(storage)/interface_folders.o
.INTERMEDIATE: $(catalogue) pack-objects/$(storage)/screen_edit.o \
    pack-objects/firmware/components/sc_platform/update/content.o \
    pack-objects/firmware/tests/host/interface_catalogue.test.o pack-objects/firmware/tests/host/folder_import.test.o
host-output/interface-catalogue: pack-objects/firmware/tests/host/interface_catalogue.test.o \
    pack-objects/$(storage)/screen_edit.o $(catalogue)
host-output/folder-import: pack-objects/firmware/tests/host/folder_import.test.o \
    pack-objects/firmware/components/sc_platform/update/content.o $(catalogue)
.INTERMEDIATE: pack-objects/firmware/tests/host/preference_targets.test.o pack-objects/$(storage)/preference_targets.o
host-output/preference-targets: pack-objects/firmware/tests/host/preference_targets.test.o \
    pack-objects/$(storage)/preference_targets.o $(addprefix pack-objects/,$(core:.cpp=.o))
host-output/interface-catalogue host-output/folder-import host-output/preference-targets:
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $^ -lcrypto -o $@

# Separate optimized build for measurements. Never mix sanitizer and timing inputs.
benchmark_sources := firmware/tests/host/storage_benchmark.cpp $(core) \
    $(storage)/content_files.cpp $(storage)/interface_folders.cpp
benchmark_objects := $(addprefix benchmark-objects/,$(benchmark_sources:.cpp=.o))
.INTERMEDIATE: $(benchmark_objects)
benchmark-objects/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) -std=c++17 -O2 -ffp-contract=off -pthread -c $< -o $@
host-output/storage-benchmark: $(benchmark_objects)
	@mkdir -p $(@D)
	$(CXX) -pthread $^ -Wl,--wrap=stat,--wrap=fstat,--wrap=read,--wrap=open,--wrap=opendir -lcrypto -o $@

pack-objects/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# Compile the same sanitizer suite in parallel. Only the demo reader needs
# the generated header and host decompressor. Keep compiler and linker flags separate.
demo_sources := firmware/tests/host/builtin_demo.test.cpp \
    $(addprefix $(storage)/,volume.cpp content_files.cpp builtin_demo.cpp builtin_content.cpp) \
    $(wildcard native/core/src/*.cpp)
demo_objects := $(addprefix pack-objects/,$(demo_sources:.cpp=.o))
.INTERMEDIATE: $(demo_objects)
DEMO_ZLIB ?= -lz
pack-objects/$(storage)/builtin_demo.o: CPPFLAGS += -DSC_EMBEDDED_DEMO=1 -DSC_HOST_COMPRESSED_DEMO -Ihost-output $(filter -I%,$(DEMO_ZLIB))
pack-objects/$(storage)/builtin_demo.o: host-output/builtin_demo.generated.hpp
host-output/builtin-demo: $(demo_objects)
	$(CXX) $(CXXFLAGS) $^ -lcrypto $(filter-out -I%,$(DEMO_ZLIB)) -o $@

# The host compiler uses the project source list and fixed round-panel target.
ifneq ($(wildcard tools/screen-compiler/main.cpp),)
compiler_sources := tools/screen-compiler/main.cpp $(addprefix native/core/,$(shell sed -n \
    's/^set(SC_COMPILER_SOURCES \(.*\))$$/\1/p;s/^set(SC_GENERATED_REGISTRY_SOURCES \(.*\))$$/\1/p' native/core/CMakeLists.txt))
compiler_objects := $(addprefix demo-compiler/,$(compiler_sources:.cpp=.o))
.INTERMEDIATE: $(compiler_objects) host-output/sc-compile host-output/builtin_demo.generated.hpp
demo-compiler/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) -std=c++17 -O1 -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src \
	    '-DSC_BOARD_TARGETS="round-360"' -c $< -o $@
host-output/sc-compile: $(compiler_objects)
	@mkdir -p $(@D)
	$(CXX) -O1 -ffp-contract=off $^ -o $@
host-output/builtin_demo.generated.hpp: host-output/sc-compile
	python3 firmware/tools/embed_demo.py demos/3d-printer $@ --compress --compiler $< --target round-360
endif
