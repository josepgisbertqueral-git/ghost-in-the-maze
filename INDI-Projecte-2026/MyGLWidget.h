// MyGLWidget.h
#include <QMouseEvent>
#include <QTimer>
#include <QColorDialog>
#include "BL2GLWidget.h"
#include "../Clase_Model/model.h"
#include "../assimp/Mesh.h"

using namespace glm;

class MyGLWidget : public BL2GLWidget {
    Q_OBJECT

public:
    // Constructor i destructor.
    MyGLWidget(QWidget *parent=0);
    ~MyGLWidget();

protected:
    // Mètodes virtuals que Qt (o la classe base BL2GLWidget) crida automàticament.
    // crida UN cop en crear el context GL
    void initializeGL( )  override;
    // crida a cada frame per redibuixar
    void paintGL( ) override;
    // crida quan canvia la mida del widget
    void resizeGL(int w, int h) override;
    // compila, linka i obté locations dels shaders
    void carregaShaders () override;

public slots:
    // Partida
    void startGame();

    // Gir de les monedes (rotarCoins el dispara el timer; atura/engega el controlen)
    void rotarCoins();
    void atura();
    void engega();

    // Connectats als controls de la UI (panell de la dreta)
    void canviaCamera();          // checkbox càmera 1a/3a persona
    void modeNit();               // checkbox mode nit
    void canviaGirMonedes(bool);  // checkbox gir monedes
    void canviaSol(int);          // dial/spinbox angle del sol (0..180)
    void canviaZoom(int);         // slider zoom
    void canviaPsy(int);          // slider/spinbox psy
    void canviaTheta(int);        // slider/spinbox theta
    void obreSelectorColor();       // botó color del sol

signals:
    // Cap a la UI: estat de la partida i text del comptador
    void coinsChanged(int recollides, int total);
    void coinsText(QString);      // text ja formatat per a l'etiqueta ("X/10 monedes")
    void gameWon();
    void gameOver();
    void mostraRestart(QString);  // canvia el text del botó a "Restart Game" en acabar

    // Sincronització teclat/ratolí -> controls de la UI (perquè reflecteixin l'estat)
    void setCamera(bool);   // tecla C  -> checkbox càmera
    void setModeNit(bool);  // tecla N  -> checkbox mode nit
    void setSol(int);       // tecles O/P -> dial + spinbox sol
    void setZoom(int);      // tecles +/- -> slider zoom
    void setPsy(int);       // arrossegar ratolí -> slider/spinbox psy
    void setTheta(int);     // arrossegar ratolí -> slider/spinbox theta

private:
    // Inicialització d'escena i partida
    void iniLaberint ();
    void iniEscena ();
    void generaMonedes();
    void netejaMonedes();

    // Càlculs geomètrics (capses contenidores, centre i radi)
    void calculaCapsaModel (Model &p, float &escala, float alcadaDesitjada, vec3 &CentreBase, vec3 &midesFinalsModels);
    void calculaCapsaLaberint(vec3 &Centre, vec3 *limits);
    void calculaCentreEscena(vec3 &Centre, float &radiEscena);

    // Il·luminació (sol i mode nit)
    void actualitzaPosicioSol();
    void actualitzaModeNit();

    // Recursos GPU (buffers)
    void creaBuffersCub ();
    void creaBuffersModels();

    // Càmera i matrius (vista i projecció)
    void iniCamera ();
    void iniSmallCamera();
    void transformView ();
    void transformProjection ();

    // Dibuix de l'escena
    void pintaLaberint();
    void creaTerra(int fila, int columna);
    void creaParets(int fila, int columna);
    void transformMorty();
    void transformGhost();
    void transformCoin(int fila, int columna);
    void transformTower(int fila, int columna);

    // Lògica del joc (moviment de personatges)
    void mouMorty(vec3 dirMorty, bool isKeyDown);
    void mouFantasma();

