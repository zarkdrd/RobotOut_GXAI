QT += core serialport multimedia network concurrent gui widgets websockets

CONFIG += c++11

TARGET = RobotCtrlGX
CONFIG += console
CONFIG -= app_bundle

TEMPLATE = app


SOURCES += main.cpp \
    widget.cpp \
    showtextwidget.cpp \
    Ocr.cpp \
    PlateIdentify.cpp \
    arobotctrlen.cpp \
    ainisetting.cpp \
    amylog.cpp \
    arobotctrl.cpp \
    arobotctrlex.cpp \
    aspeakerthread.cpp \
    asvrhandler.cpp \
    identifyresults.cpp \
    videowidget.cpp \
    amydellogthread.cpp

# The following define makes your compiler emit warnings if you use
# any feature of Qt which as been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

HEADERS += \
    widget.h \
    showtextwidget.h \
    Ocr.h \
    PlateIdentify.h \
    arobotctrlen.h \
    ainisetting.h \
    amylog.h \
    arobotctrl.h \
    arobotctrlex.h \
    aspeakerthread.h \
    asvrhandler.h \
    identifyresults.h \
    videowidget.h \
    amydellogthread.h

FORMS += \
    widget.ui

RESOURCES += \
    image.qrc

# Add JQHttpServer library
include($$PWD/JQLibrary/JQLibrary.pri)

QMAKE_LFLAGS += -Wl,-rpath=./ArtcLib

INCLUDEPATH += $$PWD/include

INCLUDEPATH += $$PWD/include/opencv4

INCLUDEPATH += $$PWD/include/ffmpeg

INCLUDEPATH += $$PWD/include/freetype2

LIBS += -L$$PWD/ArtcLib -lmsc

LIBS += -L$$PWD/ArtcLib -lx264

LIBS += -L$$PWD/ArtcLib -lfreetype -lqrencode -liconv -lRapidOcrOnnx

LIBS += -L$$PWD/ArtcLib -lavcodec -lavdevice -lavfilter -lavformat -lavutil -lpostproc -lswresample -lswscale

LIBS += -L$$PWD/ArtcLib -lopencv_core -lopencv_highgui -lopencv_imgproc -lopencv_imgcodecs  -lopencv_videoio

DISTFILES += \
    RobotHBEn
