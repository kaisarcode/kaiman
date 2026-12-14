# Embed the manager's UI and tray icons in the executable.
set(KC_ASSET_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/gui-assets.inc")
set(KC_ASSET_DECLARATIONS "")
set(KC_ASSET_ENTRIES "")
string(REPEAT "[0-9a-f][0-9a-f]" 16 KC_ASSET_ROW)
foreach(asset index.html styles.css app.js logo-46.png logo-92.png logo-128.png
    tray-started.png tray-stopped.png tray-started.ico tray-stopped.ico
    install.html install.js install.css)
    set(path "${CMAKE_CURRENT_SOURCE_DIR}/src/gui/${asset}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    string(MAKE_C_IDENTIFIER "asset_${asset}" name)
    file(READ "${path}" bytes HEX)
    string(REGEX REPLACE "(${KC_ASSET_ROW})" "\\1\n    " rows "${bytes}")
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," rows "${rows}")
    string(APPEND KC_ASSET_DECLARATIONS
        "static const unsigned char ${name}[] = {\n    ${rows}\n};\n")
    string(APPEND KC_ASSET_ENTRIES "    {\"${asset}\", ${name}, sizeof(${name})},\n")
endforeach()
file(GENERATE OUTPUT "${KC_ASSET_OUTPUT}" CONTENT
    "${KC_ASSET_DECLARATIONS}static const kc_gui_asset_t gui_assets[] = {\n${KC_ASSET_ENTRIES}};\n")
