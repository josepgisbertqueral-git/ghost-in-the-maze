// MyGLWidget.cpp
#include "MyGLWidget.h"
#include <QSurfaceFormat>
#include <iostream>
#include <stdio.h>
#include <utility>
#include <random>

#define CHECK() printOglError(__FILE__, __LINE__, __FUNCTION__)
#define DEBUG(text) std::cout << __FILE__ << " " << __LINE__ << " " << __FUNCTION__ << ":"<<text<<std::endl;

using namespace glm;

MyGLWidget::MyGLWidget(QWidget *parent):BL2GLWidget(parent) {
    QSurfaceFormat f = QSurfaceFormat::defaultFormat();
    f.setDepthBufferSize(24);
    setFormat(f);
}

MyGLWidget::~MyGLWidget() {
}

void MyGLWidget::initializeGL ( ){

    BL2GLWidget::initializeGL();
    DEBUG("InitializeGL");
    glEnable(GL_DEPTH_TEST);
    creaBuffersCub();
    creaBuffersModels();

    meshParet = new Mesh(this, vertexLoc, normalLoc, texUVLoc, matdiffLoc, matspecLoc, matambLoc, matshinLoc);
    meshParet->LoadMesh(std::string(PROJECT_DIR) + "/../Modelos_obj/block.obj");

    // El block.obj té coordenades molt grans (~209 unitats), així que calculem la seva
    // capsa des del bounding box del Mesh per escalar-lo a 1 unitat (una casella) i centrar-lo.
    vec3 bbminP = meshParet->GetBBMin();
    vec3 bbmaxP = meshParet->GetBBMax();
    escalaParet = 1.0f / (bbmaxP.y - bbminP.y);
    centreBaseParet = vec3((bbminP.x + bbmaxP.x) / 2.0f, bbminP.y, (bbminP.z + bbmaxP.z) / 2.0f);

    meshTorre = new Mesh(this, vertexLoc, normalLoc, texUVLoc, matdiffLoc, matspecLoc, matambLoc, matshinLoc);
    meshTorre->LoadMesh(std::string(PROJECT_DIR) + "/../Modelos_obj/tower.obj");

    // La torre es carrega amb assimp (meshTorre), no amb model.cpp, així que calculem
    // la seva capsa contenidora a partir del bounding box del Mesh. És la mateixa
    // fórmula que calculaCapsaModel(), però fent servir GetBBMin()/GetBBMax().
    vec3 bbminT = meshTorre->GetBBMin();
    vec3 bbmaxT = meshTorre->GetBBMax();
    escalaModels[TOWER]      = alcadaDesitjada[TOWER] / (bbmaxT.y - bbminT.y);
    centreBaseModels[TOWER]  = vec3((bbminT.x + bbmaxT.x) / 2.0f, bbminT.y, (bbminT.z + bbmaxT.z) / 2.0f);
    midesFinalsModels[TOWER] = vec3((bbmaxT.x - bbminT.x) * escalaModels[TOWER], alcadaDesitjada[TOWER], (bbmaxT.z - bbminT.z) * escalaModels[TOWER]);

    iniLaberint();
    generaMonedes();
    iniEscena();

    glUseProgram(program->programId());
    glUniform1i(textActivaLoc, 0);
    glUniform1i(glGetUniformLocation(program->programId(), "textura"), 0);
    glUniform1i(glGetUniformLocation(program->programId(), "normalMap"), 1);
    glUniform1i(normalActivaLoc, 0);

    setFocus();

    startGame();
    estatJoc = NOT_STARTED;
}

