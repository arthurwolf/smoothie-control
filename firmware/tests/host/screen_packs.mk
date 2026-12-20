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
common := $(wildcard native/core/src/*.cpp) $(addprefix $(storage)/,compile_service.cpp native_compiler_backend.cpp content_files.cpp)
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

pack-objects/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
