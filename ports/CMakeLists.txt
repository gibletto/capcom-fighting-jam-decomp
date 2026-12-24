# Capcom Fighting Jam (the arcade's and the US disc's programs) on the host, from the decompilation (CFJ_DECOMP: by
# default the folder above, the tree around ports/).
#   cmake -G Ninja -B build -DCMAKE_C_COMPILER=gcc && ninja -C build      (MSYS2 mingw32)
# cfj_headless_arcade and cfj_headless_us run the game without a screen, to a log (and --wav); cfj_arcade and cfj_us
# are the PC's test programs (SDL3).
cmake_minimum_required(VERSION 3.21)
project(cfj_ports C)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(PORT ${CMAKE_SOURCE_DIR}/port)
get_filename_component(DEFAULT_DECOMP ${CMAKE_SOURCE_DIR}/.. ABSOLUTE)
set(CFJ_DECOMP ${DEFAULT_DECOMP} CACHE PATH "the decompilation")
if(NOT EXISTS ${CFJ_DECOMP}/fjmload.lcf)
    message(FATAL_ERROR "no decompilation in ${CFJ_DECOMP} (its fjmload.lcf): give its folder with -DCFJ_DECOMP=")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "the game's C needs 32-bit pointers: build with a 32-bit compiler (MSYS2's mingw32, -m32)")
endif()

# no fused multiply-add, and SSE's single precision on x86, so that every host's floats agree
add_compile_options(-ffp-contract=off)
set(HOST_FLOAT)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86|i686|AMD64|i386" OR WIN32)
    set(HOST_FLOAT -mfpmath=sse -msse2)
endif()
# the trees' own paths out of the programs
foreach(map ${CFJ_DECOMP}=decomp ${CMAKE_SOURCE_DIR}=ports ${CMAKE_BINARY_DIR}=build)
    add_compile_options($<$<COMPILE_LANGUAGE:C>:-ffile-prefix-map=${map}>)
endforeach()

# the game's C as Metrowerks' compiler for the EE took it: its own headers only (-nostdinc), chars signed, a 64-bit
# long (port_prefix.h)
# (-O3 on the MiSTer, the port's too: netplay's replayed frames run a sixth faster there; its game state is the PC's)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^arm")
    set(CFJ_GAME_OPT -O3 CACHE STRING "the game's C's optimization")
    set(CFJ_PORT_OPT -O3 CACHE STRING "the port's C's optimization")
else()
    set(CFJ_GAME_OPT -O1 CACHE STRING "the game's C's optimization")
    set(CFJ_PORT_OPT -O2 CACHE STRING "the port's C's optimization")
endif()
# the EE's registers as the host's copies (port/tools/host_eeregs.py), in place of the decomp's eeregs.h
set(HOST_EEREGS ${CMAKE_BINARY_DIR}/gen/host_eeregs.h)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/gen)

# the packages' art and the launcher's logo, from port/data/art (port/tools/art.py), made when configuring
function(make_art kind out)
    execute_process(COMMAND ${Python3_EXECUTABLE} -I ${PORT}/tools/art.py ${kind} ${out} RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "art.py ${kind} failed")
    endif()
endfunction()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PORT}/tools/art.py ${PORT}/data/art/cfj_icon.png
             ${PORT}/data/art/cfj_logo.png)
if(NOT NINTENDO_3DS AND NOT PSP)
    make_art(c-logo ${CMAKE_BINARY_DIR}/gen/logo.h)
    set_source_files_properties(${PORT}/pc/pc_screen.c PROPERTIES INCLUDE_DIRECTORIES ${CMAKE_BINARY_DIR}/gen)
endif()
execute_process(COMMAND ${Python3_EXECUTABLE} -I ${PORT}/tools/host_eeregs.py ${CFJ_DECOMP}/include/eeregs.h
                ${HOST_EEREGS} RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "host_eeregs.py failed")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CFJ_DECOMP}/include/eeregs.h
             ${PORT}/tools/host_eeregs.py)
set(GAME_OPTIONS
    -std=gnu89 -fwrapv -fno-strict-aliasing -fsigned-char -fno-common -w ${CFJ_GAME_OPT}
    -fno-delete-null-pointer-checks -nostdinc "SHELL:-include ${PORT}/include/port_prefix.h" ${HOST_FLOAT}
    "SHELL:-include ${HOST_EEREGS}"
    # the foundation library's malloc of the game's memory (foundaps2.c): the host's arena at a fixed place
    -Dmalloc=game_malloc -Dfree=game_free)
# the port's C: the host's headers, and the decomp's through decomp.h (-iquote)
set(PORT_OPTIONS -std=gnu11 ${CFJ_PORT_OPT} -flto -Wall -Wno-unused-function -fsigned-char ${HOST_FLOAT})
if(NINTENDO_3DS OR PSP)
    # newlib's uint32_t is unsigned long there, the same 32 bits as the logs' %u and %X take
    list(APPEND PORT_OPTIONS -Wno-format)
endif()
if(PSP)
    # the GS side's C at -O3 (inlined and unrolled further: about a tenth off a frame in PPSSPP); sqrtf as the FPU's
    # instruction alone
    list(APPEND PORT_OPTIONS -O3 -fno-math-errno)
endif()
# a trace build (port/state/state_trace.c, port/tools/state_trace.py): the game's code, and the host's layers it calls,
# report every read and write (gcc's thread sanitizer's calls, answered by the trace), for rollback's smallest state.
# Many times slower: for finding what the state needs, not for play. The headless and PC programs only
option(CFJ_STATE_TRACE "a memory trace build (port/state/state_trace.c)" OFF)
if(CFJ_STATE_TRACE)
    # (the copies kept as calls, which the link's wraps see: the calls aren't made for gcc's own inline ones)
    set(TRACE_OPTIONS -fsanitize=thread --param=tsan-instrument-func-entry-exit=0 -fno-builtin-memcpy
        -fno-builtin-memmove -fno-builtin-memset)
    list(APPEND GAME_OPTIONS ${TRACE_OPTIONS})
    add_compile_definitions(CFJ_STATE_TRACE)
    # the C library's copies, the frame's parts and the files' reads, the trace's
    set(TRACE_LINK "LINKER:--wrap=memcpy,--wrap=memmove,--wrap=memset,--wrap=game_malloc,--wrap=flAllocMemory"
        "LINKER:--wrap=flAllocMemoryS,--wrap=GameTrans,--wrap=SysTrans,--wrap=flBeginRender,--wrap=flEndRender"
        "LINKER:--wrap=flFlip,--wrap=flPS2VSyncCallback,--wrap=state_touch,--wrap=disc_read")
endif()
add_link_options(-flto=auto ${CFJ_PORT_OPT} -ffp-contract=off ${HOST_FLOAT})
if(PSP)
    add_link_options(-O3 -fno-math-errno) # (LTO's code made at the port's level)
endif()
# a profile-guided build: generate, a program that counts its branches and calls and writes them at exit to
# CFJ_PGO_DIR (under GCOV_PREFIX, if set, on another machine); use, one built from the counts in CFJ_PGO_DIR. The
# counts are named by their objects' paths below the build folder, so a use build in any folder takes them (the
# decompilation's sources' with its path in them: /decomp, as tools/mister/build.sh has it). A MiSTer build uses
# port/mister/pgo by default while it's there; the tree doesn't keep it, and a release is built without
# (docs/RELEASE.md). Counts from older code are used where they still fit, and code they never reached is built as
# without them. The floats' rules are the same either way, so the game's state is too (--check's game sums)
set(PGO_PROFILE ${PORT}/mister/pgo)
set(pgo_default "")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^arm" AND EXISTS ${PGO_PROFILE})
    set(pgo_default use)
endif()
set(CFJ_PGO ${pgo_default} CACHE STRING "profile-guided build: generate, use or none")
set(CFJ_PGO_DIR "" CACHE PATH
    "profile-guided build: the counts' folder (empty: the build's pgo for generate, port/mister/pgo for use)")
