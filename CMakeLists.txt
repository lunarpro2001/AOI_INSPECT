cmake_minimum_required(VERSION 3.20)
project(AOIStudio VERSION 1.0 LANGUAGES C RC)
if(NOT WIN32 OR NOT MINGW OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Use a Windows x64 MinGW-w64 toolchain")
endif()
set(CMAKE_C_STANDARD 17)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)

set(data "${CMAKE_CURRENT_BINARY_DIR}/catalog.inc")
add_custom_command(OUTPUT "${data}"
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/catalog.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/sanitized/prototype.html" "${data}"
  DEPENDS tools/catalog.py sanitized/prototype.html VERBATIM)

set(icon "${CMAKE_CURRENT_BINARY_DIR}/aoi.ico")
add_custom_command(OUTPUT "${icon}"
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/icon.py" "${icon}"
  DEPENDS tools/icon.py VERBATIM)

configure_file(src/app.rc app.rc COPYONLY)
configure_file(src/app.manifest app.manifest COPYONLY)
set(resources "${CMAKE_CURRENT_BINARY_DIR}/aoi.res.obj")
add_custom_command(OUTPUT "${resources}"
  COMMAND "${CMAKE_RC_COMPILER}" -O coff -i app.rc -o aoi.res.obj
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS "${icon}" "${CMAKE_CURRENT_BINARY_DIR}/app.rc" "${CMAKE_CURRENT_BINARY_DIR}/app.manifest"
  VERBATIM)
set_source_files_properties("${resources}" PROPERTIES GENERATED TRUE EXTERNAL_OBJECT TRUE)

set(sdl "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL2")
set(aoi_common_defs UNICODE _UNICODE SDL_MAIN_HANDLED _WIN32_WINNT=0x0A00 COBJMACROS)
set(aoi_common_incs src third_party "${sdl}/include/SDL2" "${CMAKE_CURRENT_BINARY_DIR}")
set(aoi_common_opts "$<$<COMPILE_LANGUAGE:C>:-Wall;-Wextra;-Wshadow;-Wno-missing-field-initializers;-finput-charset=UTF-8>")

