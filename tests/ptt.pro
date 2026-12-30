include(profiles.pro)
TARGET = tst_ptt
QT += quick
DEFINES += SDL_MAIN_HANDLED
INCLUDEPATH += ../moonlight-common-c/moonlight-common-c/src ../qmdnsengine/qmdnsengine/src/include ../qmdnsengine
SOURCES -= tst_profiles.cpp
SOURCES += tst_ptt.cpp ../app/streaming/audio/MicAudioSender.cpp \
           ../app/streaming/input/input.cpp ../app/streaming/input/keyboard.cpp \
           ../app/streaming/input/gamepad.cpp ../app/streaming/input/mouse.cpp
LIBS += -lopus
