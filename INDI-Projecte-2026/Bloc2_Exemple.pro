TEMPLATE = app
QT += core gui widgets opengl
CONFIG += c++17

INCLUDEPATH += /usr/include
INCLUDEPATH += $$PWD/../Clase_Model

# === NOU: capçaleres de la carpeta assimp/ del professor ===
INCLUDEPATH += $$PWD/../assimp
INCLUDEPATH += $$PWD/../assimp/include
INCLUDEPATH += $$PWD/../assimp/3rdparty

DEFINES += PROJECT_DIR=\\\"$$PWD\\\"

FORMS += MyForm.ui

HEADERS += \
    MyForm.h \
    BL2GLWidget.h \
    MyGLWidget.h \
    # === NOU: capçaleres del kit del professor ===
    $$PWD/../assimp/Mesh.h \
    $$PWD/../assimp/ogldev_util.h \
    $$PWD/../assimp/ogldev_texture.h \
    $$PWD/../assimp/ogldev_types.h \
    $$PWD/../assimp/3rdparty/stb_image.h \
    $$PWD/../assimp/3rdparty/stb_image_write.h

SOURCES += \
    main.cpp \
    MyForm.cpp \
    BL2GLWidget.cpp \
    MyGLWidget.cpp \
    $$PWD/../Clase_Model/model.cpp \
    # === NOU: fitxers .cpp del kit del professor ===
    $$PWD/../assimp/Mesh.cpp \
    $$PWD/../assimp/ogldev_util.cpp \
    $$PWD/../assimp/ogldev_texture.cpp \
    $$PWD/../assimp/3rdparty/stb_image.cpp

# === NOU: enllaç amb la llibreria assimp del sistema ===
LIBS += -lassimp

DISTFILES += \
    shaders/basicShader.frag \
    shaders/basicShader.vert
