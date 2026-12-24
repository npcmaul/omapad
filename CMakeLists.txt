cmake_minimum_required(VERSION 3.21)
project(omapad LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Widgets and PrintSupport are for the system print dialog, which is why the
# app runs a QApplication rather than a QGuiApplication.
find_package(Qt6 REQUIRED COMPONENTS
  Core Gui Concurrent Network Widgets PrintSupport Qml Quick QuickControls2 DBus Test GuiPrivate)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB omapad_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM omapad_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(omapad_core STATIC ${omapad_sources})
target_include_directories(omapad_core PUBLIC src)
target_link_libraries(omapad_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Concurrent Qt6::Network Qt6::Widgets Qt6::PrintSupport
  Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus)
target_compile_options(omapad_core PUBLIC -Wall -Wextra)

add_executable(omapad src/main.cpp src/resources.qrc)
target_link_libraries(omapad PRIVATE omapad_core)

install(TARGETS omapad RUNTIME DESTINATION bin)
install(FILES pkgbuild/omapad.desktop DESTINATION share/applications)
install(FILES pkgbuild/omapad.svg DESTINATION share/icons/hicolor/scalable/apps)

# The tests read the QML they drive straight from src/.
enable_testing()
add_executable(omapad_tests tests/omapad_tests.cpp)
target_link_libraries(omapad_tests PRIVATE omapad_core Qt6::Test Qt6::GuiPrivate)
add_test(NAME omapad_tests COMMAND omapad_tests)
# An empty platform theme keeps tests independent of the host desktop theme.
set_tests_properties(omapad_tests PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=")
