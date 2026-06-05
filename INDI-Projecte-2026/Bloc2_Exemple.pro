TEMPLATE = app
QT += core gui widgets opengl

CONFIG += c++17

# --- GLM ---
macx: INCLUDEPATH += /opt/homebrew/include /usr/local/include
else: INCLUDEPATH += /dades/est/e9639924/q4/indi/altres/glm-master

# --- Classe Model (carregador d'OBJ de la UPC), un nivell per sobre ---
INCLUDEPATH += $$PWD/../Clase_Model

# --- RUTES ROBUSTES ---
# Injectem la ruta absoluta de l'arrel del projecte com a macro de compilacio.
# Aixi el codi troba shaders/ i ../Modelos_obj/ s'executi des d'on s'executi
# (terminal o Qt Creator des de build/Desktop-Debug).
DEFINES += PROJECT_DIR=\\\"$$PWD\\\"

FORMS += MyForm.ui

HEADERS += \
    MyForm.h \
    BL2GLWidget.h \
    MyGLWidget.h

SOURCES += \
    main.cpp \
    MyForm.cpp \
    BL2GLWidget.cpp \
    MyGLWidget.cpp \
    $$PWD/../Clase_Model/model.cpp

DISTFILES += \
    shaders/basicShader.frag \
    shaders/basicShader.vert
