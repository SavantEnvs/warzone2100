# Fuzz build of wzmaplib (lib/wzmaplib + its ZipIOProvider plugin) as a top-level project.
# quickjs-wz is a git submodule that the CI checkout does not populate; the image caches it at a
# pinned commit under /opt/toolchains/deps and we add it here first, so wzmaplib's own
# "if(NOT TARGET quickjs)" submodule fetch is skipped (no network on re-run).
cmake_minimum_required(VERSION 3.16)
project(wz_fuzz C CXX)
set(QUICKJS_WZ_SRC "/opt/toolchains/deps/quickjs-wz/src" CACHE PATH "quickjs-wz source")
add_subdirectory("${QUICKJS_WZ_SRC}" "${CMAKE_BINARY_DIR}/quickjs-wz" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../lib/wzmaplib" "${CMAKE_BINARY_DIR}/wzmaplib")
