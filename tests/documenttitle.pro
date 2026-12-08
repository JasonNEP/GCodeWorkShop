TEMPLATE = app
CONFIG += console testcase c++11
QT += widgets testlib printsupport serialport network
greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat
TARGET = documenttitle-test

# Build the application first. Override APP_BUILD_DIR for a different build directory.
isEmpty(APP_BUILD_DIR): APP_BUILD_DIR = $$clean_path($$PWD/../build)
INCLUDEPATH += ../gcodeworkshop/include ../gcodeworkshop/src ../gcodeshared/include
SOURCES += documenttitle.cpp

APP_OBJECTS = $$files($$APP_BUILD_DIR/gcodeworkshop/*.o)
APP_OBJECTS ~= s,.*/main\\.o$,,
PRE_TARGETDEPS += $$APP_OBJECTS
LIBS += $$APP_OBJECTS
LIBS += -L$$APP_BUILD_DIR/3rdparty/kdiff3 -lkdiff3 \
        -L$$APP_BUILD_DIR/3rdparty/qtsingleapplication -lqtsingleapplication \
        -L$$APP_BUILD_DIR/addons -laddons \
        -L$$APP_BUILD_DIR/gcodeshared -lgcodeshared \
        -L$$APP_BUILD_DIR/3rdparty/basic -lbasic
