# Simpsons Road Rage port build (PC dev target first, Vita later).
# The decompiled sources in ../src are compiled unchanged except for `#ifdef PORT` branches; the
# GameCube platform layer they call is provided by port/src.
#
# PC (from an MSYS2 shell, or with C:/msys64/mingw32/bin on PATH):
#   cmake -S port -B port/build -G Ninja -DCMAKE_BUILD_TYPE=Debug
#   cmake --build port/build
# Vita (VitaSDK in E:/vitasdk; python with Pillow on PATH for the LiveArea art):
#   cmake -S port -B port/build-vita -G Ninja -DCMAKE_BUILD_TYPE=Debug
#         -DCMAKE_TOOLCHAIN_FILE=E:/vitasdk/share/vita.toolchain.cmake
#   cmake --build port/build-vita        -> port/build-vita/roadrage.vpk
cmake_minimum_required(VERSION 3.20)
project(RoadRagePort C CXX)

set(REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The port must be built 32-bit (the decompiled code assumes 4-byte pointers). "
                        "Use the MSYS2 mingw32 toolchain (i686 GCC).")
endif()

# --- Decompiled game code ----------------------------------------------------------------------
file(GLOB_RECURSE DECOMP_SOURCES CONFIGURE_DEPENDS
     RELATIVE ${REPO_ROOT}/src ${REPO_ROOT}/src/*.c ${REPO_ROOT}/src/*.cpp)
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/excluded_units.txt EXCLUDED_UNITS REGEX "^[^#].*")
list(REMOVE_ITEM DECOMP_SOURCES ${EXCLUDED_UNITS})
list(TRANSFORM DECOMP_SOURCES PREPEND ${REPO_ROOT}/src/)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/excluded_units.txt)

add_library(decomp STATIC ${DECOMP_SOURCES})
target_include_directories(decomp PUBLIC ${REPO_ROOT}/include ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(decomp PUBLIC PORT=1)
# PC (i686 MinGW): member functions default to thiscall (`this` in ECX, callee pops). The decomp
# calls members through C-style stand-ins and casted function pointers with `this` as the first
# argument, which is what the PowerPC and ARM ABIs do. -mabi=sysv makes members plain cdecl so the
# PC build behaves like the Vita one. Code built this way must only talk to MS-ABI code (SDL, the
# Windows CRT) through C functions with scalar/pointer arguments and no struct returns.
if(WIN32 AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86|X86|i.86|AMD64")
    set(PORT_GAME_ABI -mabi=sysv)
endif()

target_compile_options(decomp PRIVATE
    ${PORT_GAME_ABI}
    -include port/compat.h
    -w                      # the decompiled code is CodeWarrior-era C++; warnings are noise for now
    -fsigned-char           # CodeWarrior PPC char is signed (ARM GCC defaults to unsigned)
    -fno-strict-aliasing    # the original code type-puns freely
    -fwrapv
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++98 -fpermissive -fno-exceptions -fno-threadsafe-statics>
    # Other units (and linkmap.py's aliases) call some of the game's inline functions by name, as
    # CodeWarrior emitted them out of line; GCC drops inline copies it no longer needs once it
    # optimises (at -O0 every called one is emitted anyway). Stand-in class declarations name
    # virtuals by vtable slot (vf0x24) and rely on the real vtable for dispatch, so calls must not
    # be devirtualised to those names.
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<NOT:$<CONFIG:Debug>>>:-fkeep-inline-functions -fno-devirtualize>
    # Decompiled code type-puns, relies on wrapping arithmetic and sometimes on null objects.
    $<$<NOT:$<CONFIG:Debug>>:-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks>)

# PORT_INSTRUMENT (Vita profiling builds, see port/src/vita/profiler.c): a -pg entry hook
# (__gnu_mcount_nc, which preserves every register) in the game, pddi and the renderer.
option(PORT_INSTRUMENT "instrument the game for port/src/vita/profiler.c" OFF)
if(PORT_INSTRUMENT)
    target_compile_options(decomp PRIVATE -pg)
endif()

# --- Port platform layer -----------------------------------------------------------------------
# src/sdk: replacements for the GameCube SDK and other code the game calls directly; built with
#          the game's ABI.
# src/pc:  the PC backend (SDL2); built with the toolchain's default ABI. It meets src/sdk only
#          through the C interface in include/port/platform.h.
#          It must not use C++ headers or inline functions the game also uses: their COMDAT
#          copies are merged across both ABIs and the linker keeps one (thiscall vs cdecl).
file(GLOB_RECURSE PORT_SDK_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/src/sdk/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/sdk/*.cpp
     ${CMAKE_CURRENT_SOURCE_DIR}/src/sdk/*.S)
# src/host: helpers shared by both backends (same rules as src/pc).
# src/vita: the Vita backend (libgxm, sceCtrl, sceAudioOut), same rules as src/pc.
if(VITA)
    set(PORT_BACKEND vita)
else()
    set(PORT_BACKEND pc)
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/src/pc)
        message(FATAL_ERROR "The PC backend (port/src/pc) is not part of the public repository. "
                            "Build for the Vita with the VitaSDK toolchain file.")
    endif()
endif()
file(GLOB_RECURSE PORT_PC_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/src/${PORT_BACKEND}/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/${PORT_BACKEND}/*.cpp
     ${CMAKE_CURRENT_SOURCE_DIR}/src/host/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/host/*.cpp)

add_library(portsdk STATIC ${PORT_SDK_SOURCES})
target_include_directories(portsdk PRIVATE ${REPO_ROOT}/include ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(portsdk PRIVATE PORT=1)
target_compile_options(portsdk PRIVATE ${PORT_GAME_ABI} -fsigned-char -fno-strict-aliasing
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17 -fno-exceptions>)

# --- Third-party libraries ---------------------------------------------------------------------
# The game statically links FreeType 2.0, libpng 1.0.3 and zlib 1.1.3 (0x801A3F00-0x801D03E4);
# the port links the upstream libraries instead, behind shims with the game's entry points
# (src/sdk/ft_shim.c, src/sdk/png_shim.c). zlib comes with the toolchain; FreeType and libpng
# are downloaded (pinned) into the build tree on PC. (Vita: the vitasdk packages.)
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
set(PNG_SHARED OFF CACHE BOOL "" FORCE)
set(PNG_STATIC ON CACHE BOOL "" FORCE)
set(PNG_TESTS OFF CACHE BOOL "" FORCE)
set(PNG_TOOLS OFF CACHE BOOL "" FORCE)
set(SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)
set(ZLIB_USE_STATIC_LIBS ON) # no zlib1.dll next to the exe
FetchContent_Declare(freetype
    URL https://github.com/freetype/freetype/archive/refs/tags/VER-2-13-3.tar.gz
    URL_HASH SHA256=bc5c898e4756d373e0d991bab053036c5eb2aa7c0d5c67e8662ddc6da40c4103
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE EXCLUDE_FROM_ALL)
FetchContent_Declare(libpng
    URL https://github.com/pnggroup/libpng/archive/refs/tags/v1.6.44.tar.gz
    URL_HASH SHA256=0ef5b633d0c65f780c4fced27ff832998e71478c13b45dfb6e94f23a82f64f7c
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(freetype libpng)
# zstd's decompressor, for the disc installer's RVZ images (src/host/disc_install.c); the
# vitasdk has no zstd package, so both builds take the pinned release's decompress sources.
FetchContent_Declare(zstd
    URL https://github.com/facebook/zstd/releases/download/v1.5.6/zstd-1.5.6.tar.gz
    URL_HASH SHA256=8c29e06cf42aacc1eafc4077ae2ec6c6fcb96a626157e0593d5e82a34fd403c1
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_GetProperties(zstd)
if(NOT zstd_POPULATED)
    FetchContent_Populate(zstd)
endif()
add_library(zstd_dec STATIC
    ${zstd_SOURCE_DIR}/lib/common/entropy_common.c ${zstd_SOURCE_DIR}/lib/common/error_private.c
    ${zstd_SOURCE_DIR}/lib/common/fse_decompress.c ${zstd_SOURCE_DIR}/lib/common/xxhash.c
    ${zstd_SOURCE_DIR}/lib/common/zstd_common.c ${zstd_SOURCE_DIR}/lib/common/debug.c
    ${zstd_SOURCE_DIR}/lib/decompress/huf_decompress.c ${zstd_SOURCE_DIR}/lib/decompress/zstd_ddict.c
    ${zstd_SOURCE_DIR}/lib/decompress/zstd_decompress.c
    ${zstd_SOURCE_DIR}/lib/decompress/zstd_decompress_block.c)
target_include_directories(zstd_dec PUBLIC ${zstd_SOURCE_DIR}/lib)
target_compile_definitions(zstd_dec PRIVATE ZSTD_DISABLE_ASM=1 ZSTD_LEGACY_SUPPORT=0 ZSTD_NO_TRACE=1)
target_compile_options(zstd_dec PRIVATE -O2)
target_include_directories(portsdk PRIVATE ${libpng_SOURCE_DIR} ${libpng_BINARY_DIR})
# The PlayStation button prompts the PNG shim swaps in for the GameCube ones (needs Pillow).
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/gen/psglyphs.c
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/psglyphs.py ${CMAKE_CURRENT_BINARY_DIR}/gen/psglyphs.c
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/psglyphs.py
    COMMENT "Drawing the PlayStation button prompts (psglyphs.py)")
target_sources(portsdk PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/gen/psglyphs.c)
target_link_libraries(portsdk PRIVATE freetype png_static)

# src/pddi: the port's renderer (the PDDI backend the game draws through; see src/pddi/PortGX.h).
#          It includes decompiled headers and replaces some GameCube units, so it is built with
#          the decompiled code's flags. gx_tables.c holds GameCube renderer tables read from the
#          original main.dol (tools/gxtables.py), generated into the build tree.
set(PORT_GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB_RECURSE PORT_PDDI_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/pddi/*.cpp)
add_custom_command(
    OUTPUT ${PORT_GEN}/gx_tables.c
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/gxtables.py ${PORT_GEN}/gx_tables.c
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/gxtables.py ${CMAKE_CURRENT_SOURCE_DIR}/tools/gcrefs.py
    COMMENT "Reading the GameCube renderer tables from main.dol (gxtables.py)")
add_library(portpddi STATIC ${PORT_PDDI_SOURCES} ${PORT_GEN}/gx_tables.c)
if(PORT_INSTRUMENT)
    target_compile_options(portpddi PRIVATE -pg)
endif()
target_include_directories(portpddi PRIVATE ${REPO_ROOT}/include ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(portpddi PRIVATE PORT=1)
target_compile_options(portpddi PRIVATE
    ${PORT_GAME_ABI}
    $<$<COMPILE_LANGUAGE:CXX>:-include port/compat.h>
    -w -fsigned-char -fno-strict-aliasing -fwrapv
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++98 -fpermissive -fno-exceptions -fno-threadsafe-statics>
    # Other units (and linkmap.py's aliases) call some of the game's inline functions by name, as
    # CodeWarrior emitted them out of line; GCC drops inline copies it no longer needs once it
    # optimises (at -O0 every called one is emitted anyway). Stand-in class declarations name
    # virtuals by vtable slot (vf0x24) and rely on the real vtable for dispatch, so calls must not
    # be devirtualised to those names.
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<NOT:$<CONFIG:Debug>>>:-fkeep-inline-functions -fno-devirtualize>
    # Decompiled code type-puns, relies on wrapping arithmetic and sometimes on null objects.
    $<$<NOT:$<CONFIG:Debug>>:-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks>)

# Link resolution, generated after the game and the port layer are compiled:
#   aliases.ld  stand-in names (fn_8XXXXXXX, other units' names for a function) -> real symbols,
#               found through the original main.dol (tools/linkmap.py, tools/gcrefs.py)
#   stubs.c     placeholders for what nothing provides yet (they stop with the name when called)
add_custom_command(
    OUTPUT ${PORT_GEN}/aliases.ld ${PORT_GEN}/stubs.c ${PORT_GEN}/unresolved.txt
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/linkmap.py
            ${CMAKE_CURRENT_BINARY_DIR} ${PORT_GEN}
    DEPENDS decomp portsdk portpddi ${CMAKE_CURRENT_SOURCE_DIR}/tools/linkmap.py
            ${CMAKE_CURRENT_SOURCE_DIR}/tools/gcrefs.py
    COMMENT "Resolving cross-unit references (linkmap.py)")
add_library(portstubs STATIC ${PORT_GEN}/stubs.c)
# libdecomp_port.a: the game archive with each class's vtable and RTTI taken from the unit that
# defines the class, not from a stand-in's link-once copy (tools/comdatfix.py)
add_custom_command(
    OUTPUT ${PORT_GEN}/libdecomp_port.a
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/comdatfix.py
            ${CMAKE_CURRENT_BINARY_DIR} ${PORT_GEN}/libdecomp_port.a
    DEPENDS decomp ${CMAKE_CURRENT_SOURCE_DIR}/tools/comdatfix.py
    COMMENT "Giving vtables and RTTI to their classes' own units (comdatfix.py)")
target_compile_options(portstubs PRIVATE ${PORT_GAME_ABI})

add_executable(roadrage ${PORT_PC_SOURCES})
if(PORT_INSTRUMENT AND VITA)
    set_source_files_properties(src/vita/gfx_gxm.c PROPERTIES COMPILE_OPTIONS -pg)
endif()
target_include_directories(roadrage PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(roadrage PRIVATE cxx_std_17)
target_compile_options(roadrage PRIVATE -fsigned-char -fno-strict-aliasing)
# Every game unit belongs in the binary, so take the whole archive; the alias script is an
# implicit linker script (ld reads a non-object input file as one).
add_custom_target(port_aliases DEPENDS ${PORT_GEN}/aliases.ld ${PORT_GEN}/libdecomp_port.a)
add_dependencies(roadrage port_aliases)
target_link_libraries(roadrage PRIVATE
    -Wl,--whole-archive ${PORT_GEN}/libdecomp_port.a -Wl,--no-whole-archive
    -Wl,--start-group portpddi portsdk portstubs -Wl,--end-group ${PORT_GEN}/aliases.ld)
set_property(TARGET roadrage APPEND PROPERTY LINK_DEPENDS ${PORT_GEN}/aliases.ld
             ${PORT_GEN}/libdecomp_port.a)
# The disc installer (src/host/disc_install.c): zstd for RVZ images, zlib for the CRC-32s.
# (zlib already comes in with libpng on PC)
target_link_libraries(roadrage PRIVATE zstd_dec $<$<BOOL:${VITA}>:z>)
# disctool: the installer on its own, for testing it on PC (disctool <image folder> <data folder>).
if(NOT VITA)
    add_executable(disctool tools/disctool.c src/host/disc_install.c)
    target_include_directories(disctool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(disctool PRIVATE zstd_dec z)
    target_link_options(disctool PRIVATE -static)
endif()

# PC: SDL2 from the official MinGW release in port/deps (see port/README.md).
set(SDL2_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/deps/SDL2-2.32.10/i686-w64-mingw32)
if(WIN32 AND EXISTS ${SDL2_ROOT})
    target_include_directories(roadrage PRIVATE ${SDL2_ROOT}/include ${SDL2_ROOT}/include/SDL2)
    target_link_directories(roadrage PRIVATE ${SDL2_ROOT}/lib)
    target_link_libraries(roadrage PRIVATE mingw32 SDL2main SDL2 opengl32)
    # The GCC runtime is linked in; the exe needs SDL2.dll and libwinpthread-1.dll next to it
    # (static libstdc++ still pulls winpthread in as a DLL).
    target_link_options(roadrage PRIVATE -static-libgcc -static-libstdc++)
    get_filename_component(PORT_TOOLCHAIN_BIN ${CMAKE_CXX_COMPILER} DIRECTORY)
    add_custom_command(TARGET roadrage POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PORT_TOOLCHAIN_BIN}/libwinpthread-1.dll
                $<TARGET_FILE_DIR:roadrage>)
    add_custom_command(TARGET roadrage POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SDL2_ROOT}/bin/SDL2.dll $<TARGET_FILE_DIR:roadrage>)
endif()

# Vita: roadrage.elf -> eboot.bin -> roadrage.vpk, with the LiveArea art from img/.
if(VITA)
    set(VITA_TITLEID "SMRR00001")
    set(VITA_VERSION "00.10")
    target_include_directories(roadrage PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/vita)
    # kubridge (crash records, src/vita/crash.c) through a weak stub: without kubridge.skprx the
    # eboot still loads and the calls fail with an error.
    set(KU_STUB ${CMAKE_CURRENT_BINARY_DIR}/kubridge_stub)
    if(NOT EXISTS ${KU_STUB})
        execute_process(COMMAND ${VITA_LIBS_GEN} ${CMAKE_CURRENT_SOURCE_DIR}/src/vita/kubridge/kubridge_nids.yml
                                ${KU_STUB} OUTPUT_QUIET)
    endif()
    file(GLOB KU_STUB_SOURCES ${KU_STUB}/kubridge_kubridge_*.S)
    enable_language(ASM)
    add_library(kubridge_weak STATIC ${KU_STUB_SOURCES})
    target_compile_options(kubridge_weak PRIVATE -Wa,--defsym,GEN_WEAK_EXPORTS=1)
    target_link_libraries(roadrage PRIVATE kubridge_weak
        -lvitashark -lSceShaccCgExt -lSceShaccCg_stub -ltaihen_stub -lmathneon
        -lSceGxm_stub -lSceDisplay_stub -lSceCtrl_stub -lSceAudio_stub -lSceSysmodule_stub
        -lSceAppMgr_stub -lSceAppUtil_stub -lScePower_stub -lSceRtc_stub -lSceCommonDialog_stub
        -lSceTouch_stub -lSceKernelDmacMgr_stub -lSceLibKernel_stub -lSceKernelThreadMgr_stub
        -lSceIofilemgr_stub -lpthread -lstdc++ -lm -lc)
    target_link_options(roadrage PRIVATE -Wl,-q -mcpu=cortex-a9 -mthumb -mfpu=neon -mfloat-abi=hard)
    set_target_properties(roadrage PROPERTIES SUFFIX ".elf")
    # (the SDK's vita.cmake helpers break on paths with spaces, so these are spelled out)
    set(VB ${CMAKE_CURRENT_BINARY_DIR})
    add_custom_command(OUTPUT ${VB}/eboot.bin
        COMMAND ${VITA_ELF_CREATE} $<TARGET_FILE:roadrage> ${VB}/roadrage.velf
        # plain -c: signing with -a 0x2800000000000001 killed apps before main() (Driv3r port)
        COMMAND ${VITA_MAKE_FSELF} -c ${VB}/roadrage.velf ${VB}/eboot.bin
        DEPENDS roadrage COMMENT "eboot.bin")
    add_custom_command(OUTPUT ${VB}/sce_sys/param.sfo ${VB}/sce_sys/icon0.png
        COMMAND ${VITA_MKSFOEX} -s TITLE_ID=${VITA_TITLEID} -s APP_VER=${VITA_VERSION}
                -d ATTRIBUTE2=12 "Simpsons Road Rage" ${VB}/param.sfo
        COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/livearea.py ${REPO_ROOT}/img ${VB}/sce_sys
        COMMAND ${CMAKE_COMMAND} -E copy ${VB}/param.sfo ${VB}/sce_sys/param.sfo
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/livearea.py ${REPO_ROOT}/img/icon0.png
                ${REPO_ROOT}/img/boot_splash.png ${REPO_ROOT}/img/bg.png ${REPO_ROOT}/img/starticon.png
        COMMENT "param.sfo and LiveArea art")
    add_custom_command(OUTPUT ${VB}/roadrage.vpk
        COMMAND ${VITA_PACK_VPK} -s ${VB}/sce_sys/param.sfo -b ${VB}/eboot.bin
                -a ${VB}/sce_sys/icon0.png=sce_sys/icon0.png -a ${VB}/sce_sys/pic0.png=sce_sys/pic0.png
                -a ${VB}/sce_sys/livearea/contents/bg.png=sce_sys/livearea/contents/bg.png
                -a ${VB}/sce_sys/livearea/contents/startup.png=sce_sys/livearea/contents/startup.png
                -a ${VB}/sce_sys/livearea/contents/template.xml=sce_sys/livearea/contents/template.xml
                ${VB}/roadrage.vpk
        DEPENDS ${VB}/eboot.bin ${VB}/sce_sys/param.sfo COMMENT "roadrage.vpk")
    add_custom_target(vpk ALL DEPENDS ${VB}/roadrage.vpk)
endif()
