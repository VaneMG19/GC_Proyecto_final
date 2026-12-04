/*
	rostro.h  -  Rostro 3D de la brujita (el villano del juego).

	Es el codigo de yo_cara8.c (GC_Rostro Fase 2) SIN CAMBIOS: grafo de 59 nodos,
	102 triangulos, texturas por partes y las 4 expresiones (0 Serio, 1 Feliz,
	2 Enojado, 3 Triste). Solo se quitaron del archivo original lo que no se usa
	en el juego (camara con mouse, luz, teclado y main).
*/
// Estado actual: 0 = Serio, 1 = Feliz, 2 = Enojado, 3 = Triste
int estado_actual = 0;
const char *nombres_estado[4] = {"Serio", "Feliz", "Enojado", "Triste"};

#define TOTAL_NODOS 59

// Nombre anatomico de cada nodo (el indice coincide con el ID del nodo)
const char *nombres_nodo[TOTAL_NODOS] = {
    // Contorno Exterior (0 - 13)
    "ContornoTop", "FrenteIzq", "SienIzq", "PomuloExtIzq", "MejillaIzq", "MandibulaIzq", "BarbillaIzq",
    "BarbillaCentro", "BarbillaDer", "MandibulaDer", "MejillaDer", "PomuloExtDer", "SienDer", "FrenteDer",

    // Cejas Arqueadas y Delgadas (14 - 23)
    "CejaIzqExtSup", "CejaIzqMedSup", "CejaIzqIntSup", "CejaIzqIntInf", "CejaIzqExtInf",
    "CejaDerIntSup", "CejaDerMedSup", "CejaDerExtSup", "CejaDerExtInf", "CejaDerIntInf",

    // Ojos (24 - 35)
    "OjoIzqExt", "OjoIzqSupExt", "OjoIzqSupInt", "OjoIzqInt", "OjoIzqInfInt", "OjoIzqInfExt",
    "OjoDerInt", "OjoDerSupInt", "OjoDerSupExt", "OjoDerExt", "OjoDerInfExt", "OjoDerInfInt",

    // Nariz (36 - 45)
    "Entrecejo", "PuenteIzq", "PuenteDer", "Caballete", "PuntaIzq", "PuntaDer", "PuntaInf",
    "AletaIzq", "AletaDer", "Subnasal",

    // Boca Anatomica (46 - 56)
    "ComisuraIzq", "LabioSupIzq", "ArcoCupidoIzq", "ArcoCupidoCentro", "ArcoCupidoDer", "LabioSupDer", "ComisuraDer",
    "AperturaIzq", "AperturaCentro", "AperturaDer", "LabioInfCentro",

    // Pomulos Internos (57 - 58)
    "PomuloIntIzq", "PomuloIntDer"
};

