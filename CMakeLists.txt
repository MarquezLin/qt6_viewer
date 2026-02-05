cmake_minimum_required(VERSION 3.16)

project(qt6_viewer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_library(gdisplay SHARED
    display_info.cpp
    edid_reader.cpp

)

# 讓 GDISPLAY_API 變成 __declspec(dllexport)
target_compile_definitions(gdisplay PRIVATE GDISPLAY_BUILD)

# gdisplay 裡面用到 QString / QProcess / DXGI
target_link_libraries(gdisplay
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        dxgi
)

# 讓外面（qt6_viewer）include 得到這兩個 header
target_include_directories(gdisplay
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(gdisplay PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        display_info.h
        edid_reader.h
        info/display_output_info.h
        info/display_output_info.cpp
        info/capture_device_info.h
        info/capture_device_info.cpp

)

# -----------------------------
# Optional backend: CaptureSDK.dll (no .lib required; loaded via LoadLibrary)
# -----------------------------
if (WIN32)
  list(APPEND PROJECT_SOURCES
       capturesdk/capture_sdk_source.h
       capturesdk/capture_sdk_source.cpp)
endif()

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(qt6_viewer
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        inputinfodialog.h inputinfodialog.cpp inputinfodialog.ui
        displayinfodialog.h displayinfodialog.cpp displayinfodialog.ui
        procamp.h procamp.cpp procamp.ui
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET qt6_viewer APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(qt6_viewer SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(qt6_viewer
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(qt6_viewer PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
target_link_libraries(qt6_viewer PRIVATE $<TARGET_LINKER_FILE:gcapture>)
target_link_libraries(qt6_viewer PRIVATE Qt${QT_VERSION_MAJOR}::Widgets gcapture gdisplay dxgi)

# CaptureSDK (Windows only): header-only include + copy DLL next to exe
if (WIN32)
  target_include_directories(qt6_viewer
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/third_party/capturesdk/include
  )
endif()

# ---- NVAPI：用 root 定義好的 NVAPI_ROOT ----
target_include_directories(qt6_viewer PRIVATE "${NVAPI_ROOT}/include")
target_link_libraries(qt6_viewer PRIVATE "${NVAPI_ROOT}/lib/x64/nvapi64.lib")
target_compile_definitions(qt6_viewer PRIVATE GCAP_ENABLE_NVAPI)

# 讓 gdisplay 也能用 NVAPI
target_include_directories(gdisplay PRIVATE "${NVAPI_ROOT}/include")
target_link_libraries(gdisplay PRIVATE "${NVAPI_ROOT}/lib/x64/nvapi64.lib")
target_compile_definitions(gdisplay PRIVATE GCAP_ENABLE_NVAPI)


if (MSVC)
  target_compile_options(qt6_viewer PRIVATE /utf-8)
endif()

add_custom_command(TARGET qt6_viewer POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_FILE:gcapture>
          $<TARGET_FILE_DIR:qt6_viewer>)

if (WIN32)
  add_custom_command(TARGET qt6_viewer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/capturesdk/bin/CaptureSDK.dll
            $<TARGET_FILE_DIR:qt6_viewer>
  )
endif()

# -----------------------------
# Optional: copy external edid-decode.exe next to qt6_viewer.exe
# -----------------------------
option(EDID_DECODE_EXE "Path to a prebuilt edid-decode.exe" "")

if (EDID_DECODE_EXE)
  add_custom_command(TARGET qt6_viewer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EDID_DECODE_EXE}"
            $<TARGET_FILE_DIR:qt6_viewer>)
endif()


# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.qt6_viewer)
endif()
set_target_properties(qt6_viewer PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS qt6_viewer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(qt6_viewer)
endif()
