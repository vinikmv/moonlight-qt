include(profiles.pro)
TARGET = tst_pttui
QT += quick quickcontrols2
DEFINES += SDL_MAIN_HANDLED
INCLUDEPATH += ../moonlight-common-c/moonlight-common-c/src
SOURCES -= tst_profiles.cpp
SOURCES += tst_pttui.cpp ../app/streaming/audio/MicAudioSender.cpp ../app/gui/sdlgamepadkeynavigation.cpp
HEADERS += ../app/gui/microphonepreview.h ../app/gui/sdlgamepadkeynavigation.h
LIBS += -lopus
win32 {
    SOURCES += ../app/streaming/video/overlaymanager.cpp
    LIBS += -lSDL2_ttf
}
