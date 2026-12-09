# Simulatore web di BIT: l'interfaccia del firmware compilata in WebAssembly con Emscripten.
# Vedi docs/SIMULATORE.md. In breve:
#   emcmake cmake -S sim -B build-sim -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-sim
#   python -m http.server -d build-sim/www 8000      -> http://localhost:8000
#
# LVGL viene scaricato da GitHub alla stessa versione del firmware. Per usare una copia locale
# (per esempio quella di managed_components dopo una build del firmware): -DLVGL_DIR=percorso/di/lvgl
cmake_minimum_required(VERSION 3.20)
project(bit_sim C)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Il simulatore si compila con Emscripten: emcmake cmake -S sim -B build-sim")
endif()

set(root "${CMAKE_CURRENT_LIST_DIR}/..")
set(LVGL_VERSION "v9.3.0" CACHE STRING "Versione di LVGL (la stessa di components/bsp/idf_component.yml)")
set(LVGL_DIR "" CACHE PATH "Copia locale di LVGL (vuoto = scarica da GitHub)")

if(NOT LVGL_DIR)
    include(FetchContent)
    FetchContent_Declare(lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG ${LVGL_VERSION}
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR none)  # niente add_subdirectory: i sorgenti li elenchiamo qui sotto
    FetchContent_MakeAvailable(lvgl)
    set(LVGL_DIR "${lvgl_SOURCE_DIR}")
endif()

# LVGL con la configurazione di sim/lv_conf.h
file(GLOB_RECURSE lvgl_src CONFIGURE_DEPENDS "${LVGL_DIR}/src/*.c")
add_library(lvgl STATIC ${lvgl_src})
target_include_directories(lvgl PUBLIC "${LVGL_DIR}" "${CMAKE_CURRENT_LIST_DIR}")
target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# Immagini del designer, con lo stesso script e gli stessi PNG del firmware (main/CMakeLists.txt)
file(GLOB asset_pngs CONFIGURE_DEPENDS "${root}/assets/round/*.png")
list(SORT asset_pngs)
set(gen "${CMAKE_CURRENT_BINARY_DIR}/gen")
file(MAKE_DIRECTORY "${gen}")
add_custom_command(
    OUTPUT "${gen}/bit_assets.c" "${gen}/bit_assets.h"
    COMMAND Python3::Interpreter "${root}/tools/png_to_lvgl.py" --out "${gen}/bit_assets" ${asset_pngs}
    DEPENDS "${root}/tools/png_to_lvgl.py" ${asset_pngs}
    COMMENT "Conversione delle immagini del Bit"
    VERBATIM)

# Font del designer: al posto di EMBED_FILES
add_custom_command(
    OUTPUT "${gen}/bit_fonts.c"
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_LIST_DIR}/embed_file.py" "${gen}/bit_fonts.c"
            "pixel_ttf=${root}/assets/fonts/PixelOperator.ttf"
            "arcade_ttf=${root}/assets/fonts/8-bit Arcade In.ttf"
    DEPENDS "${CMAKE_CURRENT_LIST_DIR}/embed_file.py" "${root}/assets/fonts/PixelOperator.ttf"
            "${root}/assets/fonts/8-bit Arcade In.ttf"
    COMMENT "Font del designer"
    VERBATIM)

# L'interfaccia vera del firmware, senza modifiche, più sim_hal.c al posto dell'hardware
add_executable(bit_sim
    "${CMAKE_CURRENT_LIST_DIR}/sim_hal.c"
    "${root}/main/round_ui.c"
    "${root}/main/bit_view.c"
    "${root}/main/bit_game.c"
    "${root}/main/ui_font.c"
    "${root}/components/bit_core/bit_core.c"
    "${root}/components/pitch/pitch.c"
    "${gen}/bit_assets.c"
    "${gen}/bit_fonts.c")
target_include_directories(bit_sim PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/shim"
    "${root}/main"
    "${root}/components/bsp/include"
    "${root}/components/audio/include"
    "${root}/components/bit_core/include"
    "${root}/components/pitch/include"
    "${gen}")
target_compile_definitions(bit_sim PRIVATE BIT_SIM)
target_compile_options(bit_sim PRIVATE -Wall -Wno-format)
target_link_libraries(bit_sim PRIVATE lvgl m)

set(www "${CMAKE_CURRENT_BINARY_DIR}/www")
set_target_properties(bit_sim PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${www}")
target_link_options(bit_sim PRIVATE
    -sMODULARIZE=1
    -sEXPORT_NAME=createBitSim
    -sENVIRONMENT=web,node
    -sALLOW_MEMORY_GROWTH=1
    -sINITIAL_MEMORY=33554432
    -sSTACK_SIZE=262144
    -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAP16)

# Pagina del simulatore accanto a bit_sim.js e bit_sim.wasm: build-sim/www è già pubblicabile
file(GLOB web_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/web/*")
add_custom_command(TARGET bit_sim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${web_files} "${root}/assets/fonts/PixelOperator.ttf" "${www}"
    COMMENT "Pagina del simulatore")
