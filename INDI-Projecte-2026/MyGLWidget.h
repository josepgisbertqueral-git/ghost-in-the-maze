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
        MyGLWidget(QWidget *parent=0);
        ~MyGLWidget();

    protected:
        // initializeGL - Aqui incluim les inicialitzacions del contexte grafic.
        void initializeGL( )  override;
        // paintGL - Mètode cridat cada cop que cal refrescar la finestra.
        // Tot el que es dibuixa es dibuixa aqui.
        void paintGL( ) override;
        // carreguem els shaders, els compilem i els linkem
        void carregaShaders () override;
        // controlem la mida del viewport
        void resizeGL(int w, int h) override;

    public slots:
        void rotarCoins();
        void startGame();

        // Métodes relatius al gir de les monedes
        void atura();
        void engega();

        // Slots connectats als controls de la UI (panell de la dreta)
        void changeCamera();          // checkbox càmera 1a/3a persona
        void modeNit();               // checkbox mode nit
        void changeGirMonedes(bool);  // checkbox gir monedes
        void changeSol(int);          // dial/spinbox angle del sol (0..180)
        void changeZoom(int);         // slider zoom
        void changePsy(int);          // slider/spinbox psy
        void changeTheta(int);        // slider/spinbox theta
        void openColorPicker();       // botó color del sol

    signals:
        void coinsChanged(int recollides, int total);
        void coinsText(QString);      // text ja formatat per a l'etiqueta ("X/10 monedes")
        void gameWon();
        void gameOver();
        void mostraRestart(QString);  // canvia el text del botó a "Restart Game" en acabar

        // Signals per actualitzar els controls de la UI quan s'usen les tecles
        void setCamera(bool);   // tecla C  -> checkbox càmera
        void setModeNit(bool);  // tecla N  -> checkbox mode nit
        void setSol(int);       // tecles O/P -> dial + spinbox sol
        void setZoom(int);      // tecles +/- -> slider zoom
        void setPsy(int);       // arrossegar ratolí -> slider/spinbox psy
        void setTheta(int);     // arrossegar ratolí -> slider/spinbox theta

    private:

        // Inicialització VBA i VBO cub
        void creaBuffersCub ();
        // Inicialització VBAs i VBOs models
        void creaBuffersModels();

        // TGs models
        void transformMorty();
        void transformGhost();
        void transformCoin(int fila, int columna);
        void transformTower(int fila, int columna);

        // VM i PM transforms
        void transformView ();
        void transformProjection ();

        // Funció que agafa el model del cub i el modifica en alçada per  anar creant el terra
        // allà on marca la inicialització del laberint
        void creaTerra(int fila, int columna);

        // Fem el mateix amb les parets
        void creaParets(int fila, int columna);

        // Funció que pinta el terra i les parets del laberint alhora
        void pintaLaberint();

        // Calcula la capsa contenidora d'un Model p
        // retornant el centre de la seva base a CentreBase, i el factor
        // d'escala necessari per a que la seva alçada sigui alcadaDesitjada.
        void calculaCapsaModel (Model &p, float &escala, float alcadaDesitjada, vec3 &CentreBase, vec3 &midesFinalsModels);

        // Calcula la capsa contenidora del laberint, retornant el centre a Centre i els màxims i minims del laberint a limits
        void calculaCapsaLaberint(vec3 &Centre, vec3 *limits);

        // Calcula el centre i radi de l'escena, retornant el centre a Centre i el radi a radiEscena
        void calculaCentreEscena(vec3 &Centre, float &radiEscena);

        // Recalcula la posició del sol en món segons angleSol
        void actualitzaPosicioSol();

        // Activa/desactiva el mode nit automàticament segons l'altura del sol
        void actualitzaModeNit();

        // Inicialitza l'escena
        void iniEscena ();
        // Inicialitza la camera general
        void iniCamera ();
        // Inicialitza el minimapa
        void iniSmallCamera();
        // Inicialitza la matriu del laberint
        void iniLaberint ();

        // Genera 10 monedes en caselles de terra (separat de iniLaberint)
        void generaMonedes();
        // Neteja les monedes que quedin al laberint (les torna a terra)
        void netejaMonedes();

        // API events
        void keyPressEvent (QKeyEvent *event) override;
        void mousePressEvent (QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *) override;
        void mouseMoveEvent (QMouseEvent *event) override;

        //Controlador de moviment del jugador. Actualitza el comptadorintern de monedes si passa per sobre d'una.
        void mouMorty(vec3 dirMorty, bool isKeyDown);

        //Controlador de moviment del fantasma
        void mouFantasma();

        // aquest enum és per fer més llegible el cpp
        typedef enum { MORTY = 0, GHOST = 1, COIN = 2, TOWER = 3} ModelType;
        // estat de la partida
        typedef enum { NOT_STARTED = 0, PLAYING = 1, WON = 2, LOST = 3 } GameState;
        GameState gameState = NOT_STARTED;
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
            1,0,0,0,1,0,0,0,1,1,
            1,0,1,0,0,0,0,0,1,1,
            4,0,1,1,0,1,0,0,1,1,
            1,1,1,1,1,0,0,1,1,1,
            1,1,0,0,0,0,1,1,0,1,
            1,1,0,1,0,1,1,1,0,1,
            1,1,0,1,0,0,1,0,0,1,
            1,0,0,1,1,0,1,0,1,1,
            1,1,0,0,0,0,0,2,0,1,
            1,0,0,0,0,1,0,0,0,1,
            1,0,0,1,0,1,1,1,0,1,
            1,0,0,1,3,0,0,0,0,1,
            1,0,1,1,1,1,1,1,1,1,
            1,0,1,0,0,0,0,0,0,1,
            1,0,1,0,1,1,1,0,0,1,
            1,0,0,0,1,0,0,0,1,1,
            1,0,1,0,0,0,1,1,0,4,
            1,0,1,0,0,0,0,0,0,1,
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
