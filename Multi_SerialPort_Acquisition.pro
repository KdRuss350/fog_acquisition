QT       += core gui serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets printsupport

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    curveplot.cpp \
    main.cpp \
    mainwindow.cpp \
    plot/qcustomplot.cpp \
    serialport.cpp

HEADERS += \
    curveplot.h \
    mainwindow.h \
    plot/qcustomplot.h \
    serialport.h

FORMS += \
    curveplot.ui \
    mainwindow.ui

INCLUDEPATH += $$PWD/plot
DEPENDPATH += $$PWD/plot

SavePath = $$PWD/SavePath
DEFINES += SavePath=\\\"$$SavePath\\\"

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