// Es crida a cada frame. Pinta l'escena dues vegades: primer a tota la finestra
// amb la càmera principal, i després en un requadre petit a baix a la dreta amb
// la vista del minimapa.
void MyGLWidget::paintGL(){

    // --- Vista principal (ocupa tota la finestra) ---
    glViewport(0, 0, ample, alt);

    // Fons del cel. De dia, parteixo d'un blau i l'atenuo amb l'altura del sol:
    // sin(angleSol) val 1 quan el sol és al zenit i 0 quan toca l'horitzó, per
    // tant el cel s'enfosqueix sol a mesura que es fa fosc. De nit, el deixo negre.
    vec3 colCel = vec3(0.0f);
    if (!modeNocturn) {
        float altura = sin(radians(angleSol));
        colCel = vec3(0.5f, 0.7f, 1.0f) * altura;
    }

    glClearColor(colCel.r, colCel.g, colCel.b, 1.0);
    glClear (GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    isMiniCam = false;          // marca que ara dibuixem amb la càmera normal
    iniCamera();
    pintaLaberint();

    // --- Mides del requadre del minimapa ---
    // El vull amb relació d'aspecte 16:9 i ocupant un 40% de la finestra, però
    // sense passar-me d'alçada (per si la finestra queda més ampla que alta).
    float raMini = 16.0 / 9.0;
    float proportion = 0.4;
    float ampleMini = ample * proportion;
    float altMini = ampleMini/raMini;

    if (altMini > alt*proportion){
        altMini = alt * proportion;
        ampleMini = ampleMini * raMini;
    }

    // El situo a la cantonada inferior dreta
    float xPosMini = ample - ampleMini;
    float yPosMini = 0;

    // --- Vista del minimapa ---
    // Faig servir glScissor perquè el glClear només esborri el requadre petit
    // (i no tota la finestra) i així poder pintar-hi a sobre la vista aèria.
    glViewport(xPosMini, yPosMini, ampleMini, altMini);
    glClearColor(1.0, 1.0, 1.0, 1.0);
    glEnable(GL_SCISSOR_TEST);
    glScissor(xPosMini, yPosMini, ampleMini, altMini);
    glClear (GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);

    isMiniCam = true;           // ara la càmera passa a ser la del minimapa
    iniSmallCamera();
    pintaLaberint();

    glBindVertexArray (0);
}

// Qt la crida quan canvia la mida del widget. Recalcula la relació d'aspecte i la matriu de projecció.
void MyGLWidget::resizeGL(int w, int h){
    BL2GLWidget::resizeGL(w,h);

    ra = float(ample)/float(alt);
    psy = 45.0f;
    theta = 45.0f;

    transformProjection();
}

// Connecta (un sol cop) el timer que fa girar les monedes i inicialitza la llavor del generador aleatori.
void MyGLWidget::iniLaberint(){
    connect(&timerCoins,SIGNAL(timeout()),this,SLOT(rotarCoins()));
    timerCoins.start(80);
    srand (time(NULL));
}

// Reinicia l'estat de l'escena (angles, direccions, comptadors) i recalcula centre/radi de l'escena i la llum del sol.
void MyGLWidget::iniEscena(){
    angleMorty = 0.0f;
    dirMorty = {0.0f, 0.0f, 1.0f};

    angleFantasma = 0.0f;
    dirFantasma = {0.0f, 0.0f, 1.0f};

    comptadorCoins = 0;
    radiEscena = 0;
    modifier = 0;

    calculaCapsaLaberint(centreBaseLaberint, limits);
    centreEscena = centreBaseLaberint;
    calculaCentreEscena(centreEscena, radiEscena);

    // Posició de la llum en MÓN, sobre el centre de l'escena
    actualitzaPosicioSol();
    colLlumVal = vec3(1.0f, 1.0f, 1.0f);
    llumAmbVal = vec3(0.35f, 0.35f, 0.35f);
}

// Reinicia la partida: regenera monedes, omple les dades dels focus de cada moneda, recol·loca Morty i el fantasma a les caselles inicials i passa a PLAYING.
void MyGLWidget::startGame(){
    makeCurrent();

    // Reset complet de l'escena
    netejaMonedes();
    generaMonedes();
    iniEscena();

    // Omplim les dades dels focus de les monedes
    int idx = 0;
    for (int i = 0; i < MATRIU_FILES; i++) {
        for (int j = 0; j < MATRIU_COLUMNES; j++) {
            if (laberint[i][j] == 5) {
                filaMoneda[idx] = i;
                colMoneda[idx]  = j;
                posMonedesMon[idx] = vec3((float)j, alturaTerra + alcadaDesitjada[COIN] * 0.5f, (float)i);
                colMonedesVal[idx] = vec3(1.0f, 1.0f, 0.5f);
                idx++;
            }
        }
    }

    // Direcció inicial del focus (cap a +Z; es recalcularà a rotarCoins)
    normMonedaMon = vec3(0.0f, 0.0f, 1.0f);

    // Reposicionem Morty i el fantasma a les seves caselles inicials del laberint (els valors 2 = inici Morty, 3 = inici fantasma)
    for(int i = 0; i < MATRIU_FILES; i++) {
        for(int j = 0; j < MATRIU_COLUMNES; j++) {
            if(laberint[i][j] == 2) posMorty = vec3(j, alturaTerra, i);
            if(laberint[i][j] == 3) posFantasma = vec3(j, alturaTerra, i);
        }
    }

    estatJoc = PLAYING;

    // Avisem la UI: 0 monedes recollides de TOTAL_COINS
    emit coinsChanged(0, TOTAL_COINS);
    emit coinsText(QString("%1/%2 monedes").arg(0).arg(TOTAL_COINS));

    transformView();
    transformProjection();
    update();
}

// Torna a terra (0) qualsevol casella que encara tingui moneda (5).
// S'usa abans de regenerar perquè no s'acumulin.
void MyGLWidget::netejaMonedes(){
    for(int i = 0; i < MATRIU_FILES; i++) {
        for(int j = 0; j < MATRIU_COLUMNES; j++) {
            if(laberint[i][j] == 5)
                laberint[i][j] = 0;
        }
    }
}

// Col·loca TOTAL_COINS monedes en caselles buides triades a l'atzar.
void MyGLWidget::generaMonedes(){
    int coinCount = 0;

    // Generador de valor aleatoris
    std::random_device rd2;
    std::uniform_int_distribution<int> randomFila(1,18);

    std::random_device rd;
    std::uniform_int_distribution<int> randomColumna(1,8);

    while(coinCount < TOTAL_COINS) {
        int i = randomFila(rd2);
        int j = randomColumna(rd);
        if(laberint[i][j] == 0){
            laberint[i][j] = 5;
            coinCount++;
        }
    }
}

// Calcula la capsa contenidora d'un Model carregat amb model.cpp:
// escala per a l'alçada desitjada, centre de la base i mides finals.
void MyGLWidget::calculaCapsaModel(Model &p, float &escala, float alcadaDesitjada, vec3 &CentreBase, vec3 &midesFinalsModels){

    vec3 min, max;

    // Inicialitzem màxims i mínims als valors del primer vèrtex del model
    min.x = max.x = p.vertices()[0];
    min.y = max.y = p.vertices()[1];
    min.z = max.z = p.vertices()[2];

    // Fem un recorregut per tots els següents vèrtexs per trobar màxims i mínims
    for (unsigned int i = 3; i < p.vertices().size(); i+=3)
    {
        //x
        if (p.vertices()[i+0] < min.x)
            min.x = p.vertices()[i+0];
        if (p.vertices()[i+0] > max.x)
            max.x = p.vertices()[i+0];

        //y
        if (p.vertices()[i+1] < min.y)
            min.y = p.vertices()[i+1];
        if (p.vertices()[i+1] > max.y)
            max.y = p.vertices()[i+1];

        //z
        if (p.vertices()[i+2] < min.z)
            min.z = p.vertices()[i+2];
        if (p.vertices()[i+2] > max.z)
            max.z = p.vertices()[i+2];
    }

    escala = alcadaDesitjada/(max.y-min.y);

    midesFinalsModels[0] = (max.x - min.x) * escala;
    midesFinalsModels[1] = alcadaDesitjada;
    midesFinalsModels[2] = (max.z - min.z) * escala;

    CentreBase[0] = (min.x+max.x)/2.0;
    CentreBase[1] = min.y;
    CentreBase[2] = (min.z+max.z)/2.0;
}

// Calcula centre i límits del laberint a partir de les dimensions de la matriu.
// Calcula la capsa que conté el laberint pla (sense comptar encara les torres).
// Deixa a 'limits' la cantonada mínima i la màxima, i a 'Centre' el seu punt mig.
void MyGLWidget::calculaCapsaLaberint(vec3 &Centre, vec3 *limits){

    // Cantonada mínima: l'origen (0,0,0)
    limits[0].x = 0.0f;
    limits[0].y = 0.0f;
    limits[0].z = 0.0f;

    // Cantonada màxima: l'última columna/fila en X i Z, i l'alçada del laberint en Y
    limits[1].x = MATRIU_COLUMNES-1;
    limits[1].y = alturaInicialLaberint;
    limits[1].z = MATRIU_FILES-1;

    // El centre és el punt mig entre les dues cantonades
    Centre[0] = (limits[0].x + limits[1].x)/2.0;
    Centre[1] = (limits[0].y + limits[1].y)/2.0;
    Centre[2] = (limits[0].z + limits[1].z)/2.0;
}

// Parteix de la capsa del laberint i l'eixampla per cada costat on hi ha una torre,
// perquè aquestes sobresurten del laberint. Després torna a treure el centre i, a
// partir de la diagonal de la capsa, el radi de l'esfera que envolta tota l'escena
// (això ho fa servir la càmera per enquadrar-ho tot).
void MyGLWidget::calculaCentreEscena(vec3 &Centre, float &radiEscena){

    // Un índex per recórrer cada vora del laberint
    int i, j, k, l;
    i = j = k = l = 0;

    // Per cada vora, busco si hi ha alguna torre (casella amb valor 4). Si en trobo
    // una, desplaço aquell límit cap enfora tant com ocupa la torre en aquell eix.

    // Vora esquerra (primera columna)
    while (i < MATRIU_FILES) {
        if (laberint[i][0] == 4) {
            limits[0].x -= midesFinalsModels[TOWER].x;
            break;
        } else {
            i++;
        }
    }

    // Vora dreta (última columna)
    while (j < MATRIU_FILES) {
        if (laberint[j][MATRIU_COLUMNES-1] == 4) {
            limits[1].x += midesFinalsModels[TOWER].x;
            break;
        } else {
            j++;
        }
    }

    // Vora de dalt (primera fila)
    while (k < MATRIU_COLUMNES) {
        if (laberint[0][k] == 4) {
            limits[0].z -= midesFinalsModels[TOWER].z;
            break;
        } else {
            k++;
        }
    }

    // Vora de baix (última fila)
    while (l < MATRIU_COLUMNES) {
        if (laberint[MATRIU_FILES-1][l] == 4) {
            limits[1].z += midesFinalsModels[TOWER].z;
            break;
        } else {
            l++;
        }
    }

    // Sempre hi ha almenys una torre, així que pujo el límit superior en Y fins a
    // l'alçada de la torre (per damunt del laberint).
    limits[1].y = midesFinalsModels[TOWER].y+alturaTerra;

    // Centre de la capsa ja ampliada
    Centre[0] = (limits[0].x + limits[1].x)/2.0;
    Centre[1] = (limits[0].y + limits[1].y)/2.0;
    Centre[2] = (limits[0].z + limits[1].z)/2.0;

    // Radi = meitat de la diagonal de la capsa (distància del centre a una cantonada)
    radiEscena = sqrt(pow(limits[1].x - limits[0].x, 2) + pow(limits[1].y - limits[0].y, 2) + pow(limits[1].z - limits[0].z, 2)) / 2.0f;
}

// Situa el sol sobre un meridià de l'esfera de l'escena segons angleSol (0º horitzó → 90º zenit → 180º horitzó oposat).
void MyGLWidget::actualitzaPosicioSol() {
    float rad = radians(angleSol);
    posLlumMon = centreEscena + radiEscena * vec3(cos(rad), sin(rad), 0.0f);
}

// Activa/desactiva el mode nit automàticament quan el sol és prop de l'horitzó.
void MyGLWidget::actualitzaModeNit() {
    // El sol és baix prop de l'horitzó (angleSol prop de 0 o 180).
    // Per sota del llindar -> mode nit; per sobre -> mode dia.
    const float llindar = 20.0f;
    bool nit = (angleSol < llindar) || (angleSol > 180.0f - llindar);
    if (nit != modeNocturn) {
        modeNocturn = nit;
        emit setModeNit(modeNocturn); // sincronitza el checkbox de la UI
    }
}

// Obté els identificadors (locations) de tots els atributs i uniforms del
// shader: matrius PM/VM, materials, llums, focus de monedes i textures.
void MyGLWidget::carregaShaders(){

    BL2GLWidget::carregaShaders();

    normalLoc = glGetAttribLocation (program->programId(), "normal");
    matambLoc = glGetAttribLocation (program->programId(), "ambient");
    matdiffLoc = glGetAttribLocation (program->programId(), "difusa");
    matspecLoc = glGetAttribLocation (program->programId(), "especular");
    matshinLoc = glGetAttribLocation (program->programId(), "brillor");

    // Obtenim identificador dels uniforms
    PMLoc = glGetUniformLocation(program->programId(), "PM");
    VMLoc = glGetUniformLocation(program->programId(), "VM");

    posLlumLoc     = glGetUniformLocation(program->programId(), "posLlum");
    colLlumLoc     = glGetUniformLocation(program->programId(), "colLlum");
    llumAmbientLoc = glGetUniformLocation(program->programId(), "llumAmbient");
    posLlanternaLoc = glGetUniformLocation(program->programId(), "posLlanterna");
    colLlanternaLoc = glGetUniformLocation(program->programId(), "colLlanterna");
    posFocusGhostLoc = glGetUniformLocation(program->programId(), "posFocusGhost");
    colFocusGhostLoc = glGetUniformLocation(program->programId(), "colFocusGhost");
    posMonedesLoc  = glGetUniformLocation(program->programId(), "posMonedes");
    colMonedesLoc  = glGetUniformLocation(program->programId(), "colMonedes");
    normMonedaLoc  = glGetUniformLocation(program->programId(), "normMonedaSCO");
    texUVLoc      = glGetAttribLocation(program->programId(), "texUV");
    textActivaLoc = glGetUniformLocation(program->programId(), "textActiva");
    normalActivaLoc = glGetUniformLocation(program->programId(), "normalActiva");

}

// Crea el VAO/VBOs del cub unitari (s'usa per al terra). Hi puja posicions, normals i els quatre components del material.
// Prepara el VAO/VBOs d'un cub unitari (0..1 en cada eix). El faig servir tant per
// al terra (aplanat) com per a les parets. Defineixo a mà els 8 vèrtexs, les 12
// triangles (36 vèrtexs), les normals per cara i un material per vèrtex.
void MyGLWidget::creaBuffersCub() {
    // Els 8 cantons del cub
    vec3 vertexs[8] = {
        /* 0*/ vec3( 0.0, 0.0, 0.0),  /* 1*/ vec3( 1.0, 0.0, 0.0),
        /* 2*/ vec3( 0.0, 1.0, 0.0),  /* 3*/ vec3( 1.0, 1.0, 0.0),
        /* 4*/ vec3( 0.0, 0.0, 1.0),  /* 5*/ vec3( 1.0, 0.0, 1.0),
        /* 6*/ vec3( 0.0, 1.0, 1.0),  /* 7*/ vec3( 1.0, 1.0, 1.0)
    };

    // Repeteixo els cantons per formar les 2 triangles de cada cara (12 en total)
    vec3 poscub[36] = {  // 12 triangles
        vertexs[0], vertexs[2], vertexs[1],
        vertexs[1], vertexs[2], vertexs[3],
        vertexs[5], vertexs[1], vertexs[7],
        vertexs[1], vertexs[3], vertexs[7],
        vertexs[2], vertexs[6], vertexs[3],
        vertexs[3], vertexs[6], vertexs[7],
        vertexs[0], vertexs[4], vertexs[6],
        vertexs[0], vertexs[6], vertexs[2],
        vertexs[0], vertexs[1], vertexs[4],
        vertexs[1], vertexs[5], vertexs[4],
        vertexs[4], vertexs[5], vertexs[6],
        vertexs[5], vertexs[7], vertexs[6]
    };

    // Una normal per cada una de les 6 cares; després l'assigno als 6 vèrtexs de la cara
    vec3 normals[6] = {
        /* 0*/ vec3( 1.0, 0.0,  0.0),  /* 1*/ vec3( -1.0, 0.0, 0.0),
        /* 2*/ vec3( 0.0, 1.0,  0.0),  /* 3*/ vec3( 0.0, -1.0, 0.0),
        /* 4*/ vec3( 0.0, 0.0,  1.0),  /* 5*/ vec3( 0.0, 0.0, -1.0)
    };
    vec3 normcub[36] = {
        normals[5], normals[5], normals[5],
        normals[5], normals[5], normals[5],
        normals[0], normals[0], normals[0],
        normals[0], normals[0], normals[0],
        normals[2], normals[2], normals[2],
        normals[2], normals[2], normals[2],
        normals[1], normals[1], normals[1],
        normals[1], normals[1], normals[1],
        normals[3], normals[3], normals[3],
        normals[3], normals[3], normals[3],
        normals[4], normals[4], normals[4],
        normals[4], normals[4], normals[4]
    };

    // Material base del cub (ambient, difusa, especular i brillantor)
    vec3 amb, diff, spec;
    float shin;
    amb = vec3(0.1,0.0,0.0);
    diff = vec3(0.6,0.5,0.5);
    spec = vec3(0.6,0.6,0.6);
    shin = 100;

    // Repeteixo la component ambient per als 36 vèrtexs (mateix material a tot el cub)
    vec3 matambcub[36] = {
        amb, amb, amb, amb, amb, amb,
        amb, amb, amb, amb, amb, amb,
        amb, amb, amb, amb, amb, amb,
        amb, amb, amb, amb, amb, amb,
        amb, amb, amb, amb, amb, amb,
        amb, amb, amb, amb, amb, amb
    };
    float a = 0.5;
    vec3 diff1 = vec3(0.6,0.0,0.0);
    vec3 matdiffcub[36] = {
        diff, diff, diff1, diff, diff, diff,
        diff, diff, diff1, diff, diff, diff,
        diff*a, diff*a, diff1*a, diff*a, diff*a, diff1*a,
        diff, diff, diff1, diff, diff, diff,
        diff, diff, diff1, diff, diff, diff,
        diff, diff, diff1, diff, diff, diff
    };
    vec3 matspeccub[36] = {
        spec, spec, spec, spec, spec, spec,
        spec, spec, spec, spec, spec, spec,
        spec, spec, spec, spec, spec, spec,
        spec, spec, spec, spec, spec, spec,
        spec, spec, spec, spec, spec, spec,
        spec, spec, spec, spec, spec, spec
    };
    float matshincub[36] = {
        shin, shin, shin, shin, shin, shin,
        shin, shin, shin, shin, shin, shin,
        shin, shin, shin, shin, shin, shin,
        shin, shin, shin, shin, shin, shin,
        shin, shin, shin, shin, shin, shin,
        shin, shin, shin, shin, shin, shin
    };

    // Creo el VAO del cub i 6 VBOs (un per atribut: posició, normal i els 4 del material)
    glGenVertexArrays(1, &VAO_Cub);
    glBindVertexArray(VAO_Cub);

    GLuint VBO_Cub[6];
    glGenBuffers(6, VBO_Cub);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Cub[0]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(poscub), poscub, GL_STATIC_DRAW);

    // Posicions -> atribut vertexLoc
    glVertexAttribPointer(vertexLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(vertexLoc);

    glBindBuffer(GL_ARRAY_BUFFER, VBO_Cub[1]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(normcub), normcub, GL_STATIC_DRAW);

    // Normals -> atribut normalLoc
    glVertexAttribPointer(normalLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(normalLoc);

    // A partir d'aquí pujo els 4 components del material (en comptes d'un color pla)
    // Ambient
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Cub[2]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(matambcub), matambcub, GL_STATIC_DRAW);

    glVertexAttribPointer(matambLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(matambLoc);

    // Difusa
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Cub[3]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(matdiffcub), matdiffcub, GL_STATIC_DRAW);

    glVertexAttribPointer(matdiffLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(matdiffLoc);

    // Especular
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Cub[4]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(matspeccub), matspeccub, GL_STATIC_DRAW);

    glVertexAttribPointer(matspecLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(matspecLoc);

    // Brillantor (shininess): és 1 sol float per vèrtex
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Cub[5]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(matshincub), matshincub, GL_STATIC_DRAW);

    glVertexAttribPointer(matshinLoc, 1, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(matshinLoc);

    glBindVertexArray(0);
}

// Crea els VAO/VBOs de Morty, fantasma i moneda.
// Puja vèrtexs, normals, color base i els quatre components del material.
void MyGLWidget::creaBuffersModels() {

    //Carreguem models
    // NOTA: la torre NO es carrega aquí amb model.cpp perquè tower.obj és molt gran
    // i el parser de model.cpp és lentíssim (penja el programa). La torre es carrega
    // amb assimp (meshTorre) a initializeGL, igual que les parets.
    models[MORTY].load(std::string(PROJECT_DIR) + "/../Modelos_obj/Morty.obj");
    models[GHOST].load(std::string(PROJECT_DIR) + "/../Modelos_obj/Fantasma.obj");
    models[COIN].load(std::string(PROJECT_DIR) + "/../Modelos_obj/Coin.obj");

    glGenVertexArrays(3, VAO_models);

    //VAOs i VBOs models (només MORTY, GHOST i COIN; la torre va amb assimp)
    for (int i = 0; i < 3; i++) {

        // Calculem la capsa contenidora del model
        calculaCapsaModel (models[i], escalaModels[i], alcadaDesitjada[i], centreBaseModels[i], midesFinalsModels[i]);

        glBindVertexArray(VAO_models[i]);

        GLuint VBO[7];
        glGenBuffers(7, VBO);

        // Vertex
        glBindBuffer(GL_ARRAY_BUFFER, VBO[0]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*models[i].faces().size()*3*3, models[i].VBO_vertices(), GL_STATIC_DRAW);
        glVertexAttribPointer(vertexLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(vertexLoc);

        // Color (usem la difusa també com a color base, com fèieu abans)
        glBindBuffer(GL_ARRAY_BUFFER, VBO[1]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*models[i].faces().size()*3*3, models[i].VBO_matdiff(), GL_STATIC_DRAW);
        glVertexAttribPointer(colorLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(colorLoc);

        // Normals
        glBindBuffer(GL_ARRAY_BUFFER, VBO[2]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*models[i].faces().size()*3*3, models[i].VBO_normals(), GL_STATIC_DRAW);
        glVertexAttribPointer(normalLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(normalLoc);

        // Material ambient
        glBindBuffer(GL_ARRAY_BUFFER, VBO[3]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*models[i].faces().size()*3*3, models[i].VBO_matamb(), GL_STATIC_DRAW);
        glVertexAttribPointer(matambLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(matambLoc);

        // Material difusa
        glBindBuffer(GL_ARRAY_BUFFER, VBO[4]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*models[i].faces().size()*3*3, models[i].VBO_matdiff(), GL_STATIC_DRAW);
        glVertexAttribPointer(matdiffLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(matdiffLoc);

        // Material especular
        glBindBuffer(GL_ARRAY_BUFFER, VBO[5]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*models[i].faces().size()*3*3, models[i].VBO_matspec(), GL_STATIC_DRAW);
        glVertexAttribPointer(matspecLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(matspecLoc);

        // Shininess (1 sol float per vèrtex, mida = faces*3 floats, attribute de 1 component)
        glBindBuffer(GL_ARRAY_BUFFER, VBO[6]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*models[i].faces().size()*3, models[i].VBO_matshin(), GL_STATIC_DRAW);
        glVertexAttribPointer(matshinLoc, 1, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(matshinLoc);
    }

    glBindVertexArray (0);
}

// Configura la càmera general (VRP, OBS, vector up, plans near/far i fov amb zoom) i envia vista i projecció.
// Col·loca la càmera principal mirant l'escena des de dalt i calcula el FOV i els
// plans near/far en funció del radi de l'escena, perquè hi càpiga tot sigui quina
// sigui la mida del laberint. El 'modifier' (zoom) obre o tanca l'angle de visió.
void MyGLWidget::iniCamera() {
    // Distància de la càmera al centre: el doble del radi de l'escena
    diametre = 2 * radiEscena;

    // Mire cap al centre de l'escena
    vrp = centreEscena;

    // Poso l'observador a 'diametre' unitats per sobre del centre (vista zenital)
    obs = vrp + (diametre * vec3(0, 1, 0));

    // Com que miro des de dalt, el vector 'up' apunta en -Z
    up = vec3(0, 0, -1);

    // Plans de retallat: que englobin l'esfera de l'escena
    znear = diametre - radiEscena;
    zfar = diametre + radiEscena;

    // Angle vertical mínim per veure tota l'esfera, més el zoom de l'usuari
    alpha_v = asin(radiEscena/diametre);
    alpha_zoom = alpha_v + modifier;

    // Limito el zoom perquè no es passi de prop ni de lluny
    if (alpha_zoom < fovMin/2.0f) {
        alpha_zoom = fovMin/2.0f;
    }

    if (alpha_zoom > fovMax/2.0f){
        alpha_zoom = fovMax/2.0f;
    }

    fov = 2.0f * alpha_zoom;

    // Si la finestra és més alta que ampla (ra < 1), compenso el FOV amb l'aspecte
    // perquè l'escena segueixi cabent de costat
    if (ra < 1) {
        fov = 2.0f * atan(tan(alpha_zoom) / ra);
    }

    fov = 2.0f * alpha_zoom;

    if (ra < 1) {
        fov = 2.0f * (atan(tan(alpha_zoom)/ra));
    }

    transformView();
    transformProjection();
}

// Càmera del minimapa: reaprofita VM/PM; el que canvia (vista aèria) es decideix dins de transformView/transformProjection segons isMiniCam.
void MyGLWidget::iniSmallCamera(){
    transformView();
    transformProjection();
}

// PUNT ÚNIC on s'envia la matriu de vista (VM) i TOTES les llums en coordenades
// de càmera (SCO): sol, llanterna de Morty, focus del fantasma i focus de les monedes.
// Tria també la vista segons la càmera activa (minimapa / 1a persona / general).
void MyGLWidget::transformView ()
{
    // Matriu identitat
    mat4 VM(1.0f);

    if (isMiniCam) {
        // Vista aèria ortogràfica del minimapa (sempre des de dalt)
        VM = lookAt(obs, vrp, vec3(-1.0, 0.0, 0.0));
    }
    else if (primeraPersona) {
        // Alçada de l'ull: més baixa que el cap (0.6 = ~ulls).
        float alturaUll = alcadaDesitjada[MORTY] * 0.6f;
        vec3 obs_nou = vec3(posMorty.x, alturaUll, posMorty.z);
        vec3 vrp_nou = obs_nou + vec3(sin(radians(angleMorty)), 0.0f, cos(radians(angleMorty)));
        vec3 up_nou = vec3(0, 1, 0);
        VM = lookAt(obs_nou, vrp_nou, up_nou);
    }
    else {
        // Vista general (perspectiva amb Euler angles)
        VM = translate(VM, vec3(0.0f, 0.0f, -diametre));
        VM = rotate(VM, radians(theta), vec3(1.0f, 0.0f, 0.0f));
        VM = rotate(VM, radians(-psy), vec3(0.0f, 1.0f, 0.0f));
        VM = translate(VM, vec3(-centreEscena));
    }

    // Actualitzem la posició de la llanterna (cap de Morty)
    posLlanternaMon = posMorty + vec3(0.0f, alcadaDesitjada[MORTY] * 0.9f, 0.0f);

    // Posició del focus del fantasma (sobre el seu cap)
    posFocusGhostMon = posFantasma + vec3(0.0f, alcadaDesitjada[GHOST] * 0.9f, 0.0f);

    // En mode nocturn, sol apagat i llanterna encesa (groga);
    // en mode dia, sol encès (blanc) i llanterna apagada
    if (modeNocturn) {
        colLlumVal        = vec3(0.0f, 0.0f, 0.0f);  // sol apagat
        colLlanternaVal   = vec3(1.0f, 1.0f, 0.0f);  // llanterna groga (Morty)
        colFocusGhostVal  = vec3(1.0f, 0.0f, 0.0f);  // focus vermell (fantasma)
    } else {
        colLlumVal        = colSolUser;              // color del sol triat a la UI (per defecte blanc)
        colLlanternaVal   = vec3(0.0f, 0.0f, 0.0f);  // llanterna apagada
        colFocusGhostVal  = vec3(0.0f, 0.0f, 0.0f);  // focus apagat
    }

    glUniformMatrix4fv (VMLoc, 1, GL_FALSE, &VM[0][0]);

    // Enviem la llum en SCO (depèn de la VM actual)
    vec3 posLlumSCO = vec3(VM * vec4(posLlumMon, 1.0f));
    glUniform3fv(posLlumLoc, 1, &posLlumSCO[0]);
    glUniform3fv(colLlumLoc, 1, &colLlumVal[0]);
    glUniform3fv(llumAmbientLoc, 1, &llumAmbVal[0]);

    // Llanterna en SCO
    vec3 posLlanternaSCO = vec3(VM * vec4(posLlanternaMon, 1.0f));
    glUniform3fv(posLlanternaLoc, 1, &posLlanternaSCO[0]);
    glUniform3fv(colLlanternaLoc, 1, &colLlanternaVal[0]);

    // Focus del fantasma en SCO
    vec3 posFocusGhostSCO = vec3(VM * vec4(posFocusGhostMon, 1.0f));
    glUniform3fv(posFocusGhostLoc, 1, &posFocusGhostSCO[0]);
    glUniform3fv(colFocusGhostLoc, 1, &colFocusGhostVal[0]);

    // Mmonedes en SCO
    vec3 posMonedesSCO[TOTAL_COINS];
    for (int i = 0; i < TOTAL_COINS; i++) {
        posMonedesSCO[i] = vec3(VM * vec4(posMonedesMon[i], 1.0f));
    }
    vec3 normMonedaSCO = normalize(vec3(VM * vec4(normMonedaMon, 0.0f)));

    glUniform3fv(posMonedesLoc, TOTAL_COINS, &posMonedesSCO[0][0]);
    glUniform3fv(colMonedesLoc, TOTAL_COINS, &colMonedesVal[0][0]);
    glUniform3fv(normMonedaLoc, 1, &normMonedaSCO[0]);

}

// Envia la matriu de projecció (PM) segons la càmera activa: ortogràfica (minimapa), perspectiva ampla (1a persona) o perspectiva general.
void MyGLWidget::transformProjection ()
{
    //Matriu identitat
    mat4 PM(1.0f);

    if (isMiniCam) {
        float top = (float)(MATRIU_COLUMNES +1)/2;
        float right = (float)(MATRIU_FILES +1)/2;
        PM = ortho(-right, right, -top, top, znear, zfar);
    }
    else if (primeraPersona) {
        PM = perspective(radians(90.0f), ra, 0.25f, zfar);
    }
    else {
        PM = perspective(fov, ra, znear, zfar);
    }

    glUniformMatrix4fv (PMLoc, 1, GL_FALSE, &PM[0][0]);
}

// Recorre la matriu del laberint i, per a cada casella, dibuixa el que toca:
// terra, paret, Morty, fantasma, torre o moneda.
// Recorre tota la matriu del laberint i, segons el valor de cada casella, hi dibuixa
// el que toca: terra, paret, Morty, fantasma, torre o moneda. Es crida dos cops per
// frame (vista principal i minimapa).
void MyGLWidget::pintaLaberint(){

    for (int i = 0; i<MATRIU_FILES; i++){
        for (int j = 0; j<MATRIU_COLUMNES; j++){
            // Valor de la casella actual (1=paret, 2=Morty, 3=fantasma, 4=torre, 5=moneda)
            int cella = laberint[i][j];

            // Dibuixo terra a tot arreu excepte sota les parets (allà no es veuria)
            if (cella != 1) {
                creaTerra(i, j);
            }

            // I a sobre, l'element que indiqui la casella
            switch(cella){

            case 1: // Paret
                creaParets(i, j);
                break;
            case 2: // Inici de Morty (només fixo la posició el primer cop)
                if (!iniMorty) {
                    posMorty = vec3(j, alturaTerra, i);
                    iniMorty = true;
                }
                transformMorty();
                break;
            case 3: // Inici del fantasma (igual que Morty)
                if (!iniFantasma) {
                    posFantasma = vec3(j, alturaTerra, i);
                    iniFantasma = true;
                }
                transformGhost();
                break;
            case 4: // Torre (a les sortides del laberint)
                transformTower(i,j);
                break;
            case 5: // Moneda
                transformCoin(i,j);
                break;
            }
        }
    }
}

// Dibuixa un bloc de terra (cub aplanat) a la casella (fila, columna).
void MyGLWidget::creaTerra(int fila, int columna){
    glBindVertexArray (VAO_Cub);
    mat4 TG = mat4(1.0f);

    // 3. Traslladem el bloc de terra on indica la matriu
    TG = translate(TG, vec3((float)columna, 0.0f,(float)fila));

    // 2. Ajustem l'alçada del cub a 0.1
    TG = scale(TG, vec3(1.0f, alturaTerra, 1.0f));

    // 1. Centrem la base del cub
    TG = translate(TG, vec3(-0.5f, 0.0f, -0.5f));

    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
    glDrawArrays(GL_TRIANGLES, 0, 36);

}

// Dibuixa un bloc de paret a la casella (fila, columna) amb assimp (textura + normal mapping + back-face culling).
void MyGLWidget::creaParets(int fila, int columna){
    mat4 TG = mat4(1.0f);
    // 3. Traslladem el bloc paret on indica la matriu
    TG = translate(TG, vec3((float)columna, alturaTerra, (float)fila));

    // 2. L'escalem perquè ocupi una casella (1 unitat d'alçada)
    TG = scale(TG, vec3(escalaParet));

    // 1. Posem el centre de la base del model a l'origen
    TG = translate(TG, -centreBaseParet);

    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);

    // Activa textura, dibuixa amb Mesh
    glEnable(GL_CULL_FACE);
    glUniform1i(textActivaLoc, 1);
    glUniform1i(normalActivaLoc, 0);
    meshParet->Render();
    glUniform1i(textActivaLoc, 0);
}

// Construeix la matriu de model de Morty i el dibuixa.
void MyGLWidget::transformMorty (){

    glBindVertexArray (VAO_models[MORTY]);

    mat4 TG(1.0f);

    // 3. Traslladem el model
    TG = translate(TG, posMorty);

    // 2.5 Implementem el input de rotació
    TG = rotate(TG, radians(angleMorty), vec3(0.0f, 1.0f, 0.0f));

    // 2. L'escalem per que tingui mida desitjada
    TG = scale(TG, vec3(escalaModels[MORTY]));

    // 1. Posem el centre de la base del model a (0,0,0)
    TG = translate(TG, -centreBaseModels[MORTY]);

    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
    glDrawArrays(GL_TRIANGLES, 0, models[MORTY].faces().size()*3);
}

// Construeix la matriu de model del fantasma i el dibuixa.
void MyGLWidget::transformGhost(){

    glBindVertexArray (VAO_models[GHOST]);

    mat4 TG(1.0f);

    // 3. Traslladem el model
    TG = translate(TG, posFantasma);

    // 2.5 Implementem el input de rotació
    TG = rotate(TG, radians(angleFantasma), vec3(0.0f, 1.0f, 0.0f));

    // 2. L'escalem per que tingui mida desitjada
    TG = scale(TG, vec3(escalaModels[GHOST]));

    // 1. Posem el centre de la base del model a (0,0,0)
    TG = translate(TG, -centreBaseModels[GHOST]);

    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
    glDrawArrays(GL_TRIANGLES, 0, models[GHOST].faces().size()*3);

}

// Igual, per a una moneda a (fila, columna), amb el gir animat angleCoins.
void MyGLWidget::transformCoin(int fila, int columna){

    glBindVertexArray (VAO_models[COIN]);

    mat4 TG(1.0f);

    // 3. Traslladem el model columna posicions en x y fila posicions en z
    TG = translate(TG, vec3((float)columna, alturaTerra, (float)fila));

    // 2.5 Implementem el input de rotació
    TG = rotate(TG, float(radians(angleCoins)),vec3(0.0f, 1.0f, 0.0f));

    // 2. L'escalem per que tingui mida desitjada
    TG = scale(TG, vec3(escalaModels[COIN]));

    // 1. Posem el centre de la base del model a (0,0,0)
    TG = translate(TG, -centreBaseModels[COIN]);

    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
    glDisable(GL_CULL_FACE);
    glDrawArrays(GL_TRIANGLES, 0, models[COIN].faces().size()*3);
    glEnable(GL_CULL_FACE);

}

// Col·loca i orienta una torre a la vora del laberint i la dibuixa amb assimp (textura + culling).
void MyGLWidget::transformTower(int fila, int columna){
    // La torre NO fa glBindVertexArray(VAO_models[TOWER]): es dibuixa amb assimp (meshTorre->Render), no amb un VAO propi.

    mat4 TG(1.0f);
    TG = translate(TG, vec3((float)columna, alturaTerra, (float)fila));

    switch(fila){
    case 0:
        TG = translate(TG, vec3(0.0f, 0.0f, centreBaseModels[TOWER].z));
        break;
    case 19:
        TG = translate(TG, vec3(0.0f, 0.0f, -centreBaseModels[TOWER].z));
        TG = rotate(TG, radians(180.0f), vec3(0.0f, 1.0f, 0.0));
        break;
    }
    switch(columna){
    case 0:
        TG = translate(TG, vec3(centreBaseModels[TOWER].x, 0.0f, 0.0f));
        TG = rotate(TG, radians(90.0f), vec3(0.0f, 1.0f, 0.0));
        break;
    case 9:
        TG = translate(TG, vec3(-centreBaseModels[TOWER].x, 0.0f, 0.0f));
        TG = rotate(TG, radians(-90.0f), vec3(0.0f, 1.0f, 0.0));
        break;
    }

    // 2. L'escalem perquè tingui l'alçada desitjada (alcadaDesitjada[TOWER])
    TG = scale(TG, vec3(escalaModels[TOWER]));

    // 1. Posem el centre de la base del model a l'origen
    TG = translate(TG, -centreBaseModels[TOWER]);

    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);

    // Activa textura, dibuixa amb Mesh
    glEnable(GL_CULL_FACE);
    glUniform1i(textActivaLoc, 1);
    glUniform1i(normalActivaLoc, 1);
    meshTorre->Render();
    glUniform1i(normalActivaLoc, 0);
    glUniform1i(textActivaLoc, 0);
}

// Mou Morty una casella endavant o endarrere validant parets i límits;
// recull moneda si n'hi ha (i apaga el seu focus) i comprova la victòria.
// Intenta avançar Morty una casella en la direcció 'dirMorty'. Si 'isKeyDown' és
// cert, va enrere (direcció contrària). Només es mou si la casella destí no és paret.
// En arribar-hi, si hi ha moneda la recull, i si ja les té totes guanya la partida.
void MyGLWidget::mouMorty(vec3 dirMorty, bool isKeyDown) {
    vec3 novaPosMorty;

    // Calculo la casella destí. Endavant suma la direcció; enrere la resta.
    if (!isKeyDown) {
        novaPosMorty.x = posMorty.x + (int)dirMorty.x;
        novaPosMorty.y = posMorty.y;
        novaPosMorty.z = posMorty.z + (int)dirMorty.z;
    } else {
        novaPosMorty.x = posMorty.x + ((int)dirMorty.x * -1);
        novaPosMorty.y = posMorty.y;
        novaPosMorty.z = posMorty.z + ((int)dirMorty.z * -1);
    }

    // Només avanço si la casella és dins del laberint i no és una paret (valor 1)
    if ((novaPosMorty.x >= 0) && (novaPosMorty.x <= MATRIU_COLUMNES) && (novaPosMorty.z >=0) && (novaPosMorty.z <= MATRIU_FILES) &&
        (laberint[(int)novaPosMorty.z][(int)novaPosMorty.x] != 1)){
        posMorty = novaPosMorty;

        int casella = laberint[(int)posMorty.z][(int)posMorty.x];

        // Si trepitja una moneda: la trec del laberint, sumo al comptador i aviso la UI
        if (casella == 5) {
            laberint[(int)posMorty.z][(int)posMorty.x] = 0;
            comptadorCoins++;
            emit coinsChanged(comptadorCoins, TOTAL_COINS);
            emit coinsText(QString("%1/%2 monedes").arg(comptadorCoins).arg(TOTAL_COINS));

            // Busco aquesta moneda per la seva fila/columna i li apago el focus
            for (int k = 0; k < TOTAL_COINS; k++) {
                if (filaMoneda[k] == (int)posMorty.z && colMoneda[k]  == (int)posMorty.x) {
                    colMonedesVal[k] = vec3(0.0f);
                    break;
                }
            }
        }

        // Si ja ha recollit totes les monedes -> victòria
        if(comptadorCoins == TOTAL_COINS){
            estatJoc = WON;
            emit gameWon();
            emit mostraRestart("Tornar a jugar");
        }
    }
}

// Lògica de moviment del fantasma: mentre tingui pas lliure al davant continua
// recte; quan topa amb una paret, mira totes les direccions que NO siguin paret i
// n'escull una a l'atzar. Així cada partida fa un recorregut diferent.
void MyGLWidget::mouFantasma(){

    // Taula de les 4 direccions (i el seu angle de gir) per poder iterar-les còmodament
    static const vec3  dirs[4] = { vec3(0,0,1), vec3(0,0,-1), vec3(1,0,0), vec3(-1,0,0) };
    static const float angs[4] = {     0.0f,       180.0f,      90.0f,       -90.0f     };

    // Casella que tindria al davant si manté la direcció actual
    int nx = (int)posFantasma.x + (int)dirFantasma.x;
    int nz = (int)posFantasma.z + (int)dirFantasma.z;

    // Pot avançar si aquesta casella és dins del laberint i no és paret
    bool potAvancar = (nx >= 0 && nx < MATRIU_COLUMNES && nz >= 0 && nz < MATRIU_FILES && laberint[nz][nx] != 1);

    if (potAvancar) {
        // Camí lliure: fa un pas endavant
        posFantasma = vec3(nx, posFantasma.y, nz);
    } else {
        // Topa amb una paret: recullo a 'oberts' els índexs de les direccions lliures
        int oberts[4];
        int n = 0;
        for (int k = 0; k < 4; k++) {
            int vx = (int)posFantasma.x + (int)dirs[k].x;
            int vz = (int)posFantasma.z + (int)dirs[k].z;
            if (vx >= 0 && vx < MATRIU_COLUMNES && vz >= 0 && vz < MATRIU_FILES && laberint[vz][vx] != 1) {
                oberts[n++] = k;
            }
        }
        // I si n'hi ha alguna, en trio una a l'atzar i giro cap allà
        if (n > 0) {
            std::random_device rd3;
            std::uniform_int_distribution<int> tria(0, n - 1);
            int k = oberts[tria(rd3)];
            angleFantasma = angs[k];
            dirFantasma   = dirs[k];
        }
    }
}

// Slot del timer: incrementa l'angle de gir de les monedes i recalcula la direcció del seu focus.
void MyGLWidget::rotarCoins(){
    if (gir) {
        makeCurrent();
        angleCoins += 20;

        // Direcció del focus segons l'angle de gir
        mat4 R = rotate(mat4(1.0f), radians((float)angleCoins), vec3(0, 1, 0));
        normMonedaMon = vec3(R * vec4(0, 0, 1, 0));

        update();
    }
}

// Teclat. PRIMER les tecles d'escena (sempre actives: C càmera, +/- zoom,
// O/P sol, N nit), cadascuna amb el seu return. DESPRÉS, només si estatJoc==PLAYING,
// les fletxes de moviment i la detecció de col·lisió amb el fantasma.
void MyGLWidget::keyPressEvent(QKeyEvent *event)
{
    makeCurrent();

    // Tecles d'escena
    switch (event->key()) {
    case Qt::Key_C: // canviar de càmera
        primeraPersona = !primeraPersona;
        transformProjection();
        transformView();
        update();
        emit setCamera(primeraPersona); // actualitza el checkbox de la UI
        return;

    case Qt::Key_Plus:
        modifier -= radians(5.0f);
        transformProjection();
        update();
        emit setZoom((int)glm::degrees(modifier)); // actualitza el slider de zoom
        return;

    case Qt::Key_Minus:
        modifier += radians(5.0f);
        transformProjection();
        update();
        emit setZoom((int)glm::degrees(modifier)); // actualitza el slider de zoom
        return;

    case Qt::Key_O:
        angleSol -= 5.0f;
        if (angleSol < 0.0f) angleSol = 0.0f;
        actualitzaPosicioSol();
        actualitzaModeNit();
        transformView();
        update();
        emit setSol((int)angleSol); // actualitza el dial i el spinbox del sol
        return;

    case Qt::Key_P:
        angleSol += 5.0f;
        if (angleSol > 180.0f) angleSol = 180.0f;
        actualitzaPosicioSol();
        actualitzaModeNit();
        transformView();
        update();
        emit setSol((int)angleSol); // actualitza el dial i el spinbox del sol
        return;

    case Qt::Key_N:
        modeNocturn = !modeNocturn;
        transformView();
        update();
        emit setModeNit(modeNocturn); // actualitza el checkbox de mode nit
        return;
    }

    // Tecles de joc
    if (estatJoc != PLAYING) return;

    dirMorty = normalize(dirMorty);

    // Guardem les posicions abans de moure per detectar també si es creuen
    vec3 oldMorty = posMorty;
    vec3 oldFantasma = posFantasma;

    switch (event->key()) {
    case Qt::Key_Left:
        angleMorty += 90;
        dirMorty = vec3(sin(radians(angleMorty)), 0.0f, cos(radians(angleMorty)));
        mouFantasma();
        transformView();
        break;
    case Qt::Key_Right:
        angleMorty -= 90;
        dirMorty = vec3(sin(radians(angleMorty)), 0.0f, cos(radians(angleMorty)));
        mouFantasma();
        transformView();
        break;
    case Qt::Key_Up:
        mouMorty(dirMorty, false);
        mouFantasma();
        transformView();
        break;
    case Qt::Key_Down:
        mouMorty(dirMorty, true);
        mouFantasma();
        transformView();
        break;
    }

    // Comprovació de col·lisió amb el fantasma (només si estem jugant)
    // Cas 1: acaben a la mateixa casella.
    bool mateixaCella = ((int)posMorty.x == (int)posFantasma.x &&
                         (int)posMorty.z == (int)posFantasma.z);

    // Cas 2: s'han intercanviat de casella al mateix moment.
    bool creuats = ((int)posMorty.x == (int)oldFantasma.x && (int)posMorty.z == (int)oldFantasma.z &&
                    (int)posFantasma.x == (int)oldMorty.x && (int)posFantasma.z == (int)oldMorty.z);

    if (mateixaCella || creuats) {
        estatJoc = LOST;
        emit gameOver();
        emit mostraRestart("Tornar a jugar");
    }

    update();
}

// Botó del ratolí: esquerre = orbitar la càmera, dret = zoom. També torna el focus del teclat al widget 3D.
void MyGLWidget::mousePressEvent (QMouseEvent *event)
{
    setFocus(); // en clicar l'escena, el teclat torna al widget 3D
    x = event->x();
    y= event->y();

    if (event->button() & Qt::LeftButton && !(event->modifiers() & (Qt::ShiftModifier|Qt::AltModifier|Qt::ControlModifier))) {
        currentAction = CAMMOVE;
    }

    if (event->button() & Qt::RightButton && !(event->modifiers() & (Qt::ShiftModifier|Qt::AltModifier|Qt::ControlModifier))) {
        currentAction = ZOOM;
    }
}

// En deixar anar el botó, atura l'acció de ratolí en curs.
void MyGLWidget::mouseReleaseEvent(QMouseEvent *)
{
    currentAction = NONE;
}

// Arrossegar amb el ratolí: orbita (CAMMOVE) o fa zoom (ZOOM) la càmera general (no té efecte en 1a persona).
void MyGLWidget::mouseMoveEvent(QMouseEvent *event){
    makeCurrent();
    float speedMod = 0.2f;

    if((currentAction == CAMMOVE) && !primeraPersona){
        psy += (event->x() - x) * speedMod;
        theta -= (event->y() - y) * speedMod;
        emit setPsy((int)psy); // actualitza el slider psy
        emit setTheta((int)theta); // actualitza el slider theta
    }

    if((currentAction == ZOOM) && !primeraPersona){
        modifier += radians((float)((event->y() - y) * speedMod));
        emit setZoom((int)glm::degrees(modifier)); // actualitza el slider zoom
    }

    x = event->x();
    y = event->y();
    update();
}

// Atura el gir de les monedes (i el seu timer).
void MyGLWidget::atura(){
    gir = false;
    timerCoins.stop();
}

// Engega el gir de les monedes (timer cada 80 ms).
void MyGLWidget::engega(){
    gir = true;
    timerCoins.start(80);
}

// Slot UI: alterna entre vista general i 1a persona.
void MyGLWidget::canviaCamera(){
    primeraPersona = !primeraPersona;
    update();
}

// Slot UI: alterna el mode nit.
void MyGLWidget::modeNit(){
    modeNocturn = !modeNocturn;
    update();
}

// Slot UI: engega/atura el gir de les monedes.
void MyGLWidget::canviaGirMonedes(bool girar){
    if (girar) engega();
    else atura();
}

// Slot UI: fixa l'angle del sol des del control i actualitza posició i mode nit.
void MyGLWidget::canviaSol(int graus){
    angleSol = (float)graus;
    actualitzaPosicioSol();
    actualitzaModeNit(); // el mode nit segueix l'altura del sol
    update();
}

// Slot UI: fixa el zoom (modifier) des del control.
void MyGLWidget::canviaZoom(int valor){
    modifier = radians((float)valor);
    update();
}

// Slot UI: fixa l'angle d'orbitació horitzontal (psy).
void MyGLWidget::canviaPsy(int graus){
    psy = (float)graus;
    update();
}

// Slot UI: fixa l'angle d'orbitació vertical (theta).
void MyGLWidget::canviaTheta(int graus){
    theta = (float)graus;
    update();
}

// Slot UI: obre un selector de color per triar el color del sol.
void MyGLWidget::obreSelectorColor(){
    QColor c = QColorDialog::getColor(QColor(255, 255, 255), this, "Color del sol");
    if (c.isValid()) {
        colSolUser = vec3(c.redF(), c.greenF(), c.blueF());
        update();
    }
}
