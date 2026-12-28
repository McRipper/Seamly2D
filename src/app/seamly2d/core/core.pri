# ADD TO EACH PATH $$PWD VARIABLE!!!!!!
# This need for correct working file translations.pro

HEADERS += \
    $$PWD/../../mcp_local.h \
    $$PWD/mcp_bridge.h \
    $$PWD/mcp_geometry.h \
    $$PWD/mcp_measurements.h \
    $$PWD/application_2d.h \
    $$PWD/command_line.h \
    $$PWD/vformulaproperty.h \
    $$PWD/vformulapropertyeditor.h \
    $$PWD/vtooloptionspropertybrowser.h

SOURCES += \
    $$PWD/mcp_bridge.cpp \
    $$PWD/mcp_geometry.cpp \
    $$PWD/mcp_measurements.cpp \
    $$PWD/mcp_toolbar.cpp \
    $$PWD/application_2d.cpp \
    $$PWD/command_line.cpp \
    $$PWD/vformulaproperty.cpp \
    $$PWD/vformulapropertyeditor.cpp \
    $$PWD/vtooloptionspropertybrowser.cpp

macx{
    HEADERS += $$PWD/macos_dock.h
    OBJECTIVE_SOURCES += $$PWD/macos_dock.mm
    LIBS += -framework AppKit
}
