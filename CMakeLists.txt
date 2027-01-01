cmake_minimum_required(VERSION 3.22)
project(underdeck VERSION 0.1.19 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS DBus Gui Network Qml Quick Test WebSockets Widgets)
find_package(LayerShellQt REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PULSE REQUIRED IMPORTED_TARGET libpulse libpulse-mainloop-glib)
pkg_check_modules(XKB REQUIRED IMPORTED_TARGET xkbcommon wayland-client)
find_library(SENSORS_LIBRARY sensors REQUIRED)

add_library(underdeck_core STATIC
    src/app/release.cpp
    src/app/placement.cpp
    src/apps/desktop.cpp
    src/notify/notifications.cpp
    src/obs/obs.cpp
    src/power/batteries.cpp
    src/obs/mixer.cpp
    src/obs/studio.cpp
    src/obs/shortcuts.cpp
    src/obs/tools.cpp
    src/weather/forecast.cpp
    src/weather/weather.cpp
    src/app/screens.cpp
    src/audio/appvolumes.cpp
    src/audio/bands.cpp
    src/audio/spectrum.cpp
    src/calendar/calendar.cpp
    src/calendar/ics.cpp
    src/extras/clocks.cpp
    src/extras/photos.cpp
    src/extras/sounds.cpp
    src/extras/sysupdates.cpp
    src/games/gamemode.cpp
    src/extras/todos.cpp
    src/extras/pads.cpp
    src/app/brightness.cpp
    src/input/keylabels.cpp
    src/input/remote.cpp
    src/twitch/watch.cpp
    src/web/engine.cpp
    src/twitch/api.cpp
    src/twitch/channel.cpp
    src/twitch/engage.cpp
    src/twitch/moderation.cpp
    src/twitch/chat.cpp
    src/twitch/controls.cpp
    src/twitch/events.cpp
    src/twitch/twitch.cpp
    src/audio/miclevel.cpp
    src/games/downloads.cpp
    src/sensors/drives.cpp
    src/extras/notes.cpp
    src/games/friends.cpp
    src/home/assistant.cpp
    src/rgb/openrgb.cpp
    src/rgb/protocol.cpp
    src/settings/accounts.cpp
    src/sensors/processes.cpp
    src/audio/streams.cpp
    src/audio/volume.cpp
    src/games/games.cpp
    src/games/programs.cpp
    src/games/wine.cpp
    src/games/steam.cpp
    src/media/cover.cpp
    src/media/player.cpp
    src/media/players.cpp
    src/media/selection.cpp
    src/app/typing.h
    src/plugins/plugin.cpp
    src/plugins/plugins.cpp
    src/plugins/package.cpp
    src/plugins/detector.cpp
    src/plugins/installer.cpp
    src/plugins/checker.cpp
    src/plugins/alerts.cpp
    src/plugins/stage.cpp
    src/plugins/sidestage.cpp
    src/sensors/chips.cpp
    src/sensors/gpu.cpp
    src/sensors/monitor.cpp
    src/sensors/nvidia.cpp
    src/sensors/system.cpp
    src/settings/look.cpp)
target_include_directories(underdeck_core PUBLIC src)
target_link_libraries(underdeck_core PUBLIC Qt6::DBus Qt6::Gui Qt6::Network Qt6::Quick Qt6::WebSockets PkgConfig::PULSE PkgConfig::XKB ${SENSORS_LIBRARY})

