#-------------------------------------------------
#
# Project created by QtCreator 2015-05-12T14:51:43
#
#-------------------------------------------------
QT       += core gui
QT       += svg
QT       += opengl
QT       += network
QT       += concurrent
DEFINES  += WIN32 QT_DLL QT_OPENGL_LIB QT_WIDGETS_LIB
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = STL_3D1
TEMPLATE = app
CONFIG   += c++11
CONFIG  += qml_debug

UI_DIR=./UI
MOC_DIR=./moc
RCC_DIR=./rcc
OBJECTS_DIR=./obj

LIBS += -lDbgHelp

FORMS    += \
    UI/b93dmain.ui \
    UI/about.ui

RESOURCES += \
    img.qrc \
    translation.qrc
RC_FILE += lp.rc

HEADERS += \
    gcodegenerator.h \
       version.h\
	b9layout/about.h \
    b9layout/b9layout.h \
    b9layout/b9layoutprojectdata.h \
    b9layout/b9modelinstance.h \
	b9layout/b9modelloader.h \
    b9layout/b9modelwriter.h \
    b9layout/b9verticaltricontainer.h \
	b9layout/filedefine.h \
    b9layout/geometricfunctions.h \
    b9layout/loadingbar.h \
    b9layout/logfilemanager.h \
    b9layout/modeldata.h \
	b9layout/OS_GL_Wrapper.h \
    b9layout/OS_Wrapper_Functions.h \
    b9layout/segment.h \
    b9layout/slice.h \
    b9layout/triangle3d.h \
    b9layout/worldview.h \  
    b9layout/b9AttachmentData.h \
    b9layout/b9Modelstructure.h \
    support/libs/clipper/clipper.hpp \
    support/libs/poly2tri/common/shapes.h \
    support/libs/poly2tri/common/utils.h \
    support/libs/poly2tri/sweep/advancing_front.h \
    support/libs/poly2tri/sweep/cdt.h \
    support/libs/poly2tri/sweep/sweep.h \
    support/libs/poly2tri/sweep/sweep_context.h \
    support/libs/poly2tri/poly2tri.h \
    support/utils/floatpoint.h \
    support/utils/intpoint.h \
    support/utils/polygon.h \
    support/utils/linearAlg2D.h

SOURCES += \
    b9layout/about.cpp \
    b9layout/b9layout.cpp \
    b9layout/b9layoutprojectdata.cpp \
    b9layout/b9modelinstance.cpp \
    b9layout/b9modelloader.cpp \
    b9layout/b9modelwriter.cpp \
    b9layout/b9verticaltricontainer.cpp \
    b9layout/geometricfunctions.cpp \
    b9layout/loadingbar.cpp \
    b9layout/logfilemanager.cpp \
    b9layout/main.cpp \
    b9layout/modeldata.cpp \
    b9layout/OS_Wrapper_Functions.cpp \
    b9layout/segment.cpp \
    b9layout/slice.cpp \
    b9layout/triangle3d.cpp \
    b9layout/worldview.cpp \
    gcodegenerator.cpp\
    b9layout/b9AttachmentData.cpp \
    b9layout/b9Modelstructure.cpp \
    support/libs/clipper/clipper.cpp \
    support/libs/poly2tri/common/shapes.cpp \
    support/libs/poly2tri/sweep/advancing_front.cpp \
    support/libs/poly2tri/sweep/cdt.cpp \
    support/libs/poly2tri/sweep/sweep.cpp \
    support/libs/poly2tri/sweep/sweep_context.cpp \
    support/utils/linearAlg2D.cpp
    
OTHER_FILES +=

TRANSLATIONS = Language/c_zh.ts \
               Language/c_en.ts

contains(QT_ARCH, i386){
INCLUDEPATH += $(GLUT64)\include
LIBS +=  -L$(GLUT32)\lib \
    -lopengl32 \
    -lglu32 \
#    -lfreeglut  \
    -lws2_32 \
    -lshell32
}else {
INCLUDEPATH += $(GLUT32)\include
LIBS += -L$(GLUT64)\lib \
    -lopengl32 \
    -lglu32 \
#    -lfreeglut  \
    -lws2_32 \
    -lshell32
}
