# Interfaccia del designer: una per scheda
if(CONFIG_BIT_BOARD_AMOLED_132)
    set(ui_src "round_ui.c" "bit_view.c" "ui_font.c")
    # Font del designer (assets/fonts) per i testi scritti dal firmware
    set(ui_embed "../assets/fonts/PixelOperator.ttf" "../assets/fonts/8-bit Arcade In.ttf")
else()
    set(ui_src "proto_ui.c")
    set(ui_embed "")
endif()

idf_component_register(SRCS "main.c" "demo_ui.c" "bit_game.c" ${ui_src}
                       INCLUDE_DIRS "."
                       EMBED_FILES ${ui_embed}
                       REQUIRES bsp audio bit_core esp_timer esp_app_format)

# Immagini del designer convertite in C durante la build (tools/png_to_lvgl.py).
idf_build_get_property(python PYTHON)
set(root "${CMAKE_CURRENT_LIST_DIR}/..")
if(CONFIG_BIT_BOARD_AMOLED_132)
    # Display rotondo: schermate già ritagliate da tools/estrai_interfacce.py (assets/interfacce.svg)
    file(GLOB asset_args CONFIGURE_DEPENDS "${root}/assets/round/*.png")
    list(SORT asset_args)
else()
    # Vecchia scheda LCD 240x280: primo prototipo Figma.
    # --trim taglia il bordo nero delle schermate e ne ricorda la posizione.
    set(art "${root}/assets/figma")
    set(asset_args
        "${root}/assets/brand/logo_politek_90.png"
        --trim "${art}/info_1.png"
        --trim "${art}/info_1_premuto.png"
        --trim "${art}/info_2.png"
        --trim "${art}/info_2_premuto.png"
        --trim "${art}/info_3.png"
        --trim "${art}/info_3_premuto.png"
        --trim "${art}/colore_sfondo.png")
    foreach(color arancione azzurro)
        foreach(i 0 1 2 3)
            list(APPEND asset_args "${art}/bit_${color}_${i}.png")
        endforeach()
    endforeach()
endif()
set(asset_pngs ${asset_args})
list(REMOVE_ITEM asset_pngs --trim)

set(gen "${CMAKE_CURRENT_BINARY_DIR}/bit_assets")
add_custom_command(
    OUTPUT "${gen}.c" "${gen}.h"
    COMMAND ${python} "${root}/tools/png_to_lvgl.py" --out "${gen}" ${asset_args}
    DEPENDS "${root}/tools/png_to_lvgl.py" ${asset_pngs}
    COMMENT "Conversione delle immagini del Bit"
    VERBATIM)
add_custom_target(bit_assets DEPENDS "${gen}.c" "${gen}.h")
add_dependencies(${COMPONENT_LIB} bit_assets)
target_sources(${COMPONENT_LIB} PRIVATE "${gen}.c")
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