// Coordenadas base (pose seria) obtenidas de la fotografia, en [-1.0, 1.0]
const float rostro[TOTAL_NODOS][2] = {
    // 1. CONTORNO EXTERIOR Y MANDIBULA NODOS 0 - 13
     { 0.00f,  0.72f}, // Nodo 0 Centro superior de la frente
     {-0.30f,  0.63f}, // Nodo 1 Borde superior izquierdo de la frente
     {-0.52f,  0.42f}, // Nodo 2 Region de la sien izquierda
     {-0.60f,  0.14f}, // Nodo 3 Prominencia del pomulo exterior izquierdo
     {-0.58f, -0.16f}, // Nodo 4 Curvatura externa de la mejilla izquierda
     {-0.42f, -0.42f}, // Nodo 5 Angulo de la mandibula izquierda
     {-0.22f, -0.62f}, // Nodo 6 Base lateral de la barbilla izquierda
     { 0.00f, -0.70f}, // Nodo 7 Punto inferior central de la barbilla
     { 0.22f, -0.62f}, // Nodo 8 Base lateral de la barbilla derecha
     { 0.42f, -0.42f}, // Nodo 9 Angulo de la mandibula derecha
     { 0.58f, -0.16f}, // Nodo 10 Curvatura externa de la mejilla derecha
     { 0.60f,  0.14f}, // Nodo 11 Prominencia del pomulo exterior derecho
     { 0.52f,  0.42f}, // Nodo 12 Region de la sien derecha
     { 0.30f,  0.63f}, // Nodo 13 Borde superior derecho de la frente

    // 2. CEJAS NODOS 14 - 23
     {-0.45f,  0.20f}, // Nodo 14 Ceja Izq - Colita exterior
     {-0.37f,  0.29f}, // Nodo 15 Ceja Izq - Arco
     {-0.11f,  0.29f}, // Nodo 16 Ceja Izq - Inicio superior entrecejo
     {-0.11f,  0.24f}, // Nodo 17 Ceja Izq - Inicio inferior entrecejo
     {-0.36f,  0.25f}, // Nodo 18 Ceja Izq - Colita inferior

     { 0.11f,  0.29f}, // Nodo 19 Ceja Der - Inicio superior entrecejo
     { 0.37f,  0.29f}, // Nodo 20 Ceja Der - Arco
     { 0.45f,  0.20f}, // Nodo 21 Ceja Der - Colita exterior
     { 0.36f,  0.25f}, // Nodo 22 Ceja Der - Colita inferior
     { 0.11f,  0.24f}, // Nodo 23 Ceja Der - Inicio inferior entrecejo

    // 3. OJOS NODOS 24 - 35
     {-0.42f,  0.14f}, // Nodo 24 Ojo Izquierdo - Comisura
     {-0.31f,  0.19f}, // Nodo 25 Ojo Izquierdo - Parpado superior externo
     {-0.20f,  0.17f}, // Nodo 26 Ojo Izquierdo - Parpado superior interno
     {-0.14f,  0.13f}, // Nodo 27 Ojo Izquierdo - Lagrimal
     {-0.20f,  0.09f}, // Nodo 28 Ojo Izquierdo - Parpado inferior interno
     {-0.31f,  0.08f}, // Nodo 29 Ojo Izquierdo - Parpado inferior externo

     { 0.14f,  0.13f}, // Nodo 30 Ojo Derecho - Lagrimal
     { 0.20f,  0.17f}, // Nodo 31 Ojo Derecho - Parpado superior interno
     { 0.31f,  0.19f}, // Nodo 32 Ojo Derecho - Parpado superior externo
     { 0.42f,  0.14f}, // Nodo 33 Ojo Derecho - Comisura
     { 0.31f,  0.08f}, // Nodo 34 Ojo Derecho - Parpado inferior externo
     { 0.20f,  0.09f}, // Nodo 35 Ojo Derecho - Parpado inferior interno

    // 4. NARIZ (NODOS 36 - 45)
     { 0.00f,  0.20f}, // Nodo 36 Punto central del entrecejo
     {-0.04f,  0.10f}, // Nodo 37 Base superior izquierda del puente nasal
     { 0.04f,  0.10f}, // Nodo 38 Base superior derecha del puente nasal
     { 0.00f,  0.01f}, // Nodo 39 Dorso nasal
     {-0.06f, -0.08f}, // Nodo 40 Vertice lateral izquierdo de la punta nasal
     { 0.06f, -0.08f}, // Nodo 41 Vertice lateral derecho de la punta nasal
     { 0.00f, -0.12f}, // Nodo 42 Punta nasal
     {-0.13f, -0.12f}, // Nodo 43 Borde exterior de la aleta nasal izquierda
     { 0.13f, -0.12f}, // Nodo 44 Borde exterior de la aleta nasal derecha
     { 0.00f, -0.18f}, // Nodo 45 Base del filtro bajo la nariz

    // 5. BOCA NODOS 46 - 56
     {-0.24f, -0.31f}, // Nodo 46 Comisura labial izquierda
     {-0.12f, -0.27f}, // Nodo 47 Borde superior del labio izquierdo
     {-0.05f, -0.25f}, // Nodo 48 Cresta izquierda del Arco de Cupido
     { 0.00f, -0.27f}, // Nodo 49 Depresion central del Arco de Cupido
     { 0.05f, -0.25f}, // Nodo 50 Cresta derecha del Arco de Cupido
     { 0.12f, -0.27f}, // Nodo 51 Borde superior del labio derecho
     { 0.24f, -0.31f}, // Nodo 52 Comisura labial derecha
     {-0.11f, -0.33f}, // Nodo 53 Linea de apertura bucal izquierda
     { 0.00f, -0.34f}, // Nodo 54 Apertura bucal central
     { 0.11f, -0.33f}, // Nodo 55 Linea de apertura bucal derecha
     { 0.00f, -0.42f}, // Nodo 56 Punto central del labio inferior

    // 6. POMULOS NODOS 57 - 58
     {-0.36f, -0.09f}, // Nodo 57 pomulo interno izquierdo
     { 0.36f, -0.09f}  // Nodo 58 pomulo interno derecho
};

