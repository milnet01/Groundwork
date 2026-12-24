cmake_minimum_required(VERSION 3.21)

project(groundwork VERSION 0.7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(GROUNDWORK_TESTS "Build the tests" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets LinguistTools)

# Warnings are errors in the gate, so a warning cannot sit unread.
add_compile_options(-Wall -Wextra -Wpedantic -Werror)

# Core depends on Qt Core only (docs/design.md, What may depend on what).
add_library(groundwork_core STATIC
    src/core/checkrunner.cpp
    src/core/commandrunner.cpp
    src/core/filereader.cpp
    src/core/folderlist.cpp
    src/core/markers.cpp
    src/core/realpath.cpp
    src/core/selection.cpp
    src/core/statepaths.cpp
    src/core/systemidentity.cpp
    src/core/translations.cpp)
target_include_directories(groundwork_core PUBLIC src)
target_link_libraries(groundwork_core PUBLIC Qt6::Core)

# Translations (GRND-0038): each translations/groundwork_<code>.ts is
# compiled into Core's resources at :/i18n, which core/translations.cpp
# reads, so every program linking Core has them. After changing a string,
# refresh the .ts files with: cmake --build build --target update_translations
set(GROUNDWORK_LANGUAGES af ar de es fr he hi ja ko pt xh zh_CN zh_TW zu)
set(groundwork_ts "")
set(groundwork_qm "")
foreach(code IN LISTS GROUNDWORK_LANGUAGES)
    set(ts "${PROJECT_SOURCE_DIR}/translations/groundwork_${code}.ts")
    set(qm "${PROJECT_BINARY_DIR}/i18n/groundwork_${code}.qm")
    add_custom_command(OUTPUT "${qm}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${PROJECT_BINARY_DIR}/i18n"
        COMMAND Qt6::lrelease -silent "${ts}" -qm "${qm}"
        DEPENDS "${ts}" VERBATIM)
    list(APPEND groundwork_ts "${ts}")
    list(APPEND groundwork_qm "${qm}")
endforeach()
qt_add_resources(groundwork_core groundwork_i18n
    PREFIX /i18n BASE "${PROJECT_BINARY_DIR}/i18n" FILES ${groundwork_qm})
add_custom_target(update_translations
    COMMAND Qt6::lupdate -silent -locations none "${PROJECT_SOURCE_DIR}/src" -ts ${groundwork_ts}
    VERBATIM)

# Items depend on Core only.
add_library(groundwork_items STATIC
    src/items/appitems.cpp
    src/items/broadcomitem.cpp
    src/items/catalogue.cpp
    src/items/clockitem.cpp
    src/items/codecsitem.cpp
    src/items/firewallitem.cpp
    src/items/firmwareitem.cpp
    src/items/flathubitem.cpp
    src/items/hostnameitem.cpp
    src/items/memoryitem.cpp
    src/items/fontsitem.cpp
    src/items/hardware.cpp
    src/items/nvidiaitem.cpp
    src/items/packman.cpp
    src/items/repositories.cpp
    src/items/poweritem.cpp
    src/items/service.cpp
    src/items/snapshotsitem.cpp
    src/items/soundfirmwareitem.cpp
    src/items/sshitem.cpp
    src/items/sysrqitem.cpp
    src/items/diskscheduleritem.cpp
    src/items/extradrivesitem.cpp
    src/items/networksharesitem.cpp
    src/items/hibernateitem.cpp
    src/items/systemdconfig.cpp
    src/items/wakeitem.cpp
    src/items/logcapitem.cpp
    src/items/bootmenuitem.cpp
    src/items/freezerecorderitem.cpp
    src/items/swappinessitem.cpp
    src/items/numlockitem.cpp
    src/items/antsterminalitem.cpp
    src/items/claudecodeitem.cpp
    src/items/gamingextrasitem.cpp
    src/items/virtualmachinesitem.cpp
    src/items/amdvideoitem.cpp
    src/items/oneupitem.cpp
    src/items/updateitem.cpp)
target_link_libraries(groundwork_items PUBLIC groundwork_core)
# The freeze recorder's script (GRND-0058) and Anthropic's signing key
# (GRND-0082) are built in at :/items, so the items write them from the
# program itself.
qt_add_resources(groundwork_items groundwork_scripts
    PREFIX /items BASE src/items FILES src/items/freeze-recorder.sh src/items/claude-code.asc)

add_library(groundwork_drives STATIC
    src/drives/drives.cpp)
target_link_libraries(groundwork_drives PUBLIC groundwork_core)

# Carry builds a saved file's items, so it uses Items (GRND-0079).
add_library(groundwork_carry STATIC
    src/carry/carry.cpp
    src/carry/carrieditems.cpp
    src/carry/settingsgroups.cpp
    src/carry/systemparts.cpp)
target_link_libraries(groundwork_carry PUBLIC groundwork_items groundwork_core)

# GitHub names commands and reads their output, as Items do (GRND-0065).
add_library(groundwork_github STATIC
    src/github/github.cpp)
target_link_libraries(groundwork_github PUBLIC groundwork_core)

# The Worker uses every library except the Wizard's, and never depends on it.
add_library(groundwork_worker STATIC
    src/worker/privilege.cpp
    src/worker/worker.cpp)
target_link_libraries(groundwork_worker PUBLIC groundwork_carry groundwork_drives groundwork_github groundwork_items groundwork_core)

# The Wizard's widgets; never depended on by the Worker.
add_library(groundwork_gui STATIC
    src/gui/askpassdialog.cpp
    src/gui/carrypages.cpp
    src/gui/folderlistfield.cpp
    src/gui/githubpages.cpp
    src/gui/itemrow.cpp
    src/gui/passwordchannel.cpp
    src/gui/preparepages.cpp
    src/gui/runpage.cpp
    src/gui/savedsetuppage.cpp
    src/gui/switch.cpp
    src/gui/themes.cpp
    src/gui/wizard.cpp)
target_link_libraries(groundwork_gui PUBLIC groundwork_carry groundwork_drives groundwork_github groundwork_core Qt6::Widgets)

add_executable(groundwork src/main.cpp)
target_link_libraries(groundwork PRIVATE groundwork_gui groundwork_worker groundwork_items groundwork_core Qt6::Core Qt6::Widgets)
target_compile_definitions(groundwork PRIVATE
    GROUNDWORK_VERSION="${PROJECT_VERSION}")

include(GNUInstallDirs)
install(TARGETS groundwork RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/appimage/groundwork.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/appimage/groundwork.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

if(GROUNDWORK_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    add_subdirectory(tests)
endif()