add_executable(underdeck src/app/main.cpp src/app/shellwindow.cpp src/app/layerwindow.cpp src/app/extrascreens.cpp src/app/control.cpp src/app/setup.cpp src/app/touch.cpp src/app/updater.cpp src/apps/apps.cpp src/app/placer.cpp src/app/actions.cpp)
target_compile_definitions(underdeck PRIVATE UNDERDECK_VERSION="${PROJECT_VERSION}")
file(GLOB qml_files CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} qml/*.qml qml/*.js qml/kit/* qml/web/*)
qt_add_resources(underdeck qml PREFIX / FILES ${qml_files})
file(GLOB theme_files CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} themes/*.underdeck.json)
qt_add_resources(underdeck themes PREFIX / FILES ${theme_files})
qt_add_resources(underdeck icons PREFIX / FILES icons/underdeck.svg)
# A package must not look for files in the directory it was built in.
option(UNDERDECK_PACKAGE "Build for the tar package" OFF)
if(UNDERDECK_PACKAGE)
    target_compile_definitions(underdeck PRIVATE SOURCE_PYTHON="")
else()
    target_compile_definitions(underdeck PRIVATE SOURCE_PYTHON="${CMAKE_CURRENT_SOURCE_DIR}/python")
endif()
target_link_libraries(underdeck PRIVATE underdeck_core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Widgets LayerShellQt::Interface)

enable_testing()
add_executable(test_screens tests/test_screens.cpp)
target_link_libraries(test_screens PRIVATE underdeck_core Qt6::Test)
add_test(NAME screens COMMAND test_screens)
add_executable(test_media tests/test_media.cpp)
target_link_libraries(test_media PRIVATE underdeck_core Qt6::Test)
add_test(NAME media COMMAND test_media)
add_executable(test_sensors tests/test_sensors.cpp)
target_link_libraries(test_sensors PRIVATE underdeck_core Qt6::Test)
add_test(NAME sensors COMMAND test_sensors)
add_executable(test_look tests/test_look.cpp)
target_compile_definitions(test_look PRIVATE SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(test_look PRIVATE underdeck_core Qt6::Test)
add_test(NAME look COMMAND test_look)
add_executable(test_games tests/test_games.cpp)
target_link_libraries(test_games PRIVATE underdeck_core Qt6::Test)
add_test(NAME games COMMAND test_games)
add_executable(test_plugins tests/test_plugins.cpp)
target_compile_definitions(test_plugins PRIVATE SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(test_plugins PRIVATE underdeck_core Qt6::Test)
add_test(NAME plugins COMMAND test_plugins)
add_executable(test_release tests/test_release.cpp)
target_link_libraries(test_release PRIVATE underdeck_core Qt6::Test)
add_test(NAME release COMMAND test_release)
add_executable(test_apps tests/test_apps.cpp)
target_link_libraries(test_apps PRIVATE underdeck_core Qt6::Test)
add_test(NAME apps COMMAND test_apps)
add_executable(test_placement tests/test_placement.cpp)
target_link_libraries(test_placement PRIVATE underdeck_core Qt6::Test)
add_test(NAME placement COMMAND test_placement)
add_executable(test_actions tests/test_actions.cpp src/app/actions.cpp)
target_link_libraries(test_actions PRIVATE underdeck_core Qt6::Test)
add_executable(test_remote tests/test_remote.cpp)
target_compile_definitions(test_remote PRIVATE QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")
target_link_libraries(test_remote PRIVATE underdeck_core Qt6::Test)
add_test(NAME remote COMMAND dbus-run-session -- $<TARGET_FILE:test_remote>)
set_tests_properties(remote PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
add_test(NAME actions COMMAND dbus-run-session -- $<TARGET_FILE:test_actions>)
foreach(name connected extras notifications obs obsstudio obstools package pads streams tools twitch watch weather)
    add_executable(test_${name} tests/test_${name}.cpp)
    target_link_libraries(test_${name} PRIVATE underdeck_core Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
add_executable(test_batteries tests/test_batteries.cpp)
target_link_libraries(test_batteries PRIVATE underdeck_core Qt6::Test)
add_test(NAME batteries COMMAND dbus-run-session -- $<TARGET_FILE:test_batteries>)
add_executable(test_themes tests/test_themes.cpp)
target_compile_definitions(test_themes PRIVATE QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
    SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(test_themes PRIVATE underdeck_core Qt6::Quick Qt6::Test)
qt_add_resources(test_themes test_theme_files PREFIX / BASE ${CMAKE_CURRENT_SOURCE_DIR} FILES
    themes/1-midnight.underdeck.json themes/3-terminal.underdeck.json)
add_test(NAME themes COMMAND test_themes)
set_tests_properties(themes PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
add_executable(test_swipe tests/test_swipe.cpp)
target_compile_definitions(test_swipe PRIVATE QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")
target_link_libraries(test_swipe PRIVATE Qt6::Quick Qt6::Test)
add_test(NAME swipe COMMAND test_swipe)
set_tests_properties(swipe PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
# The whole dashboard must load: a mistake in one file of it stops all of it.
add_test(NAME dashboard COMMAND underdeck --preview 2560x720 --self-check)
set_tests_properties(dashboard PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/check/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/check/data")
# Again with every optional tile on, where any complaint from QML is a failure.
configure_file(tests/all-tiles.json check-all/config/underdeck/look.json COPYONLY)
add_test(NAME tiles COMMAND underdeck --preview 2560x720 --self-check)
set_tests_properties(tiles PROPERTIES FAIL_REGULAR_EXPRESSION "qrc:/qml/"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-all/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-all/data")
# And on a squarer screen, such as a Steam Deck's, which has a layout of its own.
add_test(NAME deck COMMAND underdeck --preview 1280x800 --self-check)
set_tests_properties(deck PROPERTIES FAIL_REGULAR_EXPRESSION "qrc:/qml/"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-all/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-all/data")
# The ambient style has a layout with no tiles, on each shape of screen.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/check-ambient/config/underdeck/look.json "{\"style\": \"ambient\"}\n")
foreach(size 2560x720 1280x800 720x2560)
    add_test(NAME ambient-${size} COMMAND underdeck --preview ${size} --self-check)
    set_tests_properties(ambient-${size} PROPERTIES FAIL_REGULAR_EXPRESSION "qrc:/qml/"
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-ambient/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-ambient/data")
endforeach()
# A plugin's pages with the screen: the kit and the views around them must load.
file(COPY examples/plugins/demo-ship DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/check-pages/data/underdeck/plugins)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/check-pages/data/underdeck/plugins.conf "[General]\nenabled=demo-ship\n[widgets]\ndemo-ship=media, clock, obs, actions, cpu, todo, notes\n")
add_test(NAME pages COMMAND underdeck --preview 2560x720 --grab ${CMAKE_CURRENT_BINARY_DIR}/check-pages/pages.png)
set_tests_properties(pages PROPERTIES FAIL_REGULAR_EXPRESSION "qrc:/qml/;demo-ship/[A-Za-z]+\\.qml"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-pages/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-pages/data")
# And as an extra screen shows them.
add_test(NAME side COMMAND underdeck --preview 1920x1080 --side --grab ${CMAKE_CURRENT_BINARY_DIR}/check-pages/side.png)
set_tests_properties(side PROPERTIES FAIL_REGULAR_EXPRESSION "qrc:/qml/;demo-ship/[A-Za-z]+\\.qml"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-pages/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-pages/data")
# Every part of the plugin kit, on one page.
file(COPY tests/kit DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/check-kit/data/underdeck/plugins)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/check-kit/data/underdeck/plugins.conf "[General]\nenabled=kit\n")
add_test(NAME kit COMMAND underdeck --preview 2560x720 --grab ${CMAKE_CURRENT_BINARY_DIR}/check-kit/kit.png)
set_tests_properties(kit PROPERTIES FAIL_REGULAR_EXPRESSION "qrc:/qml/;kit/[A-Za-z]+\\.qml"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-kit/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/check-kit/data")
add_test(NAME packages COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_extras.sh ${CMAKE_CURRENT_SOURCE_DIR})
add_executable(test_gamemode tests/test_gamemode.cpp)
target_link_libraries(test_gamemode PRIVATE underdeck_core Qt6::Test)
add_test(NAME gamemode COMMAND dbus-run-session -- $<TARGET_FILE:test_gamemode>)
add_executable(test_players tests/test_players.cpp)
target_link_libraries(test_players PRIVATE underdeck_core Qt6::Test)
find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
add_test(NAME players COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:test_players>)

include(GNUInstallDirs)
install(TARGETS underdeck RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES python/underdeck.py DESTINATION ${CMAKE_INSTALL_DATADIR}/underdeck/python)
install(FILES icons/underdeck.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