// Profundidad (Z) de cada nodo. El indice coincide con el ID del nodo.
// Z > 0: rasgos frontales | Z cercano a 0: plano intermedio | Z < 0: laterales y posteriores
const float profundidad[TOTAL_NODOS] = {
    // 1. CONTORNO (0 - 13): frente al centro, sienes/pomulos/mandibula hacia atras
     0.02f,   0.00f,  -0.22f,  -0.30f,  -0.30f,  -0.25f,  -0.08f,  // 0-6   frente, sien, pomulo, mejilla, mandibula, barbilla
     0.02f,  -0.08f,  -0.25f,  -0.30f,  -0.30f,  -0.22f,   0.00f,  // 7-13  barbilla centro y lado derecho

    // 2. CEJAS (14 - 23): plano intermedio, la colita exterior se va hacia atras
    -0.11f,  -0.04f,   0.20f,   0.22f,  -0.03f,  // 14-18 ceja izquierda
     0.20f,  -0.04f,  -0.11f,  -0.03f,   0.22f,  // 19-23 ceja derecha

    // 3. OJOS (24 - 35): plano intermedio, comisura externa un poco atras, lagrimal adelante
    -0.10f,   0.01f,   0.12f,   0.18f,   0.12f,   0.01f,  // 24-29 ojo izquierdo
     0.18f,   0.12f,   0.01f,  -0.10f,   0.01f,   0.12f,  // 30-35 ojo derecho

    // 4. NARIZ (36 - 45): rasgos frontales (Z > 0), la punta es lo mas adelantado
     0.20f,   0.24f,   0.24f,   0.28f,   0.31f,   0.31f,   0.42f,  // 36-42 entrecejo, puente, dorso, punta
     0.15f,   0.15f,   0.22f,  // 43-45 aletas y subnasal

    // 5. BOCA (46 - 56): plano intermedio, comisuras un poco hacia atras
     0.00f,   0.14f,   0.20f,   0.22f,   0.20f,   0.14f,   0.00f,  // 46-52 comisuras y labio superior
     0.13f,   0.19f,   0.13f,   0.16f,  // 53-56 apertura y labio inferior

    // 6. POMULOS INTERNOS (57 - 58): hacia atras (Z < 0)
    -0.05f,  -0.05f
};

// Nodo de la lista de adyacencia: guarda el ID del vecino y el siguiente nodo
typedef struct NodoVecino {
    int destino;
    struct NodoVecino *sig;
} NodoVecino;

// Vertice del grafo: nombre anatomico, posicion actual y lista de vecinos
typedef struct {
    const char *nombre;
    float x, y, z;
    NodoVecino *adyacente;
} Vertice;

Vertice grafo[TOTAL_NODOS];

// Cada triangulo pertenece a una parte del rostro y cada parte tiene su propia textura
#define REG_PIEL     0
#define REG_CEJA_IZQ 1
#define REG_CEJA_DER 2
#define REG_OJO_IZQ  3
#define REG_OJO_DER  4
#define REG_BOCA     5
#define NUM_REG      6

