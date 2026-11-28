
VERSION = "1.1.0"
RELEASE = "-SR2"

TEMPLATE = app
TARGET = simulide

QT += svg
QT += xml
QT += widgets
QT += concurrent
QT += serialport
QT += multimedia widgets

SOURCES      = $$files( $$PWD/src/*.cpp, true )
HEADERS      = $$files( $$PWD/src/*.h, true )
#TRANSLATIONS = $$files( $$PWD/resources/translations/*.ts )
TRANSLATIONS = $$files( $$PWD/resources/translations/*.ts )
FORMS       += $$files( $$PWD/src/*.ui, true )
#RESOURCES    = $$PWD/src/application.qrc
RESOURCES = $$PWD/src/application.qrc

INCLUDEPATH += $$PWD/src \
    $$PWD/src/gui \
    $$PWD/src/gui/circuitwidget \
    $$PWD/src/gui/circuitwidget/components \
    $$PWD/src/gui/circuitwidget/components/active \
    $$PWD/src/gui/circuitwidget/components/logic \
    $$PWD/src/gui/circuitwidget/components/micro \
    $$PWD/src/gui/circuitwidget/components/meters \
    $$PWD/src/gui/circuitwidget/components/other \
    $$PWD/src/gui/circuitwidget/components/outputs \
    $$PWD/src/gui/circuitwidget/components/outputs/displays \
    $$PWD/src/gui/circuitwidget/components/outputs/leds \
    $$PWD/src/gui/circuitwidget/components/outputs/motors \
    $$PWD/src/gui/circuitwidget/components/passive \
    $$PWD/src/gui/circuitwidget/components/passive/reactive \
    $$PWD/src/gui/circuitwidget/components/passive/resistors \
    $$PWD/src/gui/circuitwidget/components/passive/resist_sensors \
    $$PWD/src/gui/circuitwidget/components/sources \
    $$PWD/src/gui/circuitwidget/components/switches \
    $$PWD/src/gui/circuitwidget/properties \
    $$PWD/src/gui/circuitwidget/subcircuits \
    $$PWD/src/gui/dataplotwidget \
    $$PWD/src/gui/serial \
    $$PWD/src/gui/componentselector \
    $$PWD/src/gui/filebrowser \
    $$PWD/src/gui/editorwidget \
    $$PWD/src/gui/editorwidget/dialogs \
    $$PWD/src/gui/editorwidget/debuggers \
    $$PWD/src/gui/dialogs \
    $$PWD/src/gui/memory \
    $$PWD/src/simulator \
    $$PWD/src/simulator/elements \
    $$PWD/src/simulator/elements/active \
    $$PWD/src/simulator/elements/outputs \
    $$PWD/src/simulator/elements/passive \
    $$PWD/src/microsim \
    $$PWD/src/microsim/cores \
    $$PWD/src/microsim/cores/avr \
    $$PWD/src/microsim/cores/i51 \
    $$PWD/src/microsim/cores/pic \
    $$PWD/src/microsim/cores/mcs65 \
    $$PWD/src/microsim/cores/z80 \
    $$PWD/src/microsim/cores/scripted \
    $$PWD/src/microsim/cores/intmem \
    $$PWD/src/microsim/modules \
    $$PWD/src/microsim/modules/memory \
    $$PWD/src/microsim/modules/usart \
    $$PWD/src/microsim/modules/twi \
    $$PWD/src/microsim/modules/spi\
    $$PWD/src/angel/include \
    $$PWD/src/angel/JIT \
    $$PWD/src/angel/src

QMAKE_CXXFLAGS += -Wno-unused-parameter
QMAKE_CXXFLAGS += -Wno-implicit-fallthrough
QMAKE_CXXFLAGS += -fno-strict-aliasing      #AngelScript
QMAKE_CXXFLAGS += -Wno-cast-function-type   #AngelScript
QMAKE_CXXFLAGS += -Wno-deprecated-copy      #AngelScript
QMAKE_CXXFLAGS += -Wno-invalid-offsetof     #AngelScript
QMAKE_CXXFLAGS += -Ofast
QMAKE_CXXFLAGS_DEBUG += -D_GLIBCXX_ASSERTIONS
QMAKE_CXXFLAGS_DEBUG -= -O
QMAKE_CXXFLAGS_DEBUG -= -O1
QMAKE_CXXFLAGS_DEBUG -= -O2
QMAKE_CXXFLAGS_DEBUG -= -O3
QMAKE_CXXFLAGS_DEBUG += -O0

win32 {
    OS = Windows
    QMAKE_LIBS += -lwsock32
    # RC_ICONS += ../resources/icons/simulide.ico
}
linux {
    OS = Linux
}
macx {
    OS = MacOs
    QMAKE_LFLAGS += -no-pie
    ICON = ../resources/icons/simulide.icns
}

contains( QMAKE_HOST.os, Windows ) {
    REV_NO = $$system("powershell -Command get-date -format yy-MM-dd")     # year-month-day
    BUILD_DATE = $$system("powershell -Command get-date -format dd-MM-yy") # day-month-year
}
else {
    REV_NO = $$system($(which date) +\"\\\"%y%m%d\\\"\")
    BUILD_DATE = $$system($(which date) +\"\\\"%d-%m-%y\\\"\")
}

CONFIG += qt 
CONFIG += warn_on
CONFIG += no_qml_debug
CONFIG *= c++11

DEFINES += REVNO=\\\"$$REV_NO\\\"
DEFINES += APP_VERSION=\\\"$$VERSION$$RELEASE\\\"
DEFINES += BUILDDATE=\\\"$$BUILD_DATE\\\"

TARGET_NAME   = SimulIDE_$$VERSION$$RELEASE
TARGET_PREFIX = $$OUT_PWD/executables/$$TARGET_NAME
#TARGET_PREFIX = $$BUILD_DIR/executables/$$TARGET_NAME

OBJECTS_DIR *= $$OUT_PWD/build/objects
MOC_DIR     *= $$OUT_PWD/build/moc
INCLUDEPATH += $$MOC_DIR

win32 | linux {
    DESTDIR = $$TARGET_PREFIX
    mkpath( $$TARGET_PREFIX/data )
    mkpath( $$TARGET_PREFIX/examples )
    copy2dest.commands = \
        $(COPY_DIR) ../resources/data     $$TARGET_PREFIX; \
        $(COPY_DIR) ../resources/examples $$TARGET_PREFIX; \
}
macx {
# To use gcc in MacOs you must force it.
# Edit to match your system:
QMAKE_CC = /usr/local/Cellar/gcc@7/7.5.0_4/bin/gcc-7
QMAKE_CXX = /usr/local/Cellar/gcc@7/7.5.0_4/bin/g++-7
QMAKE_LINK = /usr/local/Cellar/gcc@7/7.5.0_4/bin/g++-7

    QMAKE_CXXFLAGS -= -stdlib=libc++
    QMAKE_LFLAGS   -= -stdlib=libc++
    DESTDIR = $$TARGET_PREFIX
    mkpath( $$TARGET_PREFIX/simulide.app )
    mkpath( $$TARGET_PREFIX/simulide.app/Contents/MacOs/data )
    mkpath( $$TARGET_PREFIX/simulide.app/Contents/MacOs/examples )
    copy2dest.commands = \
        $(COPY_DIR) ../resources/data     $$TARGET_PREFIX/simulide.app/Contents/MacOs; \
        $(COPY_DIR) ../resources/examples $$TARGET_PREFIX/simulide.app/Contents/MacOs;
}

#runLrelease.commands = lrelease ../resources/translations/*.ts; \
#                       lrelease ../resources/translations/qt/*.ts; \
#                        $(MOVE) ../resources/translations/*.qm ../resources/qm; \
#                        $(MOVE) ../resources/translations/qt/*.qm ../resources/qm;
#
#QMAKE_EXTRA_TARGETS += runLrelease
#QMAKE_EXTRA_TARGETS += copy2dest
#PRE_TARGETDEPS      += runLrelease
#POST_TARGETDEPS     += copy2dest

# =========================================================
# TV SIMULIDE - CONFIGURACAO TEMPORARIA
# Desabilita a geracao de traducoes durante a compilacao.
# =========================================================

# runLrelease.commands desativado temporariamente

# QMAKE_EXTRA_TARGETS += runLrelease
#QMAKE_EXTRA_TARGETS += copy2dest

# PRE_TARGETDEPS += runLrelease
#POST_TARGETDEPS += copy2dest
message( "-----------------------------------")
message( "    "                               )
message( "    "$$TARGET_NAME for $$OS         )
message( "    "                               )
message( "    Host:      "$$QMAKE_HOST.os     )
message( "    Date:      "$$BUILD_DATE        )
message( "    Qt version: "$$QT_VERSION       )
message( "    "                               )
message( "    Destination Folder:"            )
message( $$TARGET_PREFIX                      )
message( "-----------------------------------")

