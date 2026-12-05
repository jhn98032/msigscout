QT = gui core

CONFIG += c++17 cmdline

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        ../../src/blockvector.cpp \
        ../../src/hugerlebinbuffer.cpp \
        ../../src/channel.cpp \
        ../../src/device.cpp ../../src/driver.cpp \
        ../../src/buffer.cpp \
        ../../src/sigrok.cpp \
        ../../src/log.cpp \
        ../../src/mtime.cpp \
        ../../src/util.cpp \
        test.cpp

HEADERS += \
        ../../src/blockvector.h \
        ../../src/hugerlebinbuffer.h \
        ../../src/device.h ../../src/driver.h \
        ../../src/channel.h \
        ../../src/buffer.h \
        ../../src/log.h \
        ../../src/mtime.h \
        ../../src/util.h \
        ../../src/sigrok.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target


#CMAKE_CXXFLAGS+=`pkg-config --cflags --libs libsigrokcxx`
#CMAKE_LDFLAGS+=`pkg-config --cflags --libs libsigrokcxx`

CONFIG += link_pkgconfig
PKGCONFIG += libsigrok
INCLUDEPATH += /opt/sigrok/include



# Link to MQtUtil library
QMAKE_CXXFLAGS+=`libmqtutil-config --cflags`
LIBS+=`libmqtutil-config --ldflags`


INCLUDEPATH += ../../src

CONFIG += debug