// Triangulacion del rostro: cada fila es un triangulo {nodo A, nodo B, nodo C, parte}.
// Estan en sentido antihorario (visto de frente) para que la normal apunte hacia afuera.
// De aqui salen las aristas del grafo y tambien las caras que se dibujan con la textura.
const int triangulos[][4] = {
    // FRENTE, SIENES, MEJILLAS, NARIZ, POMULOS Y MANDIBULA
    {5,6,46,REG_PIEL}, {5,46,57,REG_PIEL}, {4,57,24,REG_PIEL},
    {4,5,57,REG_PIEL}, {43,47,48,REG_PIEL}, {43,57,46,REG_PIEL},
    {47,43,46,REG_PIEL}, {28,57,43,REG_PIEL}, {6,56,46,REG_PIEL},
    {56,7,8,REG_PIEL}, {43,45,42,REG_PIEL}, {45,43,48,REG_PIEL},
    {37,40,39,REG_PIEL}, {56,6,7,REG_PIEL}, {43,40,37,REG_PIEL},
    {4,24,3,REG_PIEL}, {24,57,29,REG_PIEL}, {18,24,25,REG_PIEL},
    {3,24,14,REG_PIEL}, {2,14,15,REG_PIEL}, {14,2,3,REG_PIEL},
    {14,24,18,REG_PIEL}, {2,15,1,REG_PIEL}, {26,27,17,REG_PIEL},
    {37,27,28,REG_PIEL}, {29,57,28,REG_PIEL}, {17,27,37,REG_PIEL},
    {18,25,17,REG_PIEL}, {15,16,1,REG_PIEL}, {25,26,17,REG_PIEL},
    {36,16,17,REG_PIEL}, {1,16,0,REG_PIEL}, {17,37,36,REG_PIEL},
    {37,28,43,REG_PIEL}, {45,48,49,REG_PIEL}, {44,45,50,REG_PIEL},
    {42,40,43,REG_PIEL}, {45,44,42,REG_PIEL}, {38,39,41,REG_PIEL},
    {39,40,41,REG_PIEL}, {42,44,41,REG_PIEL}, {41,40,42,REG_PIEL},
    {50,51,44,REG_PIEL}, {45,49,50,REG_PIEL}, {52,44,51,REG_PIEL},
    {52,8,9,REG_PIEL}, {52,9,58,REG_PIEL}, {58,9,10,REG_PIEL},
    {35,38,44,REG_PIEL}, {35,44,58,REG_PIEL}, {33,34,58,REG_PIEL},
    {58,34,35,REG_PIEL}, {44,52,58,REG_PIEL}, {58,10,33,REG_PIEL},
    {52,56,8,REG_PIEL}, {41,44,38,REG_PIEL}, {23,38,30,REG_PIEL},
    {38,35,30,REG_PIEL}, {23,30,31,REG_PIEL}, {19,16,36,REG_PIEL},
    {16,19,0,REG_PIEL}, {23,19,36,REG_PIEL}, {31,32,23,REG_PIEL},
    {36,38,23,REG_PIEL}, {13,0,19,REG_PIEL}, {32,22,23,REG_PIEL},
    {36,37,38,REG_PIEL}, {22,32,33,REG_PIEL}, {21,11,12,REG_PIEL},
    {11,21,33,REG_PIEL}, {22,33,21,REG_PIEL}, {20,13,19,REG_PIEL},
    {20,12,13,REG_PIEL}, {21,12,20,REG_PIEL}, {10,11,33,REG_PIEL},
    {38,37,39,REG_PIEL},

    // CEJA IZQUIERDA
    {16,15,18,REG_CEJA_IZQ}, {18,15,14,REG_CEJA_IZQ}, {16,18,17,REG_CEJA_IZQ},

    // CEJA DERECHA
    {19,22,20,REG_CEJA_DER}, {20,22,21,REG_CEJA_DER}, {22,19,23,REG_CEJA_DER},

    // OJO IZQUIERDO
    {25,24,29,REG_OJO_IZQ}, {26,25,29,REG_OJO_IZQ}, {26,28,27,REG_OJO_IZQ},
    {26,29,28,REG_OJO_IZQ},

    // OJO DERECHO
    {35,34,31,REG_OJO_DER}, {30,35,31,REG_OJO_DER}, {32,31,34,REG_OJO_DER},
    {32,34,33,REG_OJO_DER},

    // BOCA
    {47,46,53,REG_BOCA}, {53,46,56,REG_BOCA}, {54,56,55,REG_BOCA},
    {56,54,53,REG_BOCA}, {48,47,53,REG_BOCA}, {48,53,54,REG_BOCA},
    {54,49,48,REG_BOCA}, {54,50,49,REG_BOCA}, {50,55,51,REG_BOCA},
    {50,54,55,REG_BOCA}, {51,55,52,REG_BOCA}, {55,56,52,REG_BOCA}
};

#define NUM_TRIANGULOS ((int)(sizeof(triangulos) / sizeof(triangulos[0])))

// Logica de expresiones

float cambioX[4][TOTAL_NODOS] = {0};
float cambioY[4][TOTAL_NODOS] = {0};