set(pgo_dir ${CFJ_PGO_DIR})
if(CFJ_PGO STREQUAL generate)
    if(NOT pgo_dir)
        set(pgo_dir ${CMAKE_BINARY_DIR}/pgo)
    endif()
    set(gen -fprofile-generate=${pgo_dir} -fprofile-prefix-path=${CMAKE_BINARY_DIR} -fprofile-update=prefer-atomic)
    add_compile_options(${gen})
    add_link_options(${gen})
elseif(CFJ_PGO STREQUAL use)
    if(NOT pgo_dir)
        # (the counts are the US program's: each other one's objects, of the same sources, take them by their own names)
        set(pgo_dir ${CMAKE_BINARY_DIR}/pgo_use)
        file(GLOB counts RELATIVE ${PGO_PROFILE} CONFIGURE_DEPENDS ${PGO_PROFILE}/*.gcda)
        set(hashes)
        foreach(count ${counts})
            file(SHA256 ${PGO_PROFILE}/${count} hash)
            string(APPEND hashes ${hash})
            configure_file(${PGO_PROFILE}/${count} ${pgo_dir}/${count} COPYONLY)
            foreach(program arcade jp eu)
                string(REGEX REPLACE "^(CMakeFiles#[a-z_]*_)us((_native)?)[.]dir#" "\\1${program}\\2.dir#" name ${count})
                if(NOT name STREQUAL count)
                    configure_file(${PGO_PROFILE}/${count} ${pgo_dir}/${name} COPYONLY)
                endif()
            endforeach()
        endforeach()
        # (the objects' commands name the counts, so that new ones build them again)
        string(SHA256 hash "${hashes}")
        string(SUBSTRING ${hash} 0 16 hash)
        add_compile_definitions(CFJ_PGO_COUNTS=0x${hash})
    endif()
    set(use -fprofile-use=${pgo_dir} -fprofile-prefix-path=${CMAKE_BINARY_DIR} -fprofile-partial-training
            -fprofile-correction -Wno-missing-profile -Wno-coverage-mismatch)
    add_compile_options(${use})
    add_link_options(${use})
elseif(NOT CFJ_PGO STREQUAL "" AND NOT CFJ_PGO STREQUAL none)
    message(FATAL_ERROR "CFJ_PGO is generate, use or none")
endif()
set(HOST_LIBS m)
if(PSP)
    # no data through $gp (the game's is far past its reach), a section a routine (the map names them); a division by
    # zero doesn't trap, as on the EE
    add_compile_options(-G0 -ffunction-sections)
    list(APPEND GAME_OPTIONS -mno-check-zero-division)
    # the objects are LTO's: gcc's nm reads their symbols (gen_stubs.py)
    set(CMAKE_NM ${CMAKE_C_COMPILER}-nm)
elseif(NOT WIN32)
    # libgcc in the programs: a newer GCC's libgcc_s isn't on every system
    add_link_options(-static-libgcc)
    # the programs at their own base, as on Windows: the game's pointers, and its state's checksum, the same each
    # run
    add_compile_options(-fno-pie)
    add_link_options(-no-pie)
    # the reference renderer's and the sound's threads (port/sys/work_pool.c)
    find_package(Threads REQUIRED)
    list(APPEND HOST_LIBS Threads::Threads)
endif()

# a program's kept modules, from its LCF (port/tools/game_sources.py)
# the renderer (NATIVE.md): exact, the decomp's drawing modules through the host's GS (port/gs), or native, their
# copies in port/native, which make the frame list (port/gpu/gpu_draw.c) themselves. The programs are CFJ_RENDER's,
# native by default; with CFJ_RENDER_BOTH, the headless and PC programs are the other's too, named for it
# (cfj_us_exact), and the PC's are installed in an exact folder (cfj.cfg's renderer exact or soft, pc_start.c)
set(CFJ_RENDER native CACHE STRING "the programs' renderer: native or exact")
set_property(CACHE CFJ_RENDER PROPERTY STRINGS exact native)
if(NINTENDO_3DS OR PSP OR CFJ_GPU_SDK)
    set(both OFF)
else()
    set(both ON)
endif()
option(CFJ_RENDER_BOTH "the headless and PC programs of both renderers" ${both})
set(CFJ_RENDERS ${CFJ_RENDER})
if(CFJ_RENDER_BOTH)
    if(CFJ_RENDER STREQUAL exact)
        list(APPEND CFJ_RENDERS native)
    else()
        list(APPEND CFJ_RENDERS exact)
    endif()
endif()
set(RENDER_MODULES acrsdk/ps2/foundaps2 acrsdk/ps2/flps2vram acrsdk/ps2/flps2render acrsdk/ps2/flps2ps
                   acrsdk/ps2/flps2dma acrsdk/ps2/flps2seqs2 acrsdk/ps2/flps2d3d acrsdk/ps2/flps2shader
                   middleware/PS2/FONT/flps2necfont middleware/PS2/ADX/flSFD)

function(game_objects program defines)
    execute_process(COMMAND ${Python3_EXECUTABLE} -I ${PORT}/tools/game_sources.py ${CFJ_DECOMP} ${program}
                    OUTPUT_VARIABLE list RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "game_sources.py ${program} failed")
    endif()
    string(REPLACE "\n" ";" list "${list}")
    set(sources)
    foreach(f ${list})
        if(f)
            list(APPEND sources ${CFJ_DECOMP}/${f})
        endif()
    endforeach()
    # the sound banks' bytes come from the user's program at start-up (port/game/cut_data.c): empty here
    set(inc ${CMAKE_BINARY_DIR}/inc_${program})
    file(STRINGS ${CFJ_DECOMP}/config/cutdata.txt cuts REGEX "^snd/")
    foreach(line ${cuts})
        string(REGEX MATCH "^snd/[A-Za-z0-9_]+" name "${line}")
        if(NOT EXISTS ${inc}/${name}.inc)
            file(WRITE ${inc}/${name}.inc "")
        endif()
    endforeach()
    # the foundation library's modules the host runs as they are, over the host's SCE, CRI and Namco libraries
    foreach(m acrsdk/ps2/flps2etc acrsdk/ps2/flps2motion acrsdk/ps2/ps2PAD middleware/PS2/ADX/flADX)
        list(APPEND sources ${CFJ_DECOMP}/${m}.c)
    endforeach()
    add_library(game_${program} OBJECT ${sources})
    target_compile_options(game_${program} PRIVATE ${GAME_OPTIONS})
    target_compile_definitions(game_${program} PRIVATE ${defines})
    target_include_directories(game_${program} PRIVATE ${CFJ_DECOMP}/include ${inc})
    # and those that draw, a library for each renderer (render_PROGRAM_exact, render_PROGRAM_native): the exact
    # path's as they are, their DMA to the host's GS (port/gs); the native path's port/native's copies
    foreach(r ${CFJ_RENDERS})
        set(render_sources ${PORT}/game/render_kind.c)
        foreach(m ${RENDER_MODULES})
            if(r STREQUAL exact)
                list(APPEND render_sources ${CFJ_DECOMP}/${m}.c)
            else()
                get_filename_component(name ${m} NAME)
                list(APPEND render_sources ${PORT}/native/${name}.c)
            endif()
        endforeach()
        add_library(render_${program}_${r} OBJECT ${render_sources})
        target_compile_options(render_${program}_${r} PRIVATE ${GAME_OPTIONS})
        target_compile_definitions(render_${program}_${r} PRIVATE ${defines} HOST_RENDER="${r}")
        # (the copies' own headers beside the modules they came from)
        target_include_directories(render_${program}_${r} PRIVATE ${CFJ_DECOMP}/include ${inc} ${PORT}/native
                                   ${CFJ_DECOMP}/acrsdk/ps2)
    endforeach()
    # the game's main() is the host's game_main(), run on a coroutine of its own
    set_property(SOURCE ${CFJ_DECOMP}/src/main.c TARGET_DIRECTORY game_${program} APPEND
                 PROPERTY COMPILE_DEFINITIONS main=game_main)
endfunction()

# the versions built: those whose program the decomp has (its LCF; a public tree gets each target in turn), on the
# 3DS the arcade's and US programs for now
set(lcf_arcade fjmload.lcf)
set(lcf_us slus_209.50.lcf)
set(lcf_jp slpm_657.94.lcf)
set(lcf_eu sles_528.54.lcf)
set(game_defines_arcade "")
set(game_defines_us "TARGET_PS2;TARGET_OVERSEAS;TARGET_US")
set(game_defines_jp "TARGET_PS2;TARGET_JP")
set(game_defines_eu "TARGET_PS2;TARGET_OVERSEAS;TARGET_EU")
set(programs)
foreach(program arcade us jp eu)
    if(NINTENDO_3DS AND (program STREQUAL jp OR program STREQUAL eu))
        continue()
    endif()
    if(EXISTS ${CFJ_DECOMP}/${lcf_${program}})
        list(APPEND programs ${program})
        game_objects(${program} "${game_defines_${program}}")
    else()
        message(STATUS "no ${lcf_${program}} in the decomp: no ${program} program")
    endif()
endforeach()
if(NOT programs)
    message(FATAL_ERROR "the decomp in ${CFJ_DECOMP} has none of the programs' LCFs")
endif()

# the netplay's build id (port/tools/game_id.py): of the game's and the host's sources, the same on every host built
# from one tree; made each build, written only when it changes
add_custom_target(game_id ALL
    COMMAND ${Python3_EXECUTABLE} -I ${PORT}/tools/game_id.py ${CMAKE_BINARY_DIR}/gen/game_id.h
            ${CFJ_DECOMP}:src ${CFJ_DECOMP}:include ${CFJ_DECOMP}:acrsdk ${CFJ_DECOMP}:middleware ${CFJ_DECOMP}:lib
            ${PORT}:game ${PORT}:gs ${PORT}:snd ${PORT}:state ${PORT}:net ${PORT}:sys ${PORT}:include ${PORT}:ext
            ${PORT}:native
    BYPRODUCTS ${CMAKE_BINARY_DIR}/gen/game_id.h VERBATIM)
# the commit built, for the logs (port/tools/build_id.py): made each build, written only when it changes
add_custom_target(build_id ALL
    COMMAND ${Python3_EXECUTABLE} -I ${PORT}/tools/build_id.py ${CMAKE_BINARY_DIR}/gen/build_id.h ${CMAKE_SOURCE_DIR}
    BYPRODUCTS ${CMAKE_BINARY_DIR}/gen/build_id.h VERBATIM)

# the host's side: the maths on VU0, the libraries below the foundation library, the files and the frame
set(HOST_SOURCES
    ${PORT}/game/host_main.c
    ${PORT}/game/host_test.c
    ${PORT}/game/fl_math.c
    ${PORT}/game/fl_asm.c
    ${PORT}/game/files.c
    ${PORT}/game/cri_host.c
    ${PORT}/game/sfd_dec.c
    ${PORT}/game/mcard.c
    ${PORT}/game/host_save.c
    ${PORT}/game/host_fight.c
    ${PORT}/game/cse_host.c
    ${PORT}/game/sce_host.c
    ${PORT}/game/gs_host.c
    ${PORT}/game/host_clock.c
    ${PORT}/game/cut_data.c
    ${PORT}/snd/snd.c
    ${PORT}/snd/spu.c
    ${PORT}/snd/cse_drv.c
    ${PORT}/snd/adx_play.c
    ${PORT}/snd/snd_req.c
    ${PORT}/sys/set_zip.c
    ${PORT}/sys/work_pool.c
    ${PORT}/sys/prof.c
    ${PORT}/state/state.c
    ${PORT}/state/state_log.c
    ${PORT}/state/state_sum.c
    ${PORT}/state/state_sum_table.c
    ${PORT}/net/net_play.c
    ${PORT}/net/net_udp.c
    ${PORT}/net/net_code.c
    ${PORT}/net/net_relay.c
    ${PORT}/net/net_host.c
    ${PORT}/net/net_report.c
    ${PORT}/net/lobby_relay.c
    ${PORT}/net/lobby_turn.c
    ${PORT}/net/net_turn.c
    ${PORT}/native/clay_xform.c
    ${PORT}/native/native_clay.c
    ${PORT}/native/native_mesh.c)
# the GS's side: its memory, GIF, VU1 and draws, and the native queue the native modules call (in each program, so
# gen_stubs.py sees it defined; idle in the exact path's, whose GPU side never starts it). A library of their own
# (hostgs_PROGRAM), for the programs that keep them
# the direct programs' (CFJ_NO_GS: the MiSTer's, and the PC's test of it), which have none of the GS's side: only the
# native queue and the registers' reading (native_direct.c, theirs, is built with each)
set(HOST_DIRECT_SOURCES
    ${PORT}/gs/gs_setup.c
    ${PORT}/native/native_queue.c)
set(HOST_GS_SOURCES
    ${PORT}/gs/gs_setup.c
    ${PORT}/gs/gs_gif.c
    ${PORT}/gs/gs_pipe.c
    ${PORT}/gs/gs_mem.c
    ${PORT}/gs/gs_draw.c
    ${PORT}/gs/gs_vu1.c
    ${PORT}/gs/vu1_run.c
    ${PORT}/gs/vu1_c.c
    ${PORT}/native/native_queue.c)
if(PSP)
    # no netplay on the PSP
    list(FILTER HOST_SOURCES EXCLUDE REGEX "/net/")
endif()
if(CFJ_STATE_TRACE)
    # the host's layers under the game's calls traced too; the GS side, sound, state, netplay and the trace not
    set(traced)
    foreach(f host_main host_test fl_math fl_asm files cri_host mcard cse_host sce_host gs_host host_clock
              cut_data namco_host)
        list(APPEND traced ${PORT}/game/${f}.c)
    endforeach()
    # (out of LTO: the calls are made when compiling, which LTO puts off to the link)
    set_source_files_properties(${traced} PROPERTIES COMPILE_OPTIONS "-fno-lto;${TRACE_OPTIONS}")
    list(APPEND HOST_SOURCES ${PORT}/state/state_trace.c)
endif()
if(WIN32)
    set(CORO ${PORT}/sys/coro_win32.c)
elseif(PSP)
    set(CORO ${PORT}/sys/coro_psp.c)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^arm")
    set(CORO ${PORT}/sys/coro_arm.c)
else()
    set(CORO ${PORT}/sys/coro_i386.c)
endif()

# netplay (port/net): GekkoNet's sessions (C++, without its own sockets: port/net/net_udp.c sends its packets) and
# Monocypher's keys and seals
enable_language(CXX)
set(GEKKONET ${PORT}/ext/gekkonet)
add_library(gekkonet STATIC ${GEKKONET}/src/backend.cpp ${GEKKONET}/src/event.cpp ${GEKKONET}/src/game_session.cpp
            ${GEKKONET}/src/gekkonet.cpp ${GEKKONET}/src/input.cpp ${GEKKONET}/src/log.cpp ${GEKKONET}/src/net.cpp
            ${GEKKONET}/src/player.cpp
            ${GEKKONET}/src/replay.cpp ${GEKKONET}/src/replay_session.cpp ${GEKKONET}/src/spectator_session.cpp
            ${GEKKONET}/src/storage.cpp ${GEKKONET}/src/stress_session.cpp ${GEKKONET}/src/sync.cpp)
target_compile_features(gekkonet PRIVATE cxx_std_20)
target_compile_definitions(gekkonet PUBLIC GEKKONET_STATIC PRIVATE GEKKONET_NO_ASIO NDEBUG)
target_include_directories(gekkonet PUBLIC ${GEKKONET}/include
                           PRIVATE ${GEKKONET}/include/private ${GEKKONET}/thirdparty)
target_compile_options(gekkonet PRIVATE -O2 -w)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 11)
    target_compile_options(gekkonet PRIVATE -include ${PORT}/net/bit_cast.h)
endif()
add_library(monocypher STATIC ${PORT}/ext/monocypher/monocypher.c)
target_compile_options(monocypher PRIVATE -O2 -w)
# netplay's code, GekkoNet and Monocypher with ASan and UBSan (Linux), for port/tools/net_attack.sh; and the room
# codes' and STUN's tests and fuzzer (ninja test_net_code)
option(CFJ_NET_SAN "netplay (port/net), GekkoNet and Monocypher built with ASan and UBSan" OFF)
set(NET_SAN)
if(CFJ_NET_SAN)
    set(NET_SAN -fsanitize=address,undefined -fno-omit-frame-pointer)
    set_source_files_properties(${PORT}/net/net_play.c ${PORT}/net/net_udp.c ${PORT}/net/net_code.c
                                ${PORT}/net/net_relay.c ${PORT}/net/net_host.c
                                ${PORT}/net/lobby_turn.c ${PORT}/net/net_turn.c PROPERTIES COMPILE_OPTIONS "${NET_SAN}")
    target_compile_options(gekkonet PRIVATE ${NET_SAN})
    target_compile_options(monocypher PRIVATE ${NET_SAN})
    add_link_options(-fsanitize=address,undefined)
endif()
add_executable(test_net_code EXCLUDE_FROM_ALL ${PORT}/net/test_net_code.c ${PORT}/net/net_code.c)
target_compile_options(test_net_code PRIVATE -std=gnu11 -O1 -g -Wall -Wextra ${NET_SAN})
# the TURN client's (ninja test_net_turn)
add_executable(test_net_turn EXCLUDE_FROM_ALL ${PORT}/net/test_net_turn.c ${PORT}/net/net_turn.c)
target_include_directories(test_net_turn PRIVATE ${GEKKONET}/include)
target_compile_options(test_net_turn PRIVATE -std=gnu11 -O1 -g -Wall -Wextra ${NET_SAN})
if(WIN32)
    target_link_libraries(test_net_turn PRIVATE ws2_32)
endif()
# libchdr, for an image in a CHD (MAME's arcade DVD), with the decoders it carries
set(CHDR ${PORT}/ext/libchdr)
file(GLOB CHDR_SOURCES ${CHDR}/src/*.c)
add_library(chdr STATIC ${CHDR_SOURCES} ${CHDR}/deps/lzma-26.02/src/LzmaDec.c ${CHDR}/deps/miniz-3.1.2/miniz.c
    ${CHDR}/deps/zstd-1.5.7/zstddeclib.c)
target_include_directories(chdr PUBLIC ${CHDR}/include
                           PRIVATE ${CHDR}/deps/lzma-26.02/include ${CHDR}/deps/miniz-3.1.2 ${CHDR}/deps/zstd-1.5.7)
target_compile_options(chdr PRIVATE -O2 -w)
list(PREPEND HOST_LIBS chdr)
if(WIN32)
    set(LOBBY_LIBS winhttp)
    set(NET_LIBS gekkonet monocypher ws2_32 iphlpapi -static-libstdc++ -static-libgcc
                 -Wl,-Bstatic -lstdc++ -lwinpthread -Wl,-Bdynamic)     # (whole, winpthread brings its own VERSIONINFO)
else()
    set(LOBBY_LIBS ${CMAKE_DL_LIBS})
    set(NET_LIBS gekkonet monocypher Threads::Threads -static-libstdc++)
endif()

# the front end's, in each program and the launcher: cfj.cfg and the menu's font and look (port/front, every
# platform's), the versions and the start screen (port/pc)
set(FRONT_SOURCES ${PORT}/front/front_config.c ${PORT}/front/menu_font.c ${PORT}/front/menu_look.c
                  ${PORT}/front/menu_words.c ${PORT}/pc/pc_start.c ${PORT}/pc/pc_screen.c)
# the online lobby's client (NETPLAY.md): the PC's and the MiSTer's
set(LOBBY_SOURCES ${PORT}/net/lobby.c ${PORT}/net/lobby_link.c ${PORT}/net/lobby_report.c ${PORT}/net/net_opts.c
                  ${PORT}/net/net_stats.c ${PORT}/net/qr.c ${PORT}/front/lobby_view.c)
set(CFJ_VERSION "" CACHE STRING "the release's version (0.9.0), for the update check; none in a test build")
if(CFJ_VERSION)
    set(FRONT_DEFINES CFJ_VERSION_STR="${CFJ_VERSION}")
endif()
# the release key's public half (tools/mister/update_key.pub), which an update's signature is checked against: the PC's
# (port/pc/update_install.c) and the MiSTer's (cfj_verify). CFJ_UPDATE_KEY_FILE: another key's file, for tests
set(CFJ_UPDATE_KEY_FILE ${CMAKE_SOURCE_DIR}/tools/mister/update_key.pub CACHE FILEPATH "the key updates are checked with")
get_filename_component(key_file "${CFJ_UPDATE_KEY_FILE}" ABSOLUTE)
if(NOT key_file STREQUAL "${CMAKE_SOURCE_DIR}/tools/mister/update_key.pub")
    message(WARNING "updates are checked with ${key_file}, not the release key: this build takes only packages signed "
                    "with that key. Never release it.")
endif()
file(STRINGS ${key_file} UPDATE_KEY REGEX "^[0-9a-f]+$")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${key_file})
string(LENGTH "${UPDATE_KEY}" len)
if(NOT UPDATE_KEY MATCHES "^[0-9a-f]+$" OR NOT len EQUAL 64)
    message(FATAL_ERROR "${key_file}: one key, 64 hex digits, on a line of its own")
endif()

# the icon and the version that Explorer shows of a Windows program (port/pc/cfj.rc.in): TARGET's file is NAME.exe
if(WIN32)
    enable_language(RC)
    # (without the C compiler's options, which windres hasn't)
    set(CMAKE_RC_COMPILE_OBJECT "<CMAKE_RC_COMPILER> -O coff <SOURCE> <OBJECT>")
    set(windows_arcade "Capcom Fighting Jam port (arcade version)")
    set(windows_us "Capcom Fighting Evolution port (US PS2 version)")
    set(windows_jp "Capcom Fighting Jam port (Japanese PS2 version)")
    set(windows_eu "Capcom Fighting Evolution port (European PS2 version)")
endif()
function(windows_resource target name description)
    if(NOT WIN32)
        return()
    endif()
    set(RC_NAME ${name})
    set(RC_DESCRIPTION "${description}")
    set(RC_VERSION "${CFJ_VERSION}")
    set(RC_V1 0)
    set(RC_V2 0)
    set(RC_V3 0)
    if(CFJ_VERSION MATCHES "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?")
        set(RC_V1 ${CMAKE_MATCH_1})
        set(RC_V2 ${CMAKE_MATCH_2})
        if(CMAKE_MATCH_4)
            set(RC_V3 ${CMAKE_MATCH_4})
        endif()
    elseif(CFJ_VERSION STREQUAL "")
        set(RC_VERSION "test build")
    endif()
    set(rc ${CMAKE_BINARY_DIR}/gen/${target}.rc)
    configure_file(${PORT}/pc/cfj.rc.in ${rc} @ONLY)
    target_sources(${target} PRIVATE ${rc})
    set_property(SOURCE ${rc} TARGET_DIRECTORY ${target} APPEND PROPERTY OBJECT_DEPENDS ${PORT}/data/art/cfj.ico)
endfunction()

if(WIN32)
    set(FRONT_LIBS winhttp ws2_32)
    list(APPEND FRONT_SOURCES ${PORT}/pc/pad_fix.c)
else()
    set(FRONT_LIBS dl pthread)
endif()

# the MiSTer's GPU core's SDK, for the MiSTer's program (port/mister): its folder
set(CFJ_GPU_SDK "" CACHE PATH "the MiSTer GPU core's SDK (its include/ and lib/), for cfj_mister_*")

# SDL3, for the PC's front end; without it only the headless programs are built
if(NOT NINTENDO_3DS AND NOT PSP)
    find_package(SDL3 CONFIG QUIET)
endif()

# the bounds of the game's data (objects of their own: CMake links a target's sources before the objects it's given)
add_library(game_begin OBJECT ${PORT}/game/game_begin.c)
add_library(game_end OBJECT ${PORT}/game/game_end.c)
target_compile_options(game_begin PRIVATE -fno-common)
target_compile_options(game_end PRIVATE -fno-common)

# the 3DS's programs (port/ctr): cfj_arcade and cfj_us, each as a 3dsx, and as a CIA and a cxi when makerom and
# bannertool are given (CTR_MAKEROM, CTR_BANNERTOOL). OLD_3DS_TEST makes the Old 3DS's test build (its own title,
# the Old 3DS's memory and speed); CFJ_TEST_RUN, the hands-free test build (its own title, playing its route for
# that many seconds with the profiler on, then ending: main_3ds.c); CTR_TARGETS_FULL, targets at the GS's size (a test
# build's, to time against the screen-sized ones: ctr_gpu.c)
if(NINTENDO_3DS)
    option(OLD_3DS_TEST "3DS: the Old 3DS test build" OFF)
    option(CTR_TARGETS_FULL "3DS: targets at the GS's size, not the screen's (a test build's)" OFF)
    set(CFJ_TEST_RUN 0 CACHE STRING "3DS: the hands-free test build's seconds (0: not one)")
    set(CFJ_TEST_NAME "" CACHE STRING "3DS: a hands-free test build's name beside others (its title's last word, its log's and id's own)")
    set(CFJ_TEST_ID 2 CACHE STRING "3DS: a hands-free test build's id after the program's (2; the Old 3DS one's 1 more)")
    set(SHADERS ${CMAKE_BINARY_DIR}/shaders)
    add_custom_command(OUTPUT ${SHADERS}/ctr_video_shbin.h
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADERS}
        COMMAND ${CTR_PICASSO} -o ${SHADERS}/ctr_video.shbin ${PORT}/ctr/ctr_video.v.pica
        COMMAND ${CMAKE_COMMAND} -DIN=${SHADERS}/ctr_video.shbin -DOUT=${SHADERS}/ctr_video_shbin.h
                -DNAME=ctr_video_shbin -P ${PORT}/cmake/3ds-bin2c.cmake
        DEPENDS ${PORT}/ctr/ctr_video.v.pica ${PORT}/cmake/3ds-bin2c.cmake
        COMMENT "Assembling the 3DS's shader")
endif()
function(ctr_program program defines stubs)
    if(program STREQUAL us)
        set(title "Capcom Fighting Evolution")
        set(id 0xCF1B0)
        set(code CFJU)
    else()
        set(title "Capcom Fighting Jam")
        set(id 0xCF1A0)
        set(code CFJA)
    endif()
    if(OLD_3DS_TEST)
        math(EXPR id "${id} + 1" OUTPUT_FORMAT HEXADECIMAL)
        set(mode -DMODE_EXT=Legacy -DCPU_SPEED=268MHz -DL2_CACHE=false)
        set(description "Old 3DS test build")
    else()
        set(mode -DMODE_EXT=124MB -DCPU_SPEED=804MHz -DL2_CACHE=true)
        set(description "The ${program} program")
    endif()
    if(CFJ_TEST_RUN)
        math(EXPR id "${id} + ${CFJ_TEST_ID}" OUTPUT_FORMAT HEXADECIMAL)
        set(title "${title} test")
        if(NOT CFJ_TEST_NAME STREQUAL "")
            set(title "${title} ${CFJ_TEST_NAME}")
        endif()
        if(OLD_3DS_TEST)
            set(title "${title} Old 3DS")
        endif()
        set(description "A test run: plays by itself, then ends")
    endif()
    set(target cfj_${program})
    set(sources ${PORT}/ctr/main_3ds.c ${PORT}/ctr/ctr_video.c ${PORT}/ctr/ctr_audio.c ${PORT}/ctr/ctr_gpu.c
                ${PORT}/ctr/ctr_menu.c ${PORT}/ctr/ctr_save.c ${gpu_side} ${PORT}/gpu/gpu_draw.c
                ${PORT}/front/front_config.c ${PORT}/front/menu.c ${PORT}/front/menu_font.c ${PORT}/front/menu_look.c
                ${PORT}/front/menu_words.c ${SHADERS}/ctr_video_shbin.h)
    add_executable(${target} ${sources} ${stubs} $<TARGET_OBJECTS:game_begin> $<TARGET_OBJECTS:game_${program}>
                   $<TARGET_OBJECTS:render_${program}_${CFJ_RENDER}> $<TARGET_OBJECTS:game_end> ${host_objects})
    set_source_files_properties(${sources} TARGET_DIRECTORY ${target} PROPERTIES COMPILE_OPTIONS "${PORT_OPTIONS}")
    target_compile_definitions(${target} PRIVATE ${defines} GPU_TARGET_H=512 GPU_SCALE_MAX=1)
    if(OLD_3DS_TEST)
        target_compile_definitions(${target} PRIVATE OLD_3DS_TEST=1)
    endif()
    if(CTR_TARGETS_FULL)
        target_compile_definitions(${target} PRIVATE CTR_TARGETS_FULL=1)
    endif()
    if(CFJ_TEST_RUN)
        target_compile_definitions(${target} PRIVATE CFJ_TEST_RUN=${CFJ_TEST_RUN})
        if(NOT CFJ_TEST_NAME STREQUAL "")
            target_compile_definitions(${target} PRIVATE "CFJ_TEST_TAG=\"_${CFJ_TEST_NAME}\"")
        endif()
    endif()
    target_include_directories(${target} PRIVATE ${PORT}/ctr ${PORT}/game ${PORT}/gs ${PORT}/gpu ${PORT}/snd ${PORT}/front
                               ${PORT}/sys ${SHADERS})
    target_link_libraries(${target} PRIVATE chdr citro3d ctru m)
    target_link_options(${target} PRIVATE -Wl,--no-enum-size-warning)
    set(art ${CMAKE_BINARY_DIR}/art_${program})
    make_art(ctr-icon ${art}/icon.png)
    make_art(ctr-banner ${art}/banner.png)
    make_art(ctr-wav ${art}/banner.wav)
    file(READ ${PORT}/ctr/cia/cfj.rsf rsf)
    file(WRITE ${art}/${target}.rsf "${rsf}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PORT}/ctr/cia/cfj.rsf)
    ctr_create_3dsx(${target} "${title}" "${description}" ${art}/icon.png)
    ctr_create_cia(${target} "${title}" "${description}" ${art} ${art}/icon.png -DTITLE=${target}
                   -DPRODUCT_CODE=CTR-H-${code} -DUNIQUE_ID=${id} ${mode})
    # the CIA's inputs for tools/ctr/package.sh, where makerom runs apart from devkitPro: its title, description,
    # author and makerom's -D options, a line each
    string(REPLACE ";" " " defs "-DTITLE=${target};-DPRODUCT_CODE=CTR-H-${code};-DUNIQUE_ID=${id};${mode}")
    file(WRITE ${art}/cia.txt "${title}\n${description}\n${CTR_AUTHOR}\n${defs}\n")
endfunction()


# the PSP's programs (port/psp): each version's EBOOT.PBP in build/psp_NAME, for ms0:/PSP/GAME/cfj_NAME
function(psp_program program defines stubs)
    set(target cfj_${program})
    set(sources ${PORT}/psp/main_psp.c ${PORT}/psp/psp_video.c ${PORT}/psp/psp_audio.c ${PORT}/psp/psp_gu.c
                ${PORT}/psp/psp_crash.c
                ${PORT}/psp/psp_menu.c ${gpu_side} ${PORT}/gpu/gpu_draw.c ${PORT}/front/front_config.c
                ${PORT}/front/menu.c ${PORT}/front/menu_font.c ${PORT}/front/menu_look.c
                ${PORT}/front/menu_words.c)
    add_executable(${target} ${sources} ${stubs} $<TARGET_OBJECTS:game_begin> $<TARGET_OBJECTS:game_${program}>
                   $<TARGET_OBJECTS:render_${program}_${CFJ_RENDER}> $<TARGET_OBJECTS:game_end> ${host_objects})
    set_source_files_properties(${sources} TARGET_DIRECTORY ${target} PROPERTIES COMPILE_OPTIONS "${PORT_OPTIONS}")
    # (the GE's targets are the screen's; gpu_gs.c's 504 rows at the GS's pixels, past a frame's 448 and no
    # texture's height, psp_gu.c's tell between them)
    target_compile_definitions(${target} PRIVATE ${defines} GPU_TARGET_H=504 GPU_SCALE_MAX=1)
    # (the build's name in its log is build_id.h's, as the profiler's)
    target_compile_options(${target} PRIVATE "SHELL:-iquote ${CMAKE_BINARY_DIR}/gen")
    add_dependencies(${target} build_id)
    target_include_directories(${target} PRIVATE ${PORT}/psp ${PORT}/game ${PORT}/gs ${PORT}/gpu ${PORT}/snd
                                                 ${PORT}/front ${PORT}/sys)
    target_link_libraries(${target} PRIVATE pspgu pspge pspdisplay pspctrl psppower pspaudio pspdebug
                          pspkubridge pspsystemctrl_user ${HOST_LIBS})
    target_link_options(${target} PRIVATE -Wl,-Map=${CMAKE_BINARY_DIR}/${target}.map)
    # the XMB's title (pack-pbp's command line takes no brackets); the whole of a 64 MB model's memory (MEMSIZE=1)
    set(title_arcade "Capcom Fighting Jam - arcade")
    set(title_us "Capcom Fighting Evolution - US")
    set(title_jp "Capcom Fighting Jam - Japan")
    set(title_eu "Capcom Fighting Evolution - Europe")
    create_pbp_file(TARGET ${target} TITLE "${title_${program}}" VERSION 01.00 MEMSIZE 1
                    OUTPUT_DIR ${CMAKE_BINARY_DIR}/psp_${program})
endfunction()

# each program's defines, and the sound banks' places in it (port/tools/cut_table.py); a PS2 program's on its disc
set(defines_arcade CFJ_ARCADE)
set(defines_us TARGET_PS2 TARGET_OVERSEAS TARGET_US CFJ_US CFJ_DISC_PROGRAM="SLUS_209.50")
set(defines_jp TARGET_PS2 TARGET_JP CFJ_JP CFJ_DISC_PROGRAM="SLPM_657.94")
set(defines_eu TARGET_PS2 TARGET_OVERSEAS TARGET_EU CFJ_EU CFJ_DISC_PROGRAM="SLES_528.54")
set(cutdata_arcade ${CFJ_DECOMP}/config/cutdata.txt)
set(cutdata_us ${CFJ_DECOMP}/config/ps2us/cutdata.txt)
set(cutdata_jp ${CFJ_DECOMP}/config/ps2jp/cutdata.txt)
set(cutdata_eu ${CFJ_DECOMP}/config/ps2eu/cutdata.txt)
foreach(program ${programs})
    set(defines ${defines_${program}})
    set(cutdata ${cutdata_${program}})
    set(cut_table ${CMAKE_BINARY_DIR}/cut_table_${program}.c)
    add_custom_command(OUTPUT ${cut_table}
        COMMAND ${Python3_EXECUTABLE} -I ${PORT}/tools/cut_table.py ${cutdata} ${cut_table}
        DEPENDS ${cutdata} ${PORT}/tools/cut_table.py VERBATIM)
    set(sources ${HOST_SOURCES} ${CORO} ${cut_table})
    if(program STREQUAL arcade)
        list(APPEND sources ${PORT}/game/namco_host.c)
    endif()
    add_library(host_${program} OBJECT ${sources})
    add_library(hostgs_${program} OBJECT ${HOST_GS_SOURCES})
    # the direct programs' host: the same sources without the GS's side
    add_library(host_direct_${program} OBJECT ${sources} ${HOST_DIRECT_SOURCES})
    target_compile_definitions(host_direct_${program} PRIVATE CFJ_NO_GS)
    set_target_properties(host_direct_${program} PROPERTIES EXCLUDE_FROM_ALL ON)
    foreach(lib host_${program} hostgs_${program} host_direct_${program})
        add_dependencies(${lib} game_id build_id)
        target_compile_options(${lib} PRIVATE ${PORT_OPTIONS})
        target_compile_definitions(${lib} PRIVATE ${defines})
        target_include_directories(${lib} PRIVATE ${PORT}/include ${PORT}/sys ${PORT}/game ${PORT}/gs ${PORT}/snd
                                   ${PORT}/native ${PORT}/gpu ${PORT}/state ${PORT}/ext/pl_mpeg ${PORT}/net
                                   ${PORT}/front ${GEKKONET}/include ${PORT}/ext/monocypher ${CHDR}/include)
        target_compile_definitions(${lib} PRIVATE GEKKONET_STATIC)
        target_compile_options(${lib} PRIVATE "SHELL:-iquote ${CMAKE_BINARY_DIR}/gen"
                               "SHELL:-iquote ${CFJ_DECOMP}/include")
    endforeach()
    # the host's objects a program links: the GS's side's too, or the direct programs' without it
    set(host_objects $<TARGET_OBJECTS:host_${program}> $<TARGET_OBJECTS:hostgs_${program}>)
    set(direct_objects $<TARGET_OBJECTS:host_direct_${program}>)
    # (whose names the stubs aren't made for: the MiSTer's build has the direct programs alone)
    set(stub_libs host_${program} hostgs_${program})
    set(stub_objects ${host_objects})
    if(CFJ_GPU_SDK)
        set(stub_libs host_direct_${program})
        set(stub_objects ${direct_objects})
    endif()
    if(WIN32)
        set(underscore --underscore)
    else()
        set(underscore)
    endif()
    # the objects' lists in files: a Windows command line can't hold them
    file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/objects_host_${program}.txt
         CONTENT "$<JOIN:${stub_objects},\n>\n")
    foreach(r ${CFJ_RENDERS})
        if(r STREQUAL CFJ_RENDER)
            set(suffix)
        else()
            set(suffix _${r})
        endif()
        # the GPU side: the exact path's GS memory and targets (gpu_gs.c), or the native renderer's (native_gs.c)
        if(r STREQUAL native)
            set(gpu_side ${PORT}/native/native_gs.c)
        else()
            set(gpu_side ${PORT}/gpu/gpu_gs.c)
        endif()
        # the game's objects between game_begin and game_end, the bounds of its data for the state's checksum
        set(game_objects $<TARGET_OBJECTS:game_begin> $<TARGET_OBJECTS:game_${program}>
                         $<TARGET_OBJECTS:render_${program}_${r}> $<TARGET_OBJECTS:game_end>)
        # what the game uses and no one defines yet: a stub each (port/tools/gen_stubs.py)
        set(stubs ${CMAKE_BINARY_DIR}/stubs_${program}${suffix}.c)
        set(list "$<JOIN:$<TARGET_OBJECTS:game_${program}>,\n>\n$<JOIN:$<TARGET_OBJECTS:render_${program}_${r}>,\n>\n")
        file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/objects_game_${program}${suffix}.txt CONTENT "${list}")
        add_custom_command(OUTPUT ${stubs}
            COMMAND ${Python3_EXECUTABLE} -I ${PORT}/tools/gen_stubs.py ${CMAKE_NM} ${stubs} ${underscore}
                    --list=${CMAKE_BINARY_DIR}/stubs_${program}${suffix}.txt --data=${PORT}/data/replaced_data.txt
                    @${CMAKE_BINARY_DIR}/objects_game_${program}${suffix}.txt --
                    @${CMAKE_BINARY_DIR}/objects_host_${program}.txt
            DEPENDS game_${program} render_${program}_${r} ${stub_libs}
                    $<TARGET_OBJECTS:game_${program}> $<TARGET_OBJECTS:render_${program}_${r}> ${stub_objects}
                    ${PORT}/tools/gen_stubs.py
            COMMAND_EXPAND_LISTS VERBATIM)
        if(NINTENDO_3DS)
            ctr_program(${program} "${defines}" ${stubs})
            continue()
        endif()
        if(PSP)
            psp_program(${program} "${defines}" ${stubs})
            continue()
        endif()
        set(headless cfj_headless_${program}${suffix})
        set(headless_sources ${PORT}/game/headless.c ${PORT}/front/front_config.c ${gpu_side}
                             ${PORT}/gpu/gpu_draw.c ${PORT}/gpu/gpu_rec.c)
        add_executable(${headless} ${headless_sources} ${stubs} ${game_objects} ${host_objects})
        set_source_files_properties(${headless_sources}
                                    TARGET_DIRECTORY ${headless} PROPERTIES COMPILE_OPTIONS "${PORT_OPTIONS}")
        target_include_directories(${headless} PRIVATE ${PORT}/game ${PORT}/gs ${PORT}/gpu ${PORT}/front ${PORT}/net)
        target_compile_options(${headless} PRIVATE -w)
        target_link_libraries(${headless} PRIVATE ${HOST_LIBS} ${NET_LIBS})
        if(WIN32)
            # the image at its own base, so that the game's pointers, and its state's checksum, are the same each run
            target_link_options(${headless} PRIVATE -Wl,--disable-dynamicbase)
        endif()
        if(CFJ_STATE_TRACE)
            target_link_options(${headless} PRIVATE ${TRACE_LINK})
        endif()
        # the direct path's test program (EXCISED.md): the native renderer's, its markers' commands run by
        # native_direct.c, the MiSTer's way
        if(r STREQUAL native)
            set(direct cfj_headless_${program}_direct)
            set(direct_sources ${headless_sources} ${PORT}/native/native_direct.c)
            add_executable(${direct} ${direct_sources} ${stubs} ${game_objects} ${direct_objects})
            set_source_files_properties(${direct_sources}
                                        TARGET_DIRECTORY ${direct} PROPERTIES COMPILE_OPTIONS "${PORT_OPTIONS}")
            target_compile_definitions(${direct} PRIVATE CFJ_NO_GS)
            target_include_directories(${direct} PRIVATE ${PORT}/game ${PORT}/gs ${PORT}/gpu ${PORT}/front ${PORT}/net)
            target_link_libraries(${direct} PRIVATE ${HOST_LIBS} ${NET_LIBS})
            if(WIN32)
                target_link_options(${direct} PRIVATE -Wl,--disable-dynamicbase)
            endif()
        endif()
        # the PC's program (port/pc): a window, the GPU renderer (port/gpu), the sound, the front end
        if(SDL3_FOUND)
            set(pc cfj_${program}${suffix})
            set(pc_sources ${PORT}/pc/pc_main.c ${PORT}/pc/pc_audio.c ${PORT}/pc/pc_save.c ${gpu_side}
                           ${PORT}/gpu/gpu_draw.c ${PORT}/gpu/gpu_sdl.c ${PORT}/gpu/gpu_gl.c ${PORT}/gpu/gpu_gl1.c
                           ${FRONT_SOURCES} ${PORT}/front/menu.c ${PORT}/front/osc.c ${PORT}/pc/pc_front.c
                           ${PORT}/pc/pc_input.c ${PORT}/pc/pc_menu.c
                           ${PORT}/pc/pc_layer_gl.c ${PORT}/pc/update_check.c
                           ${PORT}/pc/update_install.c
                           ${PORT}/pc/pc_net.c ${PORT}/pc/pc_netpage.c ${LOBBY_SOURCES})
            add_executable(${pc} ${pc_sources} ${stubs} ${game_objects} ${host_objects})
            set_source_files_properties(${pc_sources} TARGET_DIRECTORY ${pc}
                                        PROPERTIES COMPILE_OPTIONS "${PORT_OPTIONS}")
            target_compile_definitions(${pc} PRIVATE ${defines} ${FRONT_DEFINES} CFJ_PC_RENDER="${r}"
                                       CFJ_UPDATE_KEY="${UPDATE_KEY}")
            if(r STREQUAL exact AND NOT r STREQUAL CFJ_RENDER)
                # (in an exact folder, as the package has it: pc_start.c finds it there)
                set_target_properties(${pc} PROPERTIES OUTPUT_NAME cfj_${program}
                                      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/exact)
            endif()
            target_include_directories(${pc} PRIVATE ${PORT}/game ${PORT}/gs ${PORT}/gpu ${PORT}/snd ${PORT}/front
                                       ${PORT}/pc ${PORT}/net ${PORT}/sys ${PORT}/ext/monocypher
                                       ${CHDR}/deps/miniz-3.1.2)
            target_link_libraries(${pc} PRIVATE SDL3::SDL3 ${HOST_LIBS} ${FRONT_LIBS} ${NET_LIBS} ${LOBBY_LIBS})
            if(WIN32)
                target_link_options(${pc} PRIVATE -Wl,--disable-dynamicbase -mwindows)
            endif()
            windows_resource(${pc} cfj_${program} "${windows_${program}}")
            if(CFJ_STATE_TRACE)
                target_link_options(${pc} PRIVATE ${TRACE_LINK})
            endif()
        endif()
        # the MiSTer's program (port/mister), on its GPU core: built against the core's SDK (its SDL2 and OpenGL
        # 1.4), run with the libraries of the copy the player installed
        if(CFJ_GPU_SDK AND r STREQUAL CFJ_RENDER)
            set(mister_sources ${PORT}/mister/main_mister.c ${PORT}/mister/mister_menu.c ${PORT}/mister/mister_audio.c
                               ${PORT}/mister/mister_frames.c ${PORT}/mister/mister_sched.c ${PORT}/mister/mister_log.c
                               ${PORT}/mister/mister_save.c ${PORT}/mister/mister_hold.c
                               ${PORT}/mister/mister_movie.c
                               ${PORT}/mister/mister_watch.c ${PORT}/mister/mister_osd.c ${PORT}/mister/mister_net.c
                               ${PORT}/mister/mister_lobby.c
                               ${gpu_side} ${PORT}/native/native_direct.c ${PORT}/gpu/gpu_draw.c ${PORT}/gpu/gpu_gl1.c
                               ${PORT}/front/front_config.c ${PORT}/front/menu.c ${PORT}/front/menu_font.c
                               ${PORT}/front/menu_look.c ${PORT}/front/menu_words.c ${LOBBY_SOURCES})
            add_executable(cfj_mister_${program} ${mister_sources} ${stubs} ${game_objects} ${direct_objects})
            set_source_files_properties(${mister_sources} TARGET_DIRECTORY cfj_mister_${program}
                                        PROPERTIES COMPILE_OPTIONS "${PORT_OPTIONS}")
            target_compile_definitions(cfj_mister_${program} PRIVATE ${defines} ${FRONT_DEFINES} CFJ_NO_GS CFJ_MISTER)
            target_include_directories(cfj_mister_${program} PRIVATE ${PORT}/game ${PORT}/gs ${PORT}/gpu ${PORT}/snd
                                       ${PORT}/front ${PORT}/sys ${PORT}/net ${PORT}/mister
                                       ${CMAKE_CURRENT_SOURCE_DIR}/tools/mister/agpl/wrapper ${CFJ_GPU_SDK}/include/SDL2)
            target_link_libraries(cfj_mister_${program} PRIVATE ${CFJ_GPU_SDK}/lib/libSDL2-2.0.so.0 ${HOST_LIBS}
                                  ${NET_LIBS} dl)
            # no run path into the build's SDK: cfj-pinedra.sh names the installed core's libraries
            set_target_properties(cfj_mister_${program} PROPERTIES SKIP_BUILD_RPATH ON)
        endif()
    endforeach()
endforeach()

# the MiSTer's cfj_verify: a download's signature checked against the release key before cfj_setup.sh --update unpacks
# it
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^arm")
    add_executable(cfj_verify ${PORT}/mister/update_verify.c ${PORT}/ext/monocypher/monocypher.c)
    target_compile_options(cfj_verify PRIVATE -std=gnu11 -O2 -Wall)
    # (Monocypher's own warnings off, as in its library: a profile-guided build finds one that can't happen)
    set_source_files_properties(${PORT}/ext/monocypher/monocypher.c TARGET_DIRECTORY cfj_verify PROPERTIES
                                COMPILE_OPTIONS -w)
    target_include_directories(cfj_verify PRIVATE ${PORT}/ext/monocypher ${PORT}/front)
    target_compile_definitions(cfj_verify PRIVATE CFJ_UPDATE_KEY="${UPDATE_KEY}")
endif()

# the launcher, cfj: the version cfj.cfg names, or the start screen's choice
if(SDL3_FOUND)
    set(launch_sources ${PORT}/pc/pc_launch.c ${FRONT_SOURCES} ${PORT}/game/host_save.c)
    add_executable(cfj ${launch_sources})
    set_source_files_properties(${launch_sources} TARGET_DIRECTORY cfj PROPERTIES COMPILE_OPTIONS "${PORT_OPTIONS}")
    target_compile_definitions(cfj PRIVATE ${FRONT_DEFINES})
    target_include_directories(cfj PRIVATE ${PORT}/game ${PORT}/front ${PORT}/pc)
    target_link_libraries(cfj PRIVATE SDL3::SDL3)
    if(WIN32)
        target_link_options(cfj PRIVATE -mwindows)
    endif()
    windows_resource(cfj cfj "Capcom Fighting Jam port (launcher)")
endif()

# the licenses a package carries: the port's (the tree's LICENSE, in a work tree its public/LICENSE) as LICENSE.txt,
# and in licenses/ those of the libraries linked in (the Linux AppImage's libxkbcommon's: tools/linux/package.sh)
set(LICENSES ${CMAKE_BINARY_DIR}/licenses)
if(EXISTS ${CFJ_DECOMP}/LICENSE)
    configure_file(${CFJ_DECOMP}/LICENSE ${CMAKE_BINARY_DIR}/LICENSE.txt COPYONLY)
elseif(EXISTS ${CFJ_DECOMP}/public/LICENSE)
    configure_file(${CFJ_DECOMP}/public/LICENSE ${CMAKE_BINARY_DIR}/LICENSE.txt COPYONLY)
else()
    message(FATAL_ERROR "no LICENSE in ${CFJ_DECOMP}")
endif()
foreach(pair libchdr.txt=${CHDR}/LICENSE.txt lzma.txt=${CHDR}/deps/lzma-26.02/LICENSE
             miniz.txt=${CHDR}/deps/miniz-3.1.2/LICENSE zstd.txt=${CHDR}/deps/zstd-1.5.7/LICENSE
             pl_mpeg.txt=${PORT}/ext/pl_mpeg/LICENSE gekkonet.txt=${PORT}/ext/gekkonet/LICENSE
             zpp_bits.txt=${PORT}/ext/gekkonet/thirdparty/zpp/LICENSE monocypher.md=${PORT}/ext/monocypher/LICENCE.md)
    string(REPLACE "=" ";" pair "${pair}")
    list(GET pair 0 name)
    list(GET pair 1 file)
    configure_file(${file} ${LICENSES}/${name} COPYONLY)
endforeach()
if(PSP)
    # pspdev's own: PSPSDK (BSD), newlib, pthread-embedded (LGPL 2 or later; the programs' source is public)
    foreach(pair pspsdk.txt=pspsdk/LICENSE newlib.txt=newlib/COPYING.NEWLIB
                 pthread-embedded.txt=pthread-embedded/COPYING.LIB)
        string(REPLACE "=" ";" pair "${pair}")
        list(GET pair 0 name)
        list(GET pair 1 file)
        if(NOT EXISTS $ENV{PSPDEV}/psp/share/licenses/${file})
            message(FATAL_ERROR "no ${file} in $ENV{PSPDEV}/psp/share/licenses")
        endif()
        configure_file($ENV{PSPDEV}/psp/share/licenses/${file} ${LICENSES}/${name} COPYONLY)
    endforeach()
endif()
if(MINGW)
    # winpthreads, linked in (NET_LIBS)
    get_filename_component(MINGW_BIN ${CMAKE_C_COMPILER} DIRECTORY)
    find_file(WINPTHREADS_LICENSE COPYING HINTS ${MINGW_BIN}/../share/licenses/libwinpthread
              ${MINGW_BIN}/../share/licenses/winpthreads NO_CACHE NO_DEFAULT_PATH)
    if(NOT WINPTHREADS_LICENSE)
        message(FATAL_ERROR "no winpthreads license (share/licenses/libwinpthread/COPYING beside ${MINGW_BIN})")
    endif()
    configure_file(${WINPTHREADS_LICENSE} ${LICENSES}/winpthreads.txt COPYONLY)
endif()
if(SDL3_FOUND)
    find_file(SDL3_LICENSE LICENSE.txt HINTS ${SDL3_DIR}/../../../share/licenses/SDL3 NO_CACHE NO_DEFAULT_PATH)
    if(NOT SDL3_LICENSE)
        message(FATAL_ERROR "no SDL3 license (share/licenses/SDL3/LICENSE.txt beside ${SDL3_DIR})")
    endif()
    configure_file(${SDL3_LICENSE} ${LICENSES}/SDL3.txt COPYONLY)
endif()

# cmake --install BUILD --prefix FOLDER: the launcher, the versions' programs and SDL beside them (on Linux SDL's .so,
# found through RUNPATH $ORIGIN); no cfj.cfg, which the launcher makes, so a release unpacked over a folder never
# replaces a player's
if(SDL3_FOUND)
    set(INSTALL_TARGETS cfj)
    set(EXACT_TARGETS)
    foreach(program ${programs})
        list(APPEND INSTALL_TARGETS cfj_${program})
        if(CFJ_RENDER STREQUAL native AND CFJ_RENDER_BOTH)
            list(APPEND EXACT_TARGETS cfj_${program}_exact)
        endif()
    endforeach()
    install(TARGETS ${INSTALL_TARGETS} RUNTIME DESTINATION .)
    # the exact renderer's programs in a folder of their own, named as the native ones (beside SDL on Windows; on
    # Linux they find it in the folder above)
    if(EXACT_TARGETS)
        install(TARGETS ${EXACT_TARGETS} RUNTIME DESTINATION exact)
    endif()
    if(TARGET SDL3::SDL3-shared)
        get_target_property(SDL_CONFIGS SDL3::SDL3-shared IMPORTED_CONFIGURATIONS)
        list(GET SDL_CONFIGS 0 SDL_CONFIG)
        if(WIN32)
            get_target_property(SDL_SO SDL3::SDL3-shared IMPORTED_LOCATION_${SDL_CONFIG})
            install(FILES ${SDL_SO} DESTINATION .)
            if(EXACT_TARGETS)
                install(FILES ${SDL_SO} DESTINATION exact)
            endif()
        else()
            set_target_properties(${INSTALL_TARGETS} PROPERTIES INSTALL_RPATH "$ORIGIN")
            if(EXACT_TARGETS)
                set_target_properties(${EXACT_TARGETS} PROPERTIES INSTALL_RPATH "$ORIGIN/..")
            endif()
            get_target_property(SDL_SO SDL3::SDL3-shared IMPORTED_LOCATION_${SDL_CONFIG})
            get_target_property(SDL_SONAME SDL3::SDL3-shared IMPORTED_SONAME_${SDL_CONFIG})
            install(FILES ${SDL_SO} DESTINATION . RENAME ${SDL_SONAME})
        endif()
    endif()
    # what a player reads, and the licenses
    install(FILES ${CMAKE_SOURCE_DIR}/docs/PLAYING.md ${CMAKE_SOURCE_DIR}/docs/NETPLAY.md ${CMAKE_SOURCE_DIR}/NOTICE.md
                  ${CMAKE_BINARY_DIR}/LICENSE.txt DESTINATION .)
    install(DIRECTORY ${LICENSES} DESTINATION .)
endif()
