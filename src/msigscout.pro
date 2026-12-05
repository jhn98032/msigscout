TARGET=msigscout

TEMPLATE = app

SOURCES += msigscout.cpp \
    blockvector.cpp \
    buffer.cpp \
    channel.cpp \
    circularbuffer.cpp \
    colorbutton.cpp \
    driver.cpp \
    eventtablemodel.cpp \
    hugerlebinbuffer.cpp \
    decoderconfigdialog.cpp \
    packedbinbuffer.cpp \
    settingsdialog.cpp \
    settingsstore.cpp \
    mtime.cpp \
    triggerconfigdialog.cpp \
    unpackedbinbuffer.cpp \
    decoder.cpp \
    decoders/decoderspi.cpp \
    decoders/decoderserial.cpp \
    decoderfactory.cpp \
    device.cpp \
    rle.cpp \
    deviceconfigdialog.cpp \
    session.cpp \
    sessionframe.cpp \
    settings.cpp \
    signalview.cpp \
    scale.cpp \
    sigrok.cpp


FORMS += mainwindow.ui \
    decoderconfigdialog.ui \
    deviceconfigdialog.ui \
    sessionframe.ui \
    settingsdialog.ui \
    triggerconfigdialog.ui
SOURCES += mainwindow.cpp
HEADERS += mainwindow.h \
    blockvector.h \
    buffer.h \
    channel.h \
    circularbuffer.h \
    colorbutton.h \
    driver.h \
    eventtablemodel.h \
    hugerlebinbuffer.h \
    decoderconfigdialog.h \
    packedbinbuffer.h \
    settingsdialog.h \
    settingsstore.h \
    mtime.h \
    triggerconfigdialog.h \
    unpackedbinbuffer.h \
    decoder.h \
    decoders/decoderspi.h \
    decoders/decoderserial.h \
    decoderfactory.h \
    device.h \
    rle.h \
    deviceconfigdialog.h \
    session.h \
    sessionframe.h \
    settings.h \
    signalview.h \
    scale.h \
    sigrok.h


HEADERS += config.h

FORMS+=aboutdialog.ui
SOURCES+=aboutdialog.cpp
HEADERS+=aboutdialog.h



SOURCES+=log.cpp qtutil.cpp util.cpp
HEADERS+=log.h qtutil.h util.h

############################################################################




CONFIG += warn_on


# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

# Uncomment the following for debug builds
CONFIG += debug
#CONFIG += optimize_debug
#QMAKE_CXXFLAGS +=  -g -O0


QMAKE_CXXFLAGS += -I./  
QMAKE_CXXFLAGS += -std=c++11 -pedantic -Wno-variadic-macros

equals(QT_MAJOR_VERSION, 6) {
    QT += gui core widgets
    CONFIG += c++17
}
equals(QT_MAJOR_VERSION, 5) {
    QT += gui core widgets
    CONFIG += c++17
}

# Link to MQtUtil library
QMAKE_CXXFLAGS+=`libmqtutil-config --cflags`
LIBS+=`libmqtutil-config --ldflags`

QMAKE_CXXFLAGS+=`libmtreefile-config --cflags`
LIBS+=`libmtreefile-config --ldflags`

RESOURCES += \
    msigscout.qrc

CONFIG += link_pkgconfig
PKGCONFIG += libsigrok
INCLUDEPATH += /opt/sigrok/include