void cargarExpresiones(void) {

    // 1. FELIZ: comisuras arriba y hacia afuera, mejillas elevadas en arco
    // Comisura Izquierda Nodo 46
    cambioX[1][46] = -0.04f; // Comisura labial izq se desplaza hacia afuera
    cambioY[1][46] =  0.06f; // Comisura labial izq sube para formar la sonrisa

    // Comisura Derecha Nodo 52
    cambioX[1][52] =  0.04f; // Comisura labial der se desplaza hacia afuera
    cambioY[1][52] =  0.06f; // Comisura labial der sube para formar la sonrisa
    cambioY[1][47] =  0.02f; // Borde superior del labio izq sube ligeramente
    cambioY[1][51] =  0.02f; // Borde superior del labio der sube ligeramente
    cambioY[1][53] =  0.02f; // Linea de apertura bucal izq sube
    cambioY[1][55] =  0.02f; // Linea de apertura bucal der sube
    cambioY[1][56] = -0.02f; // Centro del labio inferior baja para abrir la boca

    // Mejillas (pomulos internos y curvatura externa): suben y se abren en arco
    cambioX[1][57] = -0.03f; // Pomulo interno izq se abre hacia afuera
    cambioY[1][57] =  0.04f; // Pomulo interno izq sube
    cambioX[1][58] =  0.03f; // Pomulo interno der se abre hacia afuera
    cambioY[1][58] =  0.04f; // Pomulo interno der sube
    cambioY[1][4]  =  0.03f; // Mejilla externa izq sube
    cambioY[1][10] =  0.03f; // Mejilla externa der sube

    // 2. ENOJADO: cejas inclinadas hacia el centro y boca tensa
    // Ceja Izquierda Nodos 14 - 18
    cambioY[2][14] =  0.03f; // Colita exterior sube ligeramente
    cambioY[2][15] =  0.01f; // Arco central de la ceja izq sube casi imperceptible
    cambioY[2][16] = -0.05f; // Cabeza superior izq baja drasticamente hacia el entrecejo
    cambioY[2][17] = -0.05f; // Cabeza inferior izq baja drasticamente hacia el entrecejo
    cambioY[2][18] =  0.02f; // Colita inferior izq sube para acentuar el angulo agresivo

    // Ceja Derecha Nodos 19 - 23
    cambioY[2][19] = -0.05f; // Cabeza superior der baja drasticamente hacia el entrecejo
    cambioY[2][20] =  0.01f; // Arco central de la ceja der sube casi imperceptible
    cambioY[2][21] =  0.03f; // Colita exterior der sube ligeramente
    cambioY[2][22] =  0.02f; // Colita inferior der sube para acentuar el angulo agresivo
    cambioY[2][23] = -0.05f; // Cabeza inferior der baja drasticamente hacia el entrecejo

    // Comisuras Nodos 46 y 52
    cambioY[2][46] = -0.05f; // Comisura labial izq baja
    cambioY[2][52] = -0.05f; // Comisura labial der baja
    cambioY[2][54] = -0.02f; // Centro de la apertura bucal baja ligeramente
    cambioY[2][56] = -0.02f; // Centro del labio inferior baja para tensar la boca

    // 3. TRISTE: extremos internos de las cejas arriba y comisuras caidas
    // Ceja Izquierda Nodos 14 - 18
    cambioY[3][14] = -0.04f; // Colita exterior izq baja
    cambioY[3][15] =  0.01f; // Arco central de la ceja izq permanece estable
    cambioY[3][16] =  0.06f; // Cabeza superior izq sube formando arco triste
    cambioY[3][17] =  0.06f; // Cabeza inferior izq sube formando arco triste
    cambioY[3][18] =  0.01f; // Colita inferior izq sube para mantener separacion con el ojo

    // Ceja Derecha Nodos 19 - 23
    cambioY[3][19] =  0.06f; // Cabeza superior der sube formando arco triste
    cambioY[3][20] =  0.01f; // Arco central de la ceja der permanece estable
    cambioY[3][21] = -0.04f; // Colita exterior der baja
    cambioY[3][22] =  0.01f; // Colita inferior der sube para mantener separacion con el ojo
    cambioY[3][23] =  0.06f; // Cabeza inferior der sube formando arco triste

    // Comisuras
    cambioY[3][46] = -0.06f; // Comisura labial izq cae acentuadamente
    cambioY[3][52] = -0.06f; // Comisura labial der cae acentuadamente
    cambioY[3][47] = -0.02f; // Borde superior del labio izq baja suavemente
    cambioY[3][51] = -0.02f; // Borde superior del labio der baja suavemente
}


