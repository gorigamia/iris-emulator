cmake_minimum_required(VERSION 3.18)
project(IrisEmulator VERSION 0.2 LANGUAGES CXX C)
set(CMAKE_INSTALL_BINDIR ".")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Dependencies ──────────────────────────────────────────────────────────
find_package(SDL2 CONFIG REQUIRED HINTS "${CMAKE_SOURCE_DIR}/build/deps/SDL2-2.30.9/cmake")
list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/build/deps/Qt/6.8.3/msvc2022_64")
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network)

if(MSVC)
    get_target_property(SDL2_INCLUDES SDL2::SDL2 INTERFACE_INCLUDE_DIRECTORIES)
    if(SDL2_INCLUDES)
        list(FILTER SDL2_INCLUDES EXCLUDE REGEX ".*/ucrt64/include$")
        list(FILTER SDL2_INCLUDES EXCLUDE REGEX ".*/msys64/usr/include$")
        set_target_properties(SDL2::SDL2 PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${SDL2_INCLUDES}")
    endif()
endif()

# ── Virtual Jaguar RX core (REFERENCE 1 - Stable) ─────────────────────────
set(JAG_DIR "${CMAKE_SOURCE_DIR}/third_party/virtualjaguar-rx/src")
file(GLOB JAG_SRC "${JAG_DIR}/*.cpp")
list(FILTER JAG_SRC EXCLUDE REGEX ".*/debugger/.*")
list(FILTER JAG_SRC EXCLUDE REGEX ".*/gui/.*")
list(FILTER JAG_SRC EXCLUDE REGEX ".*/(file|settings)[.]cpp$")
set(M68K_SRC
    "${JAG_DIR}/m68000/m68kinterface.c"
    "${JAG_DIR}/m68000/cpuextra.c"
    "${JAG_DIR}/m68000/readcpu.c"
    "${JAG_DIR}/m68000/m68kdasm.c"
    "${JAG_DIR}/m68000/obj/cpuemu.c"
    "${JAG_DIR}/m68000/obj/cpustbl.c"
    "${JAG_DIR}/m68000/obj/cpudefs.c"
)
if(MSVC)
    set_source_files_properties(${JAG_SRC} PROPERTIES
        COMPILE_OPTIONS "/Zc:strictStrings-;/wd4996;/wd4244;/wd4267;/wd4828"
        COMPILE_DEFINITIONS "IRIS_HEADLESS=1"
    )
    set_source_files_properties(${M68K_SRC} PROPERTIES
        COMPILE_OPTIONS "/Zc:strictStrings-;/wd4996;/wd4244;/wd4267;/wd4828"
    )
endif()

# ── Gearlynx core (Lynx) ──────────────────────────────────────────────────
set(GEARLYNX_ROOT "${CMAKE_SOURCE_DIR}/build/deps/Gearlynx" CACHE PATH "Gearlynx checkout")
if(NOT EXISTS "${GEARLYNX_ROOT}/src/gearlynx.h")
    include(FetchContent)
    FetchContent_Declare(gearlynx GIT_REPOSITORY https://github.com/drhelius/Gearlynx.git
        GIT_TAG c1c69846e1f2d29d5d68772e5b6127ea66faa6e6 SOURCE_SUBDIR src)
    FetchContent_MakeAvailable(gearlynx)
    set(GEARLYNX_ROOT "${gearlynx_SOURCE_DIR}")
endif()
set(GEARLYNX_INCLUDE_DIR "${GEARLYNX_ROOT}/src")
file(GLOB GEARLYNX_SRC "${GEARLYNX_INCLUDE_DIR}/*.cpp")

# ── Sources ───────────────────────────────────────────────────────────────
add_library(iris_core STATIC

    # Platform / compatibility layer
    src/core/AppSettings.h
    src/core/AppSettings.cpp

    # Atari 2600 core
    src/core/IEmulatorCore.h
    src/core/EmulatorCore.cpp
    src/core/EmulatorCore.h
    src/core/CPU6507.cpp
    src/core/CPU6507.h
    src/core/TIA.cpp
    src/core/TIA.h
    src/core/RIOT.cpp
    src/core/RIOT.h
    src/core/MapperFactory.cpp
    src/core/MapperFactory.h
    src/core/2600/MapperNone.cpp
    src/core/2600/MapperNone.h
    src/core/2600/MapperBanked.cpp
    src/core/2600/MapperBanked.h
    src/core/2600/MapperF8.h
    src/core/2600/MapperF6.h
    src/core/2600/MapperF4.h
    src/core/2600/MapperE0.h
    src/core/2600/MapperE7.h
    src/core/2600/MapperSC.h
    src/core/2600/Mapper3F.h
    src/core/2600/Mapper3E.h
    src/core/2600/MapperFA.h
    src/core/2600/MapperFE.h

    # Lynx core
    src/core/lynx/LynxSystem.cpp
    src/core/lynx/LynxSystem.h

    # Jaguar core
    src/core/jaguar/JaguarSystem.cpp
    src/core/jaguar/JaguarSystem.h
    src/core/jaguar/JaguarHackDB.cpp
    src/core/jaguar/JaguarHackDB.h
    src/core/jaguar/JaguarSafeWrite.h
    src/core/jaguar/jaguar_file_stub.cpp
    src/core/jaguar/jaguar_gui_stubs.cpp
    src/core/jaguar/tom_utils.h

    # Input
    src/input/SDLInput.cpp
    src/input/SDLInput.h
    src/input/SDLInput_Jaguar.cpp

    # Audio
    src/core/audio/dac_hook.h

    # Gearlynx core
    ${GEARLYNX_SRC}
    "${GEARLYNX_ROOT}/platforms/shared/dependencies/miniz/miniz.c"
    ${M68K_SRC}
    ${JAG_SRC}
)

target_include_directories(iris_core PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/core/2600
    ${CMAKE_SOURCE_DIR}/src/core/lynx
    ${CMAKE_SOURCE_DIR}/src/core/audio
    ${CMAKE_SOURCE_DIR}/src/ui
    ${CMAKE_SOURCE_DIR}/src/input
    "${JAG_DIR}"
    "${JAG_DIR}/m68000"
    ${CMAKE_SOURCE_DIR}/src/core/jaguar
    ${GEARLYNX_INCLUDE_DIR}
    "${GEARLYNX_ROOT}/platforms/shared/dependencies/miniz"
    $<TARGET_PROPERTY:SDL2::SDL2,INTERFACE_INCLUDE_DIRECTORIES>
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_compile_definitions(iris_core PUBLIC QT_NO_KEYWORDS NOMINMAX _CRT_SECURE_NO_WARNINGS)
if(MSVC)
    target_compile_options(iris_core PUBLIC /utf-8 /MP)
endif()
target_link_libraries(iris_core PUBLIC
    SDL2::SDL2
    Qt6::Gui
)

qt_add_executable(irisemulator WIN32 src/ui/QtApp.cpp)
set(VJ_CD_DIR "${CMAKE_SOURCE_DIR}/build/deps/vjcd" CACHE PATH "Virtual Jaguar Libretro binaries and license")
if(WIN32 AND EXISTS "${VJ_CD_DIR}/virtualjaguar_libretro.dll")
    add_custom_command(TARGET irisemulator POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:irisemulator>/cores"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${VJ_CD_DIR}/virtualjaguar_libretro.dll" "$<TARGET_FILE_DIR:irisemulator>/cores")
    install(FILES "${VJ_CD_DIR}/virtualjaguar_libretro.dll" "${VJ_CD_DIR}/LICENSE" "${VJ_CD_DIR}/LICENSE.txt" DESTINATION cores)
endif()
qt_add_resources(irisemulator photos PREFIX "/pads" BASE src/resources/controllers FILES
    src/resources/controllers/Atari-Jaguar-Controller-wCord.jpg
    src/resources/controllers/Atari-2600-Joystick.jpg
    src/resources/controllers/Atari-Lynx-II-Handheld-Angled.png)
qt_add_resources(irisemulator brand PREFIX "/" BASE src/resources FILES src/resources/iris_logo_512.png src/resources/Jaguar.list src/resources/2600.list src/resources/Lynx.list)
target_link_libraries(irisemulator PRIVATE iris_core Qt6::Widgets Qt6::Network)

include(CTest)
if(BUILD_TESTING)
    add_executable(iris_tests tests/cores.cpp)
    target_link_libraries(iris_tests PRIVATE iris_core SDL2::SDL2main)
    add_test(NAME frame_clock COMMAND iris_tests clock)
    add_test(NAME jaguar COMMAND iris_tests jaguar)
    add_test(NAME riot_timer COMMAND iris_tests riot)
    set_tests_properties(jaguar PROPERTIES TIMEOUT 20 ENVIRONMENT "SDL_AUDIODRIVER=dummy")
    add_dependencies(iris_tests irisemulator)
    if(WIN32)
        add_custom_command(TARGET irisemulator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:Qt6::Core>" "$<TARGET_FILE:Qt6::Gui>" "$<TARGET_FILE:Qt6::Widgets>" "$<TARGET_FILE:Qt6::Network>"
                "$<TARGET_FILE_DIR:irisemulator>"
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:irisemulator>/platforms"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>" "$<TARGET_FILE_DIR:irisemulator>/platforms")
    endif()
endif()

# ── Deploy hacks.json to build output ─────────────────────────────────────
add_custom_command(TARGET irisemulator POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:SDL2::SDL2>" "$<TARGET_FILE_DIR:irisemulator>"
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:irisemulator>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/src/core/jaguar/hacks/hacks.json"
        "$<TARGET_FILE_DIR:irisemulator>/data/jaguar_hacks.json"
    COMMENT "Copying jaguar_hacks.json to build output"
)

install(TARGETS irisemulator RUNTIME DESTINATION .)
install(FILES "$<TARGET_FILE:SDL2::SDL2>" DESTINATION .)
install(FILES src/core/jaguar/hacks/hacks.json DESTINATION data RENAME jaguar_hacks.json)

qt_generate_deploy_app_script(TARGET irisemulator OUTPUT_SCRIPT deploy_iris NO_TRANSLATIONS NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT ${deploy_iris})
