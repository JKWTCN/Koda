cmake_minimum_required(VERSION 3.10)

project(ClassifyImage LANGUAGES CXX)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# QtCreator supports the following variables for Android, which are identical to qmake Android variables.
# Check http://doc.qt.io/qt-5/deployment-android.html for more information.
# They need to be set before the find_package(Qt5 ...) call.

#if(ANDROID)
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
#    if (ANDROID_ABI STREQUAL "armeabi-v7a")
#        set(ANDROID_EXTRA_LIBS
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libcrypto.so
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libssl.so)
#    endif()
#endif()

find_package(Qt5 COMPONENTS Widgets Gui LinguistTools REQUIRED)

set(TS_FILES ClassifyImage_zh_CN.ts)

if(ANDROID)
  add_library(ClassifyImage SHARED
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    appsettings.cpp
    appsettings.h
    imageutils.cpp
    imageutils.h
    fileutils.cpp
    fileutils.h
    settingdialog.cpp
    settingdialog.h
    settingdialog.ui
    shortcuteditdialog.cpp
    shortcuteditdialog.h
    cropwidget.cpp
    cropwidget.h
    ${TS_FILES}
  )
else()
  add_executable(ClassifyImage WIN32
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    appsettings.cpp
    appsettings.h
    imageutils.cpp
    imageutils.h
    fileutils.cpp
    fileutils.h
    settingdialog.cpp
    settingdialog.h
    settingdialog.ui
    shortcuteditdialog.cpp
    shortcuteditdialog.h
    cropwidget.cpp
    cropwidget.h
    resources.qrc
    ${TS_FILES}
  )
endif()

target_link_libraries(ClassifyImage PRIVATE Qt5::Widgets Qt5::Gui)

qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