// Construccion del grafo

// Inicializa un vertice con su nombre, posicion base y lista de vecinos vacia
void crear_vertice(int idx, const char *nombre, float x, float y, float z) {
    grafo[idx].nombre = nombre;
    grafo[idx].x = x;
    grafo[idx].y = y;
    grafo[idx].z = z;
    grafo[idx].adyacente = NULL;
}

int total_aristas = 0;   // se va contando al construir el grafo

// Revisa si ya existe la arista origen -> destino en la lista de adyacencia
int existe_arista(int origen, int destino) {
    NodoVecino *actual = grafo[origen].adyacente;
    while (actual != NULL) {
        if (actual->destino == destino) return 1;
        actual = actual->sig;
    }
    return 0;
}

// Agrega la arista origen -> destino insertando al inicio de la lista
// de adyacencia del vertice origen
void conectar(int origen, int destino) {
    NodoVecino *nuevo = (NodoVecino*)malloc(sizeof(NodoVecino));
    nuevo->destino = destino;
    nuevo->sig = grafo[origen].adyacente;
    grafo[origen].adyacente = nuevo;
    total_aristas++;
}

// Crea todos los vertices con sus coordenadas base y saca las aristas de los triangulos
void construir_grafo(void) {
    for (int i = 0; i < TOTAL_NODOS; i++)
        crear_vertice(i, nombres_nodo[i], rostro[i][0], rostro[i][1], profundidad[i]);

    // Cada lado de un triangulo es una arista. Los triangulos comparten lados,
    // por eso se revisa que no se agregue dos veces la misma arista.
    for (int t = 0; t < NUM_TRIANGULOS; t++) {
        for (int k = 0; k < 3; k++) {
            int a = triangulos[t][k];
            int b = triangulos[t][(k + 1) % 3];
            if (!existe_arista(a, b) && !existe_arista(b, a))
                conectar(a, b);
        }
    }
}

// Salida en consola: inventario de nodos 
void imprimir_nodos(void) {
    printf("\n=== INVENTARIO DE NODOS (pose base) ===\n");
    printf("%-4s %-18s %8s %8s %8s\n", "ID", "Nombre", "X", "Y", "Z");
    printf("--------------------------------------------------\n");
    for (int i = 0; i < TOTAL_NODOS; i++)
        printf("%-4d %-18s %+8.2f %+8.2f %+8.2f\n", i, grafo[i].nombre, grafo[i].x, grafo[i].y, grafo[i].z);
    printf("--------------------------------------------------\n");
    printf("Total: %d nodos, %d aristas, %d triangulos\n\n", TOTAL_NODOS, total_aristas, NUM_TRIANGULOS);
}

// Expresiones
void aplicar_expresion(int estado) {
    for (int i = 0; i < TOTAL_NODOS; i++) {
        grafo[i].x = rostro[i][0] + cambioX[estado][i];
        grafo[i].y = rostro[i][1] + cambioY[estado][i];
    }
    estado_actual = estado;
    glutSetWindowTitle(nombres_estado[estado_actual]);
}


// Variables de visualizacion
int mostrar_textura = 1;   // T: activa/desactiva la textura
int mostrar_malla   = 0;   // M: activa/desactiva aristas y nodos
int modo_alambrico  = 0;   // F: alterna entre solido texturizado (GL_FILL) y alambrico (GL_LINE)

// Cada parte del rostro tiene su propia textura y su propia funcion, como en la
// tetera (cargar_textura y cargar_text_tetera)
static GLuint tex_piel_id;
static GLuint tex_ceja_id;
static GLuint tex_ojo_id;
static GLuint tex_boca_id;

// Caja de cada parte en la pose base {x minima, y minima, ancho, alto}.
// Con ella cada nodo recibe su (u,v) entre 0 y 1:
//      u = (x - x minima) / ancho        v = (y - y minima) / alto
const float caja_region[NUM_REG][4] = {
    {-0.65f, -0.75f, 1.30f, 1.50f},   // piel (toda la cara)
    {-0.45f,  0.20f, 0.34f, 0.09f},   // ceja izquierda
    { 0.11f,  0.20f, 0.34f, 0.09f},   // ceja derecha
    {-0.42f,  0.08f, 0.28f, 0.11f},   // ojo izquierdo
    { 0.14f,  0.08f, 0.28f, 0.11f},   // ojo derecho
    {-0.24f, -0.42f, 0.48f, 0.17f}    // boca
};