add_library(dmtx STATIC third_party/libdmtx/dmtx.c)
target_include_directories(dmtx PUBLIC third_party/libdmtx)
target_compile_definitions(dmtx PRIVATE HAVE_SYS_TIME_H=1 HAVE_GETTIMEOFDAY=1 VERSION=\"0.7.8\")

add_library(miniz STATIC third_party/miniz/miniz.c third_party/miniz/miniz_tdef.c third_party/miniz/miniz_tinfl.c third_party/miniz/miniz_zip.c)
target_include_directories(miniz PUBLIC third_party/miniz)
target_compile_definitions(miniz PUBLIC MINIZ_NO_ZLIB_COMPATIBLE_NAMES)

# 1. Core DLL: App state, catalog, recipe/store, mask, image, matrix, archive, extensions data
add_library(aoi_core SHARED
  src/core_state.c src/catalog.c src/store.c src/mask.c src/image.c
  src/matrix.c src/archive.c src/extensions.c "${data}")
set_target_properties(aoi_core PROPERTIES PREFIX "")
target_compile_definitions(aoi_core PRIVATE ${aoi_common_defs} AOI_BUILD_CORE)
target_include_directories(aoi_core PRIVATE ${aoi_common_incs})
target_compile_options(aoi_core PRIVATE ${aoi_common_opts})
target_link_options(aoi_core PRIVATE -static-libgcc -Wl,--export-all-symbols "$<$<CONFIG:Release>:-s>")
target_link_libraries(aoi_core PRIVATE "${sdl}/lib/libSDL2.dll.a" miniz dmtx ole32 windowscodecs uuid gdi32 user32 comdlg32 shell32 advapi32)

# 2. Algorithm DLL: Inspection, features, regions, tolerance, seam search / stitch
add_library(aoi_algo SHARED
  src/inspect.c src/features.c src/regions.c src/tolerance.c src/stitch.c)
set_target_properties(aoi_algo PROPERTIES PREFIX "")
target_compile_definitions(aoi_algo PRIVATE ${aoi_common_defs} AOI_BUILD_ALGO)
target_include_directories(aoi_algo PRIVATE ${aoi_common_incs})
target_compile_options(aoi_algo PRIVATE ${aoi_common_opts})
target_link_options(aoi_algo PRIVATE -static-libgcc -Wl,--export-all-symbols "$<$<CONFIG:Release>:-s>")
target_link_libraries(aoi_algo PRIVATE aoi_core "${sdl}/lib/libSDL2.dll.a" gdi32 user32)

# 3. IO DLL: IPC Named Pipe/SHM, TCP/serial handler link, legacy engine bridge
add_library(aoi_io SHARED
  src/ipc.c src/link.c src/engine_bridge.c)
set_target_properties(aoi_io PROPERTIES PREFIX "")
target_compile_definitions(aoi_io PRIVATE ${aoi_common_defs} AOI_BUILD_IO)
target_include_directories(aoi_io PRIVATE ${aoi_common_incs})
target_compile_options(aoi_io PRIVATE ${aoi_common_opts})
target_link_options(aoi_io PRIVATE -static-libgcc -Wl,--export-all-symbols "$<$<CONFIG:Release>:-s>")
target_link_libraries(aoi_io PRIVATE aoi_core aoi_algo "${sdl}/lib/libSDL2.dll.a" ws2_32 user32 advapi32 psapi)

# 4. UI DLL: Clay layout, GDI drawing, dialogs, Teach, IP Setting (DLG 180), CAM, Viewer, Preview
add_library(aoi_ui SHARED
  src/layout.c src/draw.c src/dialog.c src/teach.c src/table.c
  src/viewer.c src/preview.c src/cam.c src/stitch_ui.c src/extensions_ui.c src/ip_setting.c)
set_target_properties(aoi_ui PROPERTIES PREFIX "")
target_compile_definitions(aoi_ui PRIVATE ${aoi_common_defs} AOI_BUILD_UI)
target_include_directories(aoi_ui PRIVATE ${aoi_common_incs})
target_compile_options(aoi_ui PRIVATE ${aoi_common_opts})
target_link_options(aoi_ui PRIVATE -static-libgcc -Wl,--export-all-symbols "$<$<CONFIG:Release>:-s>")
target_link_libraries(aoi_ui PRIVATE aoi_core aoi_algo "${sdl}/lib/libSDL2.dll.a" comctl32 comdlg32 gdi32 shell32 winspool user32)

# 5. Thin Executable Host + Self-test Suite
add_executable(AOIStudio WIN32
  src/main.c tests/selftest.c tests/features_test.c tests/fixtures.c tests/link_test.c "${resources}")
target_compile_definitions(AOIStudio PRIVATE ${aoi_common_defs})
target_include_directories(AOIStudio PRIVATE ${aoi_common_incs})
target_compile_options(AOIStudio PRIVATE ${aoi_common_opts})
target_link_options(AOIStudio PRIVATE -municode -static-libgcc -Wl,--stack,8388608 "$<$<CONFIG:Release>:-s>")
target_link_libraries(AOIStudio PRIVATE aoi_core aoi_algo aoi_ui aoi_io "${sdl}/lib/libSDL2.dll.a"
  comctl32 comdlg32 gdi32 shell32 ole32 winspool psapi advapi32 user32 ws2_32)

add_custom_command(TARGET AOIStudio POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${sdl}/bin/SDL2.dll" "$<TARGET_FILE_DIR:AOIStudio>")

enable_testing()
add_test(NAME offline COMMAND AOIStudio --self-test)
set_tests_properties(offline PROPERTIES TIMEOUT 120)

install(TARGETS AOIStudio aoi_core aoi_algo aoi_ui aoi_io RUNTIME DESTINATION .)
install(FILES "${sdl}/bin/SDL2.dll" README.md DESTINATION .)
install(FILES docs/coverage.md docs/ipc.md DESTINATION docs)
install(FILES third_party/libdmtx/LICENSE DESTINATION licenses RENAME libdmtx.LICENSE)
install(FILES third_party/miniz/LICENSE DESTINATION licenses RENAME miniz.LICENSE)
install(FILES "${sdl}/LICENSE.txt" third_party/clay.LICENSE DESTINATION licenses)

add_executable(desktop_test tests/desktop.c)
target_link_options(desktop_test PRIVATE -municode -static-libgcc)
add_test(NAME desktop COMMAND desktop_test $<TARGET_FILE:AOIStudio>)
set_tests_properties(desktop PROPERTIES TIMEOUT 60)

add_test(NAME ipc COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tests/ipc_test.py" $<TARGET_FILE:AOIStudio>)
set_tests_properties(ipc PROPERTIES TIMEOUT 30)
