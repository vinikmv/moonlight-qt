QT += core qml testlib
CONFIG += c++17 console testcase debug_and_release
CONFIG -= app_bundle
TARGET = tst_profiles
SOURCES += tst_profiles.cpp ../app/settings/streamingpreferences.cpp ../app/wm.cpp
HEADERS += ../app/settings/streamingpreferences.h
INCLUDEPATH += ../app

win32 {
    contains(QT_ARCH, x86_64): arch = x64
    contains(QT_ARCH, arm64): arch = arm64
    INCLUDEPATH += ../libs/windows/include/$$arch ../libs/windows/include/$$arch/SDL2 ../libs/windows/include
    LIBS += -L$$PWD/../libs/windows/lib/$$arch -lSDL2
}
unix:!macx {
    CONFIG += link_pkgconfig
    PKGCONFIG += sdl2
}
macx:!disable-prebuilts {
    INCLUDEPATH += ../libs/mac/include ../libs/mac/include/SDL2
    LIBS += -L$$PWD/../libs/mac/lib -lSDL2
}
