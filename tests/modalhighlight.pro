TEMPLATE = app
CONFIG += console testcase c++11
QT += widgets testlib core5compat
TARGET = modalhighlight-test

INCLUDEPATH += ../gcodeworkshop/include ../gcodeworkshop/src ../gcodeshared/include
SOURCES += modalhighlight.cpp ../gcodeworkshop/src/highlighter.cpp \
           ../gcodeworkshop/src/gcoderstyle.cpp ../gcodeworkshop/src/documentstyle.cpp \
           ../gcodeworkshop/src/gcoderwidgetproperties.cpp ../gcodeworkshop/src/documentwidgetproperties.cpp \
           ../gcodeworkshop/src/gui/setup/setupdialog.cpp
HEADERS += ../gcodeworkshop/src/highlighter.h ../gcodeworkshop/src/gui/setup/setupdialog.h
FORMS += ../gcodeworkshop/src/gui/setup/setupdialog.ui