// PIEL: verde, con las fosas nasales y la verruga de la nariz
void cargar_text_piel(int width, int height)
{
    GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

    for(int i = 0; i < height; i++)
    {
        for(int j = 0; j < width; j++)
        {
            // Posicion (x,y) del rostro que le toca a este pixel
            float x = -0.65f + 1.3f * j / (width - 1);
            float y = -0.75f + 1.5f * i / (height - 1);

            // La nariz es simetrica, con |x| se hacen las dos fosas de una vez
            float ax = x;
            if(ax < 0.0f)
            {
                ax = -ax;
            }

            int idx = (i * width + j) * 3;

            if(ax > 0.026f && ax < 0.074f && y > -0.146f && y < -0.124f) // Fosas nasales
            {
                imagen[idx + 0] = 26;
                imagen[idx + 1] = 51;
                imagen[idx + 2] = 20;
            }
            else if((x - 0.045f) * (x - 0.045f) + (y + 0.045f) * (y + 0.045f) < 0.0007f) // Verruga
            {
                imagen[idx + 0] = 64;
                imagen[idx + 1] = 102;
                imagen[idx + 2] = 38;
            }
            else                                                          // Piel verde
            {
                imagen[idx + 0] = 128;
                imagen[idx + 1] = 199;
                imagen[idx + 2] = 97;
            }
        }
    }

    glGenTextures(1, &tex_piel_id);
    glBindTexture(GL_TEXTURE_2D, tex_piel_id);

    //Parametros de textura y filtrado
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    //Cargar los bytes
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagen);

    free(imagen);
}

// CEJAS: color negro-morado
void cargar_text_ceja(int width, int height)
{
    GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

    for(int i = 0; i < height; i++)
    {
        for(int j = 0; j < width; j++)
        {
            int idx = (i * width + j) * 3;
            imagen[idx + 0] = 31;
            imagen[idx + 1] = 8;
            imagen[idx + 2] = 46;
        }
    }

    glGenTextures(1, &tex_ceja_id);
    glBindTexture(GL_TEXTURE_2D, tex_ceja_id);

    //Parametros de textura y filtrado
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    //Cargar los bytes
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagen);

    free(imagen);
}

// OJOS: blanco con iris amarillo y pupila negra en el centro.
// La imagen es 64 x 26 porque el ojo es mas ancho que alto (28 x 11),
// asi el iris se ve redondo.
void cargar_text_ojo(int width, int height)
{
    GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

    for(int i = 0; i < height; i++)
    {
        for(int j = 0; j < width; j++)
        {
            int dx = j - width / 2;        // distancia al centro de la imagen
            int dy = i - height / 2;
            int d2 = dx * dx + dy * dy;    // distancia al cuadrado
            int idx = (i * width + j) * 3;

            if(d2 < 25)                    // Pupila negra
            {
                imagen[idx + 0] = 0;
                imagen[idx + 1] = 0;
                imagen[idx + 2] = 0;
            }
            else if(d2 < 121)              // Iris amarillo
            {
                imagen[idx + 0] = 230;
                imagen[idx + 1] = 217;
                imagen[idx + 2] = 26;
            }
            else                           // Blanco del ojo
            {
                imagen[idx + 0] = 242;
                imagen[idx + 1] = 242;
                imagen[idx + 2] = 204;
            }
        }
    }

    glGenTextures(1, &tex_ojo_id);
    glBindTexture(GL_TEXTURE_2D, tex_ojo_id);

    //Parametros de textura y filtrado
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    //Cargar los bytes
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagen);

    free(imagen);
}

// BOCA: labios morados
void cargar_text_boca(int width, int height)
{
    GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

    for(int i = 0; i < height; i++)
    {
        for(int j = 0; j < width; j++)
        {
            int idx = (i * width + j) * 3;
            imagen[idx + 0] = 102;
            imagen[idx + 1] = 18;
            imagen[idx + 2] = 128;
        }
    }

    glGenTextures(1, &tex_boca_id);
    glBindTexture(GL_TEXTURE_2D, tex_boca_id);

    //Parametros de textura y filtrado
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    //Cargar los bytes
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagen);

    free(imagen);
}

