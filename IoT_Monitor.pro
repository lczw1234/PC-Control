QT       += core gui network widgets charts svg

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET = IoT_Monitor
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/wificonnection.cpp \
    src/deviceprotocol.cpp \
    src/sensorwidget.cpp \
    src/controlwidget.cpp \
    src/logwidget.cpp \
    src/titlebar.cpp \
    src/devicemanager.cpp \
    src/devicemanagedialog.cpp \
    src/sensordatamanager.cpp \
    src/historywidget.cpp \

HEADERS += \
    src/mainwindow.h \
    src/wificonnection.h \
    src/deviceprotocol.h \
    src/sensorwidget.h \
    src/controlwidget.h \
    src/logwidget.h \
    src/titlebar.h \
    src/devicemanager.h \
    src/devicemanagedialog.h \
    src/sensordatamanager.h \
    src/historywidget.h \

RESOURCES += \
    resources/resources.qrc

DESTDIR     = $$PWD/bin
OBJECTS_DIR = $$PWD/build/.obj
MOC_DIR     = $$PWD/build/.moc
RCC_DIR     = $$PWD/build/.rcc
