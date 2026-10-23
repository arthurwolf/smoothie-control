# Compile the same selector in the minimal provisioning project and normal app.
# The rescue image and its bootloader can therefore be qualified together.
include("${CMAKE_CURRENT_LIST_DIR}/../../../bootloader_components/main/CMakeLists.txt")