// Crea las 4 texturas (ancho y alto de cada imagen)
void crear_texturas(void)
{
    cargar_text_piel(208, 240);
    cargar_text_ceja(16, 16);
    cargar_text_ojo(64, 26);
    cargar_text_boca(16, 16);
}

// Normal unitaria de un triangulo con el producto cruz de dos de sus aristas
void calcular_normal_triangulo(Vertice p1, Vertice p2, Vertice p3, float *normal)
{
    float v1x = p2.x - p1.x, v1y = p2.y - p1.y, v1z = p2.z - p1.z;
    float v2x = p3.x - p1.x, v2y = p3.y - p1.y, v2z = p3.z - p1.z;

    // Producto cruz (v1 x v2)
    normal[0] = v1y * v2z - v1z * v2y;
    normal[1] = v1z * v2x - v1x * v2z;
    normal[2] = v1x * v2y - v1y * v2x;

    // Normalizacion
    float len = sqrtf(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
    if (len > 1e-5f)
    {
        normal[0] /= len;
        normal[1] /= len;
        normal[2] /= len;
    }
}

// Dibuja todos los triangulos del rostro con su textura, su normal y su Z.
// Se dibuja parte por parte (piel, cejas, ojos, boca) para usar la textura de cada una.
void dibujar_rostro(void) {
    if (modo_alambrico)
        glColor3f(0.0f, 0.45f, 0.0f);          // lineas verdes para que se vean sobre el fondo blanco
    else if (mostrar_textura)
        glColor3f(1.0f, 1.0f, 1.0f);           // blanco para que la textura no cambie de color
    else
        glColor3f(0.50f, 0.78f, 0.38f);        // sin textura: solo el color de la piel

    for (int r = 0; r < NUM_REG; r++) {
        if (mostrar_textura && !modo_alambrico) {
            glEnable(GL_TEXTURE_2D);

            // Textura de cada parte (los dos ojos usan la misma, igual las dos cejas)
            if (r == REG_PIEL)
                glBindTexture(GL_TEXTURE_2D, tex_piel_id);
            else if (r == REG_CEJA_IZQ || r == REG_CEJA_DER)
                glBindTexture(GL_TEXTURE_2D, tex_ceja_id);
            else if (r == REG_OJO_IZQ || r == REG_OJO_DER)
                glBindTexture(GL_TEXTURE_2D, tex_ojo_id);
            else
                glBindTexture(GL_TEXTURE_2D, tex_boca_id);

            // La textura se mezcla con la luz
            glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        }

        glBegin(GL_TRIANGLES);
            for (int t = 0; t < NUM_TRIANGULOS; t++) {
                if (triangulos[t][3] != r)     // solo los triangulos de esta parte
                    continue;

                int a = triangulos[t][0];
                int b = triangulos[t][1];
                int c = triangulos[t][2];
                float n[3];

                calcular_normal_triangulo(grafo[a], grafo[b], grafo[c], n);
                glNormal3f(n[0], n[1], n[2]);

                for (int k = 0; k < 3; k++) {
                    int id = triangulos[t][k];
                    // (u,v) sale de la pose base y de la caja de la parte,
                    // asi la textura se mueve junto con el nodo
                    glTexCoord2f((rostro[id][0] - caja_region[r][0]) / caja_region[r][2],
                                 (rostro[id][1] - caja_region[r][1]) / caja_region[r][3]);
                    glVertex3f(grafo[id].x, grafo[id].y, grafo[id].z);
                }
            }
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }

    // Linea de apertura bucal (separa labio superior e inferior), solo en modo solido.
    // Se sube un poquito en Z para que no la tape el labio.
    if (!modo_alambrico) {
        const int apertura[5] = {46, 53, 54, 55, 52};
        glDisable(GL_LIGHTING);
        glLineWidth(2.0f);
        glColor3f(0.10f, 0.0f, 0.14f);
        glBegin(GL_LINES);
            for (int i = 0; i < 4; i++) {
                int a = apertura[i], b = apertura[i + 1];
                glVertex3f(grafo[a].x, grafo[a].y, grafo[a].z + 0.01f);
                glVertex3f(grafo[b].x, grafo[b].y, grafo[b].z + 0.01f);
            }
        glEnd();
        glEnable(GL_LIGHTING);
    }
}