    // Esdeveniments d'entrada (teclat i ratolí)
    void keyPressEvent (QKeyEvent *event) override;
    void mousePressEvent (QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void mouseMoveEvent (QMouseEvent *event) override;

    // Aquest enum és per fer més llegible el cpp
    typedef enum { MORTY = 0, GHOST = 1, COIN = 2, TOWER = 3} ModelType;
    // Estat de la partida
    typedef enum { NOT_STARTED = 0, PLAYING = 1, WON = 2, LOST = 3 } GameState;
    GameState estatJoc = NOT_STARTED;
    static const int TOTAL_COINS = 10;

    // VAOs
    GLuint VAO_models[4];
    GLuint VAO_Cub;

    // AttrLocs
    GLuint normalLoc, matambLoc, matdiffLoc, matspecLoc, matshinLoc;

    // ULocs
    GLuint VMLoc, PMLoc;
    GLuint posLlumLoc, colLlumLoc, llumAmbientLoc;
    GLuint posLlanternaLoc, colLlanternaLoc;
    GLuint posFocusGhostLoc, colFocusGhostLoc;
    GLuint texUVLoc;
    GLuint textActivaLoc;
    GLuint normalActivaLoc;   // uniform per activar/desactivar el normal mapping

    // Focus de les monedes
    vec3 posMonedesMon[TOTAL_COINS];     // posicions en MÓN
    vec3 colMonedesVal[TOTAL_COINS];     // colors (vec3(0) = recollida)
    int  filaMoneda[TOTAL_COINS];        // fila al laberint (índex paral·lel)
    int  colMoneda[TOTAL_COINS];         // columna al laberint
    vec3 normMonedaMon;                  // direcció del focus (totes giren igual)

    GLuint posMonedesLoc;
    GLuint colMonedesLoc;
    GLuint normMonedaLoc;

    Mesh *meshParet = nullptr;
    Mesh *meshTorre = nullptr;

    // Capsa de la paret (block.obj), carregada amb assimp com la torre
    float escalaParet = 1.0f;
    vec3  centreBaseParet = vec3(0.0f);

    // Models
    Model models[4];

    // Arrays per operar amb els models
    vec3 centreBaseModels[4];
    vec3 midesFinalsModels[4];
    float escalaModels[4]; // -> Conté els factors d'escala necessaris per obtenir les mides desitjades dels models
    float alcadaDesitjada[4] = {1.5f, 0.65f, 0.5f, 6.0f}; // -> Conté les mides dels models que ens demana l'enunciat

    // Laberint
    static const int MATRIU_FILES = 20;
    static const int MATRIU_COLUMNES = 10;
    int laberint[MATRIU_FILES][MATRIU_COLUMNES] = {
        1,1,1,1,1,1,1,1,1,1,
        1,0,0,0,0,0,1,0,0,1,
        1,0,1,1,1,0,1,0,1,1,
        1,0,1,0,0,0,0,0,1,1,
        1,0,0,0,1,1,1,0,0,4,
        1,1,1,0,1,0,0,0,1,1,
        1,0,0,0,0,0,1,0,1,1,
        1,0,1,1,0,1,1,2,0,1,
        1,0,0,0,0,0,0,0,1,1,
        4,0,1,0,1,1,0,1,0,1,
        1,0,1,0,0,0,0,0,0,1,
        1,0,0,1,0,1,1,1,0,1,
        1,0,1,1,0,0,0,0,0,1,
        1,0,1,0,0,1,0,1,1,1,
        1,0,0,0,1,1,0,0,0,4,
        1,1,0,1,0,0,0,1,0,1,
        1,0,0,0,0,1,0,1,0,1,
        1,0,1,1,0,0,0,0,3,1,
        1,0,0,0,0,1,1,1,0,1,
        1,1,1,1,1,1,1,1,1,1
    };

    float alturaInicialLaberint = 1.1f; // -> Això ho deixem harcoded perque l'alçada del terra + les parets és fixa
    float alturaTerra = 0.1f; // Íbid amb alturaInicialLaberint
    int comptadorCoins;
    vec3 limits[2];
    vec3 centreBaseLaberint;

    // Array per guardar les TGs inicials dels models
    mat4 TGbase[4];

    // Càmera
    float fov, ra, znear, zfar, diametre, alpha_zoom, alpha_v;
    bool primeraPersona = false;
    bool isMiniCam = false;
    vec3 obs, vrp, up;

    // Escena
    float radiEscena;
    vec3 centreEscena;
    float angleSol = 90.0f;   // Angle d'elevació del sol en graus (0 = equador est, 90 = zenit, 180 = equador oest)
    bool modeNocturn = false;   // Mode dia/nit

    vec3 posLlumMon;   // Posició de la llum en coordenades de món (Increment 5)
    vec3 colLlumVal;   // Color del focus principal
    vec3 colSolUser = vec3(1.0f);   // Color del sol triat amb el color picker (mode dia)
    vec3 llumAmbVal;   // Llum ambient

    vec3 posLlanternaMon;     // Posició de la llanterna en MÓN (cap de Morty)
    vec3 colLlanternaVal;     // Color de la llanterna (groc quan està encesa, negre quan no)
    vec3 posFocusGhostMon;
    vec3 colFocusGhostVal;

    // Mouse move
    typedef enum { NONE = 0, CAMMOVE = 1, ZOOM = 2} Action;
    Action currentAction;
    int x, y;
    float psy, theta;

    // Morty
    float angleMorty;
    bool iniMorty = false;
    vec3 posMorty, dirMorty;

    // Gir monedes
    QTimer timerCoins;
    bool gir = true;
    float angleCoins;

    //Fantasma
    float angleFantasma;
    bool iniFantasma = false;
    vec3 posFantasma, dirFantasma;

    float fovMin = radians(10.0f);
    float fovMax = radians(150.0f);

    float modifier;

};
