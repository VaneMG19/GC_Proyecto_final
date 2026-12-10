
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <GL/glut.h>

//El rostro de la brujita (codigo de yo_cara8.c)
#include "rostro.h"

//Para el timer: 16 ms entre cuadros son aprox. 60 cuadros por segundo
#define MS_CUADRO 16
#define DT 0.016f

//Fisica del perro
#define ANCHO_CARRIL 1.8f
#define GRAVEDAD -24.0f
#define VEL_SALTO 9.0f

//Texturas
//Identificadores de las 4 texturas los asigna glGenTextures en las funciones cargar_text_*
static GLuint tex_piso_id;
static GLuint tex_pasto_id;
static GLuint tex_pelaje_id;
static GLuint tex_oscuro_id;

//Posicion y estado del perro
static float perro_x = 0.0f;      //avanza por la pista
static float perro_y = 0.0f;      //altura (salto)
static float perro_z = 0.0f;      //carril
static float perro_vy = 0.0f;     //velocidad vertical del salto
static float perro_yaw = 0.0f;    //se voltea un poco al cambiar de carril
static int carril = 0;            //-1, 0 o 1
static int en_suelo = 1;
//Velocidad con la que avanza el perro (unidades por segundo)
static float velocidad = 7.0f;

//Angulos de la animacion de correr
static float ang_pata = 0.0f;
static float dir_pata = 1.0f;
static float ang_cola = 0.0f;
static float dir_cola = 1.0f;
static float ang_oreja = 10.0f;

//Juego
#define META 200.0f          //el perro gana al llegar a esta x
#define VIDAS_INICIO 3

static int vidas = VIDAS_INICIO;
static int puntos = 0;
static int invulnerable = 0;     //cuadros que faltan para poder ser golpeado otra vez
static float ang_premio = 0.0f;  //los premios giran
//Tamano actual de la ventana en pixeles (reshape lo actualiza); lo usa el HUD en 2D
static int ancho_ventana = 960;
static int alto_ventana = 640;

//Puntos que da cada pelota
#define PUNTOS_PELOTA 20

//Lista enlazada de objetos de la pista (se usa para obstaculos y para premios)
typedef struct NodoObjeto
{
	int tipo;
	float x;
	float y;
	float z;
	int activo;                 //los premios se desactivan al recogerlos
	struct NodoObjeto *sig;
} NodoObjeto;

//Cabezas de las listas (NULL = lista vacia)
static NodoObjeto *obstaculos = NULL;
static NodoObjeto *premios = NULL;

//Pila de estados del juego (un arreglo y un tope, como una pila de clase)
#define ESTADO_MENU 0
#define ESTADO_JUGANDO 1
#define ESTADO_PAUSA 2
#define ESTADO_GANO 3
#define ESTADO_PERDIO 4
#define ESTADO_CINEMATICA 5
#define MAX_PILA 8

//La pila es un arreglo: pila_estados[tope] es el estado actual (tope = -1 es pila vacia).
//La pausa se apila encima de JUGANDO o CINEMATICA y al continuar se desapila
static int pila_estados[MAX_PILA];
static int tope = -1;

//Mete un estado a la pila
void apilar_estado(int e)
{
	//Solo se agrega si todavia hay lugar en el arreglo
	if (tope < MAX_PILA - 1)
	{
		tope++;
		pila_estados[tope] = e;
	}
}

//Saca el estado de arriba (el menu nunca se saca, siempre queda uno)
void desapilar_estado(void)
{
	if (tope > 0)
		tope--;
}

//Estado actual: el que esta hasta arriba
int estado_juego(void)
{
	return pila_estados[tope];
}

//1 si se esta en la cinematica (o en pausa dentro de la cinematica)
int en_cinematica(void)
{
	int e = estado_juego();

	if (e == ESTADO_CINEMATICA) return 1;
	if (e == ESTADO_PAUSA && tope > 0 && pila_estados[tope - 1] == ESTADO_CINEMATICA) return 1;
	return 0;
}

//La brujita
#define TITULO "El perro salchicha y la brujita"
#define BRUJA_DIST 24.0f        //que tan adelante del perro flota
#define BRUJA_Y 4.6f            //altura del centro del rostro
#define BRUJA_ESCALA 3.4f       //el rostro mide como 1.3 unidades, se agranda

static int expr_actual = -1;    //expresion que se esta mostrando
static int expr_temporal = 0;   //cuadros que faltan de una expresion de reaccion
static int expr_reaccion = 0;   //cual es esa expresion de reaccion

//Combate
#define VEL_PROY_BRUJA 14.0f        //velocidad de las bolas de la brujita
#define VEL_PELOTA 26.0f            //velocidad de la pelota que lanza el perro
#define BRUJA_INTERVALO 90          //cuadros entre disparos (1.5 segundos)
#define GOLPES_PARA_ATURDIR 3
#define ATURDIDA_CUADROS 240        //4 segundos aturdida
#define MAX_MUNICION 9

static int municion = 1;            //pelotas guardadas para lanzar
static int golpes_bruja = 0;        //aciertos a la brujita
static int aturdida = 0;            //cuadros que le faltan de estar aturdida
static int sacudida = 0;            //cuadros de sacudida despues de un golpe
static int cuenta_disparo = BRUJA_INTERVALO;
static int ojo_turno = 0;           //de cual ojo sale el siguiente disparo

//Lista enlazada de proyectiles
typedef struct NodoProyectil
{
	float x, y, z;
	float vx, vy, vz;
	int dueno;                      //0 = brujita, 1 = perro
	struct NodoProyectil *sig;
} NodoProyectil;

static NodoProyectil *proyectiles = NULL;

//Cinematica
//Un keyframe de camara: donde esta el ojo y hacia donde mira
typedef struct Camara
{
	float x, y, z;              //ojo
	float cx, cy, cz;           //centro (hacia donde mira)
} Camara;

//Escena de la cinematica (se guardan en una cola)
typedef struct NodoEscena
{
	int id;
	float dur;                  //duracion en segundos
	int ref;                    //0 = camara relativa al perro, 1 = relativa a la brujita
	int orbital;                //1 = la camara da una vuelta alrededor del punto de referencia
	Camara ini, fin;            //keyframes de la camara
	float vel_perro;            //que tan rapido camina el perro
	float bd_ini, bd_fin;       //distancia de la brujita al perro
	float by_ini, by_fin;       //altura de la brujita
	int visible;                //1 = se ve a la brujita
	int expr_ini, expr_fin;     //expresiones entre las que se interpola el rostro
	int quien1, quien2;         //quien habla: 0 narrador, 1 brujita, 2 perro
	const char *linea1, *linea2;
	struct NodoEscena *sig;
} NodoEscena;

//Arbol de dialogo (arbol binario)
typedef struct NodoDialogo
{
	char *texto;
	int quien;                  //0 narrador, 1 brujita, 2 perro
	float dur;                  //segundos que se muestra
	int decision;               //1 = el jugador elige entre izq (ladrar) y der (huir)
	struct NodoDialogo *izq, *der;
} NodoDialogo;

static float cin_bruja_dist = BRUJA_DIST;   //posicion de la brujita durante la cinematica
static float cin_bruja_y = BRUJA_Y;
static int cin_bruja_visible = 1;
static NodoEscena *escena = NULL;           //escena que se esta reproduciendo

//Funciones de la cinematica (estan mas abajo)
void iniciar_cinematica(void);
void terminar_cinematica(void);
void liberar_cinematica(void);
void elegir_dialogo(int eleccion);
void camara_cinematica(void);
void dibujar_extras_cine(void);
void dibujar_overlay_cine(void);
void actualizar_cinematica(void);

//Poner el material de un objeto: color, brillo especular y dureza del brillo
void poner_material(float r, float g, float b, float espec, float brillo)
{
	GLfloat amb[] = {r * 0.4f, g * 0.4f, b * 0.4f, 1.0f};
	GLfloat dif[] = {r, g, b, 1.0f};
	GLfloat esp[] = {espec, espec, espec, 1.0f};
	GLfloat bri[] = {brillo};

	glMaterialfv(GL_FRONT, GL_AMBIENT, amb);
	glMaterialfv(GL_FRONT, GL_DIFFUSE, dif);
	glMaterialfv(GL_FRONT, GL_SPECULAR, esp);
	glMaterialfv(GL_FRONT, GL_SHININESS, bri);
}

//Textura del camino: losas de piedra de dos tonos con juntas
void cargar_text_piso(int width, int height)
{
	//Arreglo con la imagen: 3 bytes (rojo, verde, azul) por cada pixel
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	//Se llena la imagen pixel por pixel (i = fila, j = columna, idx = posicion en el arreglo)
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
			//losa: tablero de losas de 32 pixeles; junta: linea oscura entre las losas
			int losa  = (((i & 0x20) == 0) ^ ((j & 0x20) == 0));
			int junta = ((i & 0x1F) == 0) || ((j & 0x1F) == 0);

			if (junta)
			{
				imagen[idx + 0] = 70;
				imagen[idx + 1] = 65;
				imagen[idx + 2] = 60;
			}
			else if (losa)
			{
				imagen[idx + 0] = 160;
				imagen[idx + 1] = 150;
				imagen[idx + 2] = 135;
			}
			else
			{
				imagen[idx + 0] = 140;
				imagen[idx + 1] = 132;
				imagen[idx + 2] = 120;
			}
		}
	}

	//Se crea la textura, se activa (bind) y se configura: REPEAT repite la imagen fuera de 0 a 1
	//y LINEAR suaviza la imagen al agrandarla o reducirla
	glGenTextures(1, &tex_piso_id);
	glBindTexture(GL_TEXTURE_2D, tex_piso_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	//Se copia la imagen a la textura (nivel 0, formato RGB, 8 bits por canal)
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	//La imagen ya esta en la textura, se libera la copia en memoria
	free(imagen);
}

//Textura del pasto: dos verdes y algunos puntos claros
void cargar_text_pasto(int width, int height)
{
	//Arreglo con la imagen: 3 bytes (rojo, verde, azul) por cada pixel
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	//Se llena la imagen pixel por pixel (i = fila, j = columna, idx = posicion en el arreglo)
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
			//c alterna dos verdes en rayitas; claro marca puntitos de pasto claro repartidos con una formula
			int c = (((i >> 1) ^ (j >> 2)) & 1);
			int claro = ((i * 7 + j * 13) % 17 == 0);

			if (claro)
			{
				imagen[idx + 0] = 95;
				imagen[idx + 1] = 160;
				imagen[idx + 2] = 70;
			}
			else if (c)
			{
				imagen[idx + 0] = 50;
				imagen[idx + 1] = 118;
				imagen[idx + 2] = 45;
			}
			else
			{
				imagen[idx + 0] = 40;
				imagen[idx + 1] = 100;
				imagen[idx + 2] = 38;
			}
		}
	}

	//Se crea la textura, se activa (bind) y se configura: REPEAT repite la imagen fuera de 0 a 1
	//y LINEAR suaviza la imagen al agrandarla o reducirla
	glGenTextures(1, &tex_pasto_id);
	glBindTexture(GL_TEXTURE_2D, tex_pasto_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	//Se copia la imagen a la textura (nivel 0, formato RGB, 8 bits por canal)
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	//La imagen ya esta en la textura, se libera la copia en memoria
	free(imagen);
}

//Textura del pelaje: dos cafes parecidos en tablero, como la cara de clase
void cargar_text_pelaje(int width, int height)
{
	//Arreglo con la imagen: 3 bytes (rojo, verde, azul) por cada pixel
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	//Se llena la imagen pixel por pixel (i = fila, j = columna, idx = posicion en el arreglo)
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
			//Tablero de cuadritos de 4 pixeles: c vale 255 o 0 y decide cual de los dos cafes se usa
			int c = (((i & 0x4) == 0) ^ ((j & 0x4) == 0)) * 255;

			if (c)
			{
				imagen[idx + 0] = 160;
				imagen[idx + 1] = 98;
				imagen[idx + 2] = 48;
			}
			else
			{
				imagen[idx + 0] = 140;
				imagen[idx + 1] = 82;
				imagen[idx + 2] = 38;
			}
		}
	}

	//Se crea la textura, se activa (bind) y se configura: REPEAT repite la imagen fuera de 0 a 1
	//y LINEAR suaviza la imagen al agrandarla o reducirla
	glGenTextures(1, &tex_pelaje_id);
	glBindTexture(GL_TEXTURE_2D, tex_pelaje_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	//Se copia la imagen a la textura (nivel 0, formato RGB, 8 bits por canal)
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	//La imagen ya esta en la textura, se libera la copia en memoria
	free(imagen);
}

//Textura del pelo oscuro (orejas, patas, nariz y ojos)
void cargar_text_oscuro(int width, int height)
{
	//Arreglo con la imagen: 3 bytes (rojo, verde, azul) por cada pixel
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	//Se llena la imagen pixel por pixel (i = fila, j = columna, idx = posicion en el arreglo)
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
			//Igual que el pelaje pero con cafes mas oscuros
			int c = (((i & 0x4) == 0) ^ ((j & 0x4) == 0)) * 255;

			if (c)
			{
				imagen[idx + 0] = 80;
				imagen[idx + 1] = 46;
				imagen[idx + 2] = 28;
			}
			else
			{
				imagen[idx + 0] = 60;
				imagen[idx + 1] = 34;
				imagen[idx + 2] = 22;
			}
		}
	}

	//Se crea la textura, se activa (bind) y se configura: REPEAT repite la imagen fuera de 0 a 1
	//y LINEAR suaviza la imagen al agrandarla o reducirla
	glGenTextures(1, &tex_oscuro_id);
	glBindTexture(GL_TEXTURE_2D, tex_oscuro_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	//Se copia la imagen a la textura (nivel 0, formato RGB, 8 bits por canal)
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	//La imagen ya esta en la textura, se libera la copia en memoria
	free(imagen);
}

//Dibuja un rectangulo horizontal con textura (dos triangulos)
//esc dice cada cuantas unidades se repite la textura
void suelo(float xa, float xb, float za, float zb, float esc)
{
	//Normal hacia arriba (+y) para que la luz ilumine el piso
	glNormal3f(0.0f, 1.0f, 0.0f);
	//Dos triangulos forman el rectangulo; las coordenadas de textura se dividen entre esc
	glBegin(GL_TRIANGLES);
		glTexCoord2f(xa / esc, za / esc); glVertex3f(xa, 0.0f, za);
		glTexCoord2f(xb / esc, za / esc); glVertex3f(xb, 0.0f, za);
		glTexCoord2f(xb / esc, zb / esc); glVertex3f(xb, 0.0f, zb);

		glTexCoord2f(xa / esc, za / esc); glVertex3f(xa, 0.0f, za);
		glTexCoord2f(xb / esc, zb / esc); glVertex3f(xb, 0.0f, zb);
		glTexCoord2f(xa / esc, zb / esc); glVertex3f(xa, 0.0f, zb);
	glEnd();
}

//Dibuja el camino, el pasto, las vallas, los arboles y la luna
void dibujar_escenario(void)
{
	//Solo se dibuja un tramo cerca del perro (30 atras y 90 adelante); el tramo se mueve con el perro
	float x0 = perro_x - 30.0f;
	float x1 = perro_x + 90.0f;

	//GL_MODULATE: el color de la textura se multiplica por el de la luz
	glEnable(GL_TEXTURE_2D);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	//Camino de piedra
	poner_material(1.0f, 1.0f, 1.0f, 0.05f, 5.0f);
	glBindTexture(GL_TEXTURE_2D, tex_piso_id);
	suelo(x0, x1, -3.4f, 3.4f, 3.0f);

	//Pasto a los dos lados
	glBindTexture(GL_TEXTURE_2D, tex_pasto_id);
	suelo(x0, x1, 3.4f, 40.0f, 4.0f);
	suelo(x0, x1, -40.0f, -3.4f, 4.0f);

	//De aqui en adelante los objetos no llevan textura
	glDisable(GL_TEXTURE_2D);

	//Vallas: un poste cada 3 unidades y dos barras largas
	poner_material(0.55f, 0.36f, 0.18f, 0.05f, 5.0f);
	//Indice del primer poste que cae dentro del tramo visible
	int primero = (int)(x0 / 3.0f);
	for (int i = primero; i * 3.0f < x1; i++)
	{
		glPushMatrix();
			glTranslatef(i * 3.0f, 0.4f, 3.7f);
			glScalef(0.16f, 0.8f, 0.16f);
			glutSolidCube(1.0);
		glPopMatrix();

		glPushMatrix();
			glTranslatef(i * 3.0f, 0.4f, -3.7f);
			glScalef(0.16f, 0.8f, 0.16f);
			glutSolidCube(1.0);
		glPopMatrix();
	}
	//Dos barras largas horizontales, una por cada lado del camino (un cubo muy estirado)
	glPushMatrix();
		glTranslatef((x0 + x1) / 2.0f, 0.6f, 3.7f);
		glScalef(x1 - x0, 0.08f, 0.06f);
		glutSolidCube(1.0);
	glPopMatrix();
	glPushMatrix();
		glTranslatef((x0 + x1) / 2.0f, 0.6f, -3.7f);
		glScalef(x1 - x0, 0.08f, 0.06f);
		glutSolidCube(1.0);
	glPopMatrix();

	//Arboles: un tronco (cubo) y una copa (esfera), uno cada 8 unidades
	int primer_arbol = (int)(x0 / 8.0f);
	for (int i = primer_arbol; i * 8.0f < x1; i++)
	{
		//Los arboles se alternan de lado y su distancia y tamano cambian con operaciones sobre i
		//(se ven distintos sin usar numeros aleatorios y no cambian entre cuadros)
		float lado = (i % 2 == 0) ? 1.0f : -1.0f;
		float z = lado * (8.0f + (i * 37) % 5);
		float tam = 0.8f + ((i * 13) % 7) * 0.1f;

		glPushMatrix();
			glTranslatef(i * 8.0f, 0.0f, z);

			poner_material(0.35f, 0.22f, 0.10f, 0.05f, 5.0f);
			glPushMatrix();
				glTranslatef(0.0f, 1.0f * tam, 0.0f);
				glScalef(0.5f * tam, 2.0f * tam, 0.5f * tam);
				glutSolidCube(1.0);
			glPopMatrix();

			poner_material(0.12f, 0.45f, 0.15f, 0.05f, 5.0f);
			glPushMatrix();
				glTranslatef(0.0f, 3.2f * tam, 0.0f);
				glutSolidSphere(1.5 * tam, 16, 16);
			glPopMatrix();
		glPopMatrix();
	}

	//Luna (sin luz, para que se vea brillante)
	glDisable(GL_LIGHTING);
	glColor3f(0.95f, 0.95f, 0.80f);
	glPushMatrix();
		glTranslatef(perro_x + 70.0f, 22.0f, -40.0f);
		glutSolidSphere(4.0, 20, 20);
	glPopMatrix();
	glEnable(GL_LIGHTING);
}

//Cubo escalado: sirve para hacer cada parte del perro
void caja(float sx, float sy, float sz)
{
	glPushMatrix();
		glScalef(sx, sy, sz);
		glutSolidCube(1.0);
	glPopMatrix();
}

//Activa una textura en el perro. Las coordenadas se generan con glTexGen (como la tetera)
void activar_textura(GLuint id)
{
	GLfloat plano_s[4] = {3.0f, 0.0f, 3.0f, 0.0f};
	GLfloat plano_t[4] = {0.0f, 3.0f, 3.0f, 0.0f};

	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, id);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	//glTexGen calcula las coordenadas de textura con la posicion del vertice (no se usa glTexCoord)
	glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
	glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
	glTexGenfv(GL_S, GL_OBJECT_PLANE, plano_s);
	glTexGenfv(GL_T, GL_OBJECT_PLANE, plano_t);
	glEnable(GL_TEXTURE_GEN_S);
	glEnable(GL_TEXTURE_GEN_T);
}

//Apaga la textura y la generacion automatica de coordenadas
void desactivar_textura(void)
{
	glDisable(GL_TEXTURE_GEN_S);
	glDisable(GL_TEXTURE_GEN_T);
	glDisable(GL_TEXTURE_2D);
}

//Dibuja una pata. Se gira desde la cadera y el pie cuelga de la pata
void dibujar_pata(float x, float z, float angulo)
{
	glPushMatrix();
		glTranslatef(x, -0.2f, z);              //cadera u hombro
		glRotatef(angulo, 0.0f, 0.0f, 1.0f);

		activar_textura(tex_pelaje_id);
		glPushMatrix();
			glTranslatef(0.0f, -0.18f, 0.0f);
			caja(0.16f, 0.36f, 0.16f);
		glPopMatrix();

		//Pie (se mueve junto con la pata)
		activar_textura(tex_oscuro_id);
		glTranslatef(0.0f, -0.36f, 0.0f);
		glPushMatrix();
			glTranslatef(0.06f, -0.04f, 0.0f);
			caja(0.28f, 0.08f, 0.18f);
		glPopMatrix();
	glPopMatrix();
}

//Dibuja el perro salchicha. El cuerpo es la raiz y todo lo demas cuelga de el
void dibujar_perro(void)
{
	//inclina: giro del cuerpo al saltar; rebote: sube y baja un poco al trotar
	//pata_a y pata_b: angulos de los dos pares de patas (en diagonal)
	float inclina = 0.0f;
	float rebote = 0.0f;
	float pata_a, pata_b;

	if (en_suelo)
	{
		//Trote: las patas en diagonal van juntas
		pata_a = ang_pata;
		pata_b = -ang_pata;
		rebote = ang_pata;
		if (rebote < 0.0f) rebote = -rebote;
		rebote = 0.05f * rebote / 35.0f;
	}
	else
	{
		//En el aire: delanteras al frente, traseras atras y el cuerpo se inclina
		pata_a = 45.0f;
		pata_b = -45.0f;
		inclina = perro_vy * 2.0f;
		if (inclina > 25.0f) inclina = 25.0f;
		if (inclina < -25.0f) inclina = -25.0f;
	}

	//El cuerpo es la raiz de la jerarquia: la posicion y el giro que se aplican aqui
	//afectan a todas las partes que cuelgan de el (cabeza, cola, orejas y patas)
	glPushMatrix();
		glTranslatef(perro_x, perro_y + 0.64f + rebote, perro_z);
		glRotatef(perro_yaw, 0.0f, 1.0f, 0.0f);
		glRotatef(inclina, 0.0f, 0.0f, 1.0f);

		//Material blanco para que se vea el color de la textura
		poner_material(1.0f, 1.0f, 1.0f, 0.15f, 8.0f);

		//Cuerpo
		activar_textura(tex_pelaje_id);
		caja(1.9f, 0.5f, 0.55f);

		//Cola: gira en Y para menearse
		glPushMatrix();
			glTranslatef(-0.95f, 0.1f, 0.0f);
			glRotatef(ang_cola, 0.0f, 1.0f, 0.0f);
			glTranslatef(-0.3f, 0.05f, 0.0f);
			caja(0.6f, 0.09f, 0.09f);
		glPopMatrix();

		//Cabeza
		glPushMatrix();
			glTranslatef(1.0f, 0.12f, 0.0f);

			activar_textura(tex_pelaje_id);
			glPushMatrix();
				glTranslatef(0.28f, 0.05f, 0.0f);
				caja(0.58f, 0.46f, 0.46f);
			glPopMatrix();

			//Hocico
			glPushMatrix();
				glTranslatef(0.7f, -0.05f, 0.0f);
				caja(0.46f, 0.22f, 0.26f);
			glPopMatrix();

			//Orejas: cuelgan y se mueven al correr
			activar_textura(tex_oscuro_id);
			for (int lado = -1; lado <= 1; lado += 2)
			{
				glPushMatrix();
					glTranslatef(0.05f, 0.2f, lado * 0.26f);
					glRotatef(ang_oreja, 0.0f, 0.0f, 1.0f);
					glTranslatef(0.0f, -0.2f, 0.0f);
					caja(0.26f, 0.42f, 0.06f);
				glPopMatrix();
			}

			//Nariz y ojos
			glPushMatrix();
				glTranslatef(0.95f, -0.03f, 0.0f);
				caja(0.1f, 0.12f, 0.16f);
			glPopMatrix();
			for (int lado = -1; lado <= 1; lado += 2)
			{
				glPushMatrix();
					glTranslatef(0.47f, 0.15f, lado * 0.235f);
					caja(0.07f, 0.07f, 0.04f);
				glPopMatrix();
			}
		glPopMatrix();

		//Patas: delanteras (x = 0.65) y traseras (x = -0.65)
		dibujar_pata(0.65f, 0.2f, pata_a);
		dibujar_pata(0.65f, -0.2f, pata_b);
		dibujar_pata(-0.65f, 0.2f, pata_b);
		dibujar_pata(-0.65f, -0.2f, pata_a);

		desactivar_textura();
	glPopMatrix();
}

//Lista enlazada de objetos obstaculos y premios

//Crea un nodo nuevo con malloc
NodoObjeto *crear_nodo(int tipo, float x, float y, float z)
{
	NodoObjeto *n = (NodoObjeto *)malloc(sizeof(NodoObjeto));

	n->tipo = tipo;
	n->x = x;
	n->y = y;
	n->z = z;
	n->activo = 1;
	n->sig = NULL;
	return n;
}

//Agrega un nodo al inicio de la lista (igual que conectar() del grafo)
void agregar_objeto(NodoObjeto **lista, int tipo, float x, float y, float z)
{
	NodoObjeto *n = crear_nodo(tipo, x, y, z);

	n->sig = *lista;
	*lista = n;
}

//Libera todos los nodos de una lista
void liberar_lista(NodoObjeto **lista)
{
	NodoObjeto *actual = *lista;

	while (actual != NULL)
	{
		NodoObjeto *siguiente = actual->sig;
		free(actual);
		actual = siguiente;
	}
	*lista = NULL;
}

//Pone los obstaculos y premios a lo largo de la pista con un patron fijo
//(cada 9 unidades hay un obstaculo y entre ellos un premio)
void construir_nivel(void)
{
	liberar_lista(&obstaculos);
	liberar_lista(&premios);

	//Se recorre la pista de 9 en 9 unidades hasta 10 antes de la meta.
	//Los carriles salen de formulas con i, asi el patron es fijo y repetible
	for (int i = 0; 18.0f + i * 9.0f < META - 10.0f; i++)
	{
		float x = 18.0f + i * 9.0f;
		int c = (i * 7 + i / 3) % 3 - 1;          //carril -1, 0 o 1
		int c2 = (c + 2) % 3 - 1;                 //otro carril distinto

		//Obstaculo principal
		agregar_objeto(&obstaculos, i % 2, x, 0.0f, c * ANCHO_CARRIL);

		//Cada 4 obstaculos hay uno mas en otro carril (siempre queda un carril libre)
		if (i % 4 == 3)
			agregar_objeto(&obstaculos, (i + 1) % 2, x, 0.0f, c2 * ANCHO_CARRIL);

		//Premio en el suelo, entre dos obstaculos
		agregar_objeto(&premios, 0, x + 4.5f, 0.7f, ((i * 5) % 3 - 1) * ANCHO_CARRIL);

		//Cada 3 obstaculos un premio en el aire sobre el obstaculo (hay que brincar)
		if (i % 3 == 2)
			agregar_objeto(&premios, 0, x, 2.0f, c * ANCHO_CARRIL);
	}
}

//Dibujo de obstaculos, premios y meta
//Dibuja los obstaculos de la lista (tipo 0 = caja de madera, tipo 1 = piedra)
void dibujar_obstaculos(void)
{
	NodoObjeto *n;

	//Se recorre la lista nodo por nodo hasta llegar a NULL
	for (n = obstaculos; n != NULL; n = n->sig)
	{
		//Solo los que estan cerca de la camara
		if (n->x < perro_x - 8.0f || n->x > perro_x + 70.0f) continue;

		glPushMatrix();
			glTranslatef(n->x, 0.0f, n->z);

			if (n->tipo == 0)            //caja de madera
			{
				poner_material(0.60f, 0.40f, 0.18f, 0.05f, 5.0f);
				glTranslatef(0.0f, 0.35f, 0.0f);
				caja(0.8f, 0.7f, 0.8f);
				poner_material(0.35f, 0.22f, 0.10f, 0.05f, 5.0f);
				caja(0.84f, 0.1f, 0.84f);
			}
			else                         //piedra
			{
				poner_material(0.50f, 0.50f, 0.55f, 0.20f, 10.0f);
				glTranslatef(0.0f, 0.35f, 0.0f);
				glScalef(0.55f, 0.35f, 0.55f);
				glutSolidSphere(1.0, 14, 14);
			}
		glPopMatrix();
	}
}

//Dibuja los premios (pelotas) que siguen activos; giran con ang_premio
void dibujar_premios(void)
{
	NodoObjeto *n;

	for (n = premios; n != NULL; n = n->sig)
	{
		if (!n->activo) continue;
		if (n->x < perro_x - 8.0f || n->x > perro_x + 70.0f) continue;

		glPushMatrix();
			glTranslatef(n->x, n->y, n->z);
			glRotatef(ang_premio, 0.0f, 1.0f, 0.0f);

			//Pelota roja con una franja blanca
			poner_material(0.90f, 0.15f, 0.15f, 0.60f, 40.0f);
			glutSolidSphere(0.24, 14, 14);
			poner_material(1.00f, 1.00f, 1.00f, 0.30f, 20.0f);
			caja(0.5f, 0.04f, 0.04f);
		glPopMatrix();
	}
}

//Meta: dos postes con una barra arriba y un tapete blanco y rojo
void dibujar_meta(void)
{
	poner_material(0.95f, 0.95f, 0.95f, 0.10f, 10.0f);
	for (int lado = -1; lado <= 1; lado += 2)
	{
		glPushMatrix();
			glTranslatef(META, 1.6f, lado * 3.5f);
			glScalef(0.3f, 3.2f, 0.3f);
			glutSolidCube(1.0);
		glPopMatrix();
	}
	poner_material(0.85f, 0.10f, 0.15f, 0.10f, 10.0f);
	glPushMatrix();
		glTranslatef(META, 3.2f, 0.0f);
		glScalef(0.3f, 0.5f, 7.3f);
		glutSolidCube(1.0);
	glPopMatrix();

	//Franja de meta sobre el camino
	poner_material(1.0f, 1.0f, 1.0f, 0.10f, 10.0f);
	glPushMatrix();
		glTranslatef(META, 0.02f, 0.0f);
		glScalef(0.6f, 0.04f, 6.8f);
		glutSolidCube(1.0);
	glPopMatrix();
}


//Combate: disparos de la brujita y pelotas del perro

//Donde esta el centro del rostro de la brujita en el mundo
void posicion_brujita(float *x, float *y, float *z)
{
	//flota: sube y baja suavemente con el tiempo (0.01745 = pi / 180, pasa grados a radianes)
	float flota = 0.25f * sinf(ang_premio * 0.01745f);

	//En la cinematica la brujita usa las variables de la escena; en el juego va fija adelante del perro
	if (en_cinematica())
	{
		*x = perro_x + cin_bruja_dist;
		*y = cin_bruja_y + flota;
		*z = 0.0f;
	}
	else
	{
		*x = perro_x + BRUJA_DIST;
		*y = BRUJA_Y + flota;
		*z = perro_z * 0.5f;
	}
}

//El perro recibe un golpe: pierde una vida y parpadea
void golpear_perro(void)
{
	vidas--;
	invulnerable = 90;       //1.5 segundos sin poder ser golpeado
	expr_reaccion = 1;       //la brujita se rie (Feliz)
	expr_temporal = 90;
	if (vidas <= 0)
	{
		vidas = 0;
		apilar_estado(ESTADO_PERDIO);
	}
}

//Agrega un proyectil al inicio de la lista
void agregar_proyectil(int dueno, float x, float y, float z, float vx, float vy, float vz)
{
	NodoProyectil *n = (NodoProyectil *)malloc(sizeof(NodoProyectil));

	n->x = x;
	n->y = y;
	n->z = z;
	n->vx = vx;
	n->vy = vy;
	n->vz = vz;
	n->dueno = dueno;
	n->sig = proyectiles;
	proyectiles = n;
}

//Libera todos los proyectiles
void liberar_proyectiles(void)
{
	NodoProyectil *actual = proyectiles;

	while (actual != NULL)
	{
		NodoProyectil *siguiente = actual->sig;
		free(actual);
		actual = siguiente;
	}
	proyectiles = NULL;
}

//La brujita dispara desde uno de sus ojos hacia donde va a estar el perro
void disparar_bruja(void)
{
	float wx, wy, wz;
	float ox, oy, oz;

	posicion_brujita(&wx, &wy, &wz);

	//Posicion del ojo en el mundo (el rostro esta girado y escalado)
	ox = wx - 0.4f;
	oy = wy + 0.44f;
	oz = wz + (ojo_turno ? 0.95f : -0.95f);
	ojo_turno = !ojo_turno;

	//Tiempo que tarda en llegar: el perro viene hacia la bola, por eso se suman las velocidades
	float t = (ox - perro_x) / (VEL_PROY_BRUJA + velocidad);
	float tx = perro_x + velocidad * t;     //donde va a estar el perro
	float ty = 0.7f;                        //altura del cuerpo del perro
	float tz = perro_z;

	agregar_proyectil(0, ox, oy, oz, (tx - ox) / t, (ty - oy) / t, (tz - oz) / t);
}

//El perro lanza una pelota hacia la brujita
void lanzar_pelota(void)
{
	float wx, wy, wz;

	if (municion <= 0) return;
	municion--;

	posicion_brujita(&wx, &wy, &wz);

	float sx = perro_x + 1.4f;
	float sy = perro_y + 0.9f;
	float sz = perro_z;
	float frente = wx - 1.1f;                          //el rostro mira hacia el perro
	float t = (frente - sx) / (VEL_PELOTA - velocidad); //la brujita se aleja con el perro
	float tx = frente + velocidad * t;

	agregar_proyectil(1, sx, sy, sz, (tx - sx) / t, (wy - sy) / t, (wz - sz) / t);
}

//Mueve los proyectiles, revisa choques y quita los que ya no sirven
void actualizar_combate(void)
{
	float wx, wy, wz;
	//p apunta al apuntador que lleva al nodo actual: asi se puede borrar un nodo sin guardar el anterior
	NodoProyectil **p = &proyectiles;

	posicion_brujita(&wx, &wy, &wz);

	//La brujita dispara cada cierto tiempo (si no esta aturdida)
	if (aturdida > 0)
		aturdida--;
	else if (perro_x > 6.0f)
	{
		cuenta_disparo--;
		if (cuenta_disparo <= 0)
		{
			disparar_bruja();
			cuenta_disparo = BRUJA_INTERVALO;
		}
	}
	if (sacudida > 0) sacudida--;

	//Se recorre la lista; si un nodo se quita, p no avanza porque *p ya apunta al siguiente
	while (*p != NULL)
	{
		NodoProyectil *n = *p;
		int quitar = 0;

		//Movimiento en linea recta: cada eje avanza velocidad * DT
		n->x += n->vx * DT;
		n->y += n->vy * DT;
		n->z += n->vz * DT;

		if (n->dueno == 0)
		{
			//Bola de la brujita contra el perro (el perro de pie mide como 1.3 de alto)
			float dx = fabsf(n->x - perro_x);
			float dy = fabsf(n->y - (perro_y + 0.65f));
			float dz = fabsf(n->z - perro_z);

			if (dx < 1.0f && dy < 0.5f && dz < 0.5f && invulnerable == 0)
			{
				golpear_perro();
				quitar = 1;
			}
			if (n->x < perro_x - 6.0f || n->y < 0.0f)
				quitar = 1;
		}
		else
		{
			//Pelota del perro contra la brujita
			float dx = fabsf(n->x - (wx - 1.1f));
			float dy = fabsf(n->y - wy);
			float dz = fabsf(n->z - wz);

			//Choque por distancia en cada eje (caja de colision); aturdida == 0 evita contar golpes mientras esta aturdida
			if (dx < 1.2f && dy < 2.2f && dz < 2.0f && aturdida == 0)
			{
				golpes_bruja++;
				sacudida = 20;
				expr_reaccion = 3;       //se pone triste un momento
				expr_temporal = 30;
				if (golpes_bruja >= GOLPES_PARA_ATURDIR)
				{
					aturdida = ATURDIDA_CUADROS;
					golpes_bruja = 0;
					puntos += 100;
				}
				quitar = 1;
			}
			if (n->x > perro_x + 40.0f || n->y < 0.0f)
				quitar = 1;
		}

		//Se saca el nodo de la lista (igual que borrar de una lista enlazada)
		if (quitar)
		{
			*p = n->sig;
			free(n);
		}
		else
			p = &n->sig;
	}
}

//Dibuja las bolas de la brujita (verdes, brillan) y las pelotas del perro (rojas)
void dibujar_proyectiles(void)
{
	NodoProyectil *n;

	for (n = proyectiles; n != NULL; n = n->sig)
	{
		glPushMatrix();
			glTranslatef(n->x, n->y, n->z);

			if (n->dueno == 0)
			{
				glDisable(GL_LIGHTING);
				glColor3f(0.75f, 1.0f, 0.15f);
				glutSolidSphere(0.22, 12, 12);
				glColor3f(0.35f, 0.75f, 0.10f);
				glutSolidSphere(0.34, 12, 12);
				glEnable(GL_LIGHTING);
			}
			else
			{
				glRotatef(ang_premio * 4.0f, 0.0f, 1.0f, 0.0f);
				poner_material(0.90f, 0.15f, 0.15f, 0.60f, 40.0f);
				glutSolidSphere(0.2, 12, 12);
				poner_material(1.00f, 1.00f, 1.00f, 0.30f, 20.0f);
				caja(0.42f, 0.04f, 0.04f);
			}
		glPopMatrix();
	}
}

//Colisiones
//Revisa si el perro choca con un obstaculo o recoge un premio
void revisar_colisiones(void)
{
	NodoObjeto *n;

	//Obstaculos: hay choque si estan cerca en x y z y el perro no esta arriba
	for (n = obstaculos; n != NULL; n = n->sig)
	{
		float dx = fabsf(n->x - perro_x);
		float dz = fabsf(n->z - perro_z);

		if (dx < 1.1f && dz < 0.6f && perro_y < 0.7f && invulnerable == 0)
		{
			golpear_perro();
		}
	}

	//Premios: se recogen si estan cerca del cuerpo del perro
	for (n = premios; n != NULL; n = n->sig)
	{
		if (!n->activo) continue;

		float dx = fabsf(n->x - perro_x);
		float dy = fabsf(n->y - (perro_y + 0.7f));
		float dz = fabsf(n->z - perro_z);

		if (dx < 1.0f && dy < 1.1f && dz < 0.7f)
		{
			n->activo = 0;
			puntos += PUNTOS_PELOTA;
			expr_reaccion = 3;       //la brujita se pone triste
			expr_temporal = 45;
			if (municion < MAX_MUNICION) municion++;
		}
	}
}


//Indicadores en pantalla proyeccion ortogonal, como glOrtho de clase

//Dibuja un cuadrado de color en coordenadas de pantalla (pixeles)
void cuadro(float x, float y, float ancho, float alto)
{
	glBegin(GL_QUADS);
		glVertex2f(x, y);
		glVertex2f(x + ancho, y);
		glVertex2f(x + ancho, y + alto);
		glVertex2f(x, y + alto);
	glEnd();
}

//Escribe un texto con letras de mapa de bits, empezando en (x, y) de pantalla
void escribir(float x, float y, void *fuente, char *texto)
{
	glRasterPos2f(x, y);
	for (int i = 0; texto[i] != '\0'; i++)
		glutBitmapCharacter(fuente, texto[i]);
}

//Escribe un texto centrado en la ventana
void escribir_centrado(float y, void *fuente, char *texto)
{
	float ancho = (float)glutBitmapLength(fuente, (unsigned char *)texto);

	escribir(ancho_ventana / 2.0f - ancho / 2.0f, y, fuente, texto);
}

//Panel oscuro con borde para los menus
void panel(float ancho, float alto, float cy)
{
	float x = ancho_ventana / 2.0f - ancho / 2.0f;
	float y = cy - alto / 2.0f;

	glColor3f(0.95f, 0.75f, 0.10f);
	cuadro(x - 4.0f, y - 4.0f, ancho + 8.0f, alto + 8.0f);
	glColor3f(0.10f, 0.06f, 0.18f);
	cuadro(x, y, ancho, alto);
}

//Indicadores (vidas, avance, puntos) y los menus segun el estado
void dibujar_indicadores(void)
{
	char texto[60];
	int e = estado_juego();
	int cine = en_cinematica();
	float cy = alto_ventana / 2.0f;

	//Para dibujar en 2D se apagan la luz y el z-buffer y se cambia a una proyeccion ortogonal en pixeles
	//(el origen (0, 0) queda abajo a la izquierda de la ventana)
	glDisable(GL_LIGHTING);
	glDisable(GL_DEPTH_TEST);

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0.0, ancho_ventana, 0.0, alto_ventana, -1.0, 1.0);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	//La pausa y las pantallas finales van mas arriba para dejar ver al perro
	if (e != ESTADO_MENU)
		cy = alto_ventana * 0.65f;

	if (cine)
		dibujar_overlay_cine();

	//Indicadores de la partida: no se muestran en el menu ni en la cinematica
	if (e != ESTADO_MENU && !cine)
	{
		//Vidas: un cuadro rojo por vida (gris si ya se perdio)
		for (int i = 0; i < VIDAS_INICIO; i++)
		{
			float x = 20.0f + i * 44.0f;
			float y = alto_ventana - 52.0f;

			glColor3f(0.0f, 0.0f, 0.0f);
			cuadro(x - 3.0f, y - 3.0f, 36.0f, 36.0f);
			if (i < vidas)
				glColor3f(0.90f, 0.10f, 0.20f);
			else
				glColor3f(0.35f, 0.35f, 0.35f);
			cuadro(x, y, 30.0f, 30.0f);
		}

		//Barra de avance hacia la meta
		float avance = perro_x / META;
		if (avance > 1.0f) avance = 1.0f;
		glColor3f(0.0f, 0.0f, 0.0f);
		cuadro(17.0f, alto_ventana - 82.0f, 306.0f, 16.0f);
		glColor3f(0.25f, 0.25f, 0.25f);
		cuadro(20.0f, alto_ventana - 80.0f, 300.0f, 12.0f);
		glColor3f(0.95f, 0.75f, 0.10f);
		cuadro(20.0f, alto_ventana - 80.0f, 300.0f * avance, 12.0f);

		//Puntos
		sprintf(texto, "Puntos: %d", puntos);
		glColor3f(1.0f, 1.0f, 1.0f);
		escribir(20.0f, alto_ventana - 110.0f, GLUT_BITMAP_HELVETICA_18, texto);

		//Pelotas guardadas y aciertos a la brujita
		sprintf(texto, "Pelotas: %d  (F: lanzar)", municion);
		escribir(20.0f, alto_ventana - 135.0f, GLUT_BITMAP_HELVETICA_18, texto);
		if (aturdida > 0)
			sprintf(texto, "Brujita aturdida!");
		else
			sprintf(texto, "Aciertos a la brujita: %d / %d", golpes_bruja, GOLPES_PARA_ATURDIR);
		escribir(20.0f, alto_ventana - 160.0f, GLUT_BITMAP_HELVETICA_18, texto);
	}

	//Se dibuja el panel que corresponde al estado: menu, pausa o pantalla de fin
	if (e == ESTADO_MENU)
	{
		panel(600.0f, 340.0f, cy);
		glColor3f(0.95f, 0.75f, 0.10f);
		escribir_centrado(cy + 120.0f, GLUT_BITMAP_TIMES_ROMAN_24, "EL PERRO SALCHICHA");
		escribir_centrado(cy + 85.0f, GLUT_BITMAP_TIMES_ROMAN_24, "Y LA BRUJITA");
		glColor3f(1.0f, 1.0f, 1.0f);
		escribir_centrado(cy + 40.0f, GLUT_BITMAP_HELVETICA_18, "Corre, brinca las cajas y las piedras");
		escribir_centrado(cy + 15.0f, GLUT_BITMAP_HELVETICA_18, "y recoge las pelotas. Tienes 3 vidas.");
		escribir_centrado(cy - 25.0f, GLUT_BITMAP_HELVETICA_12, "Flechas o A / D: cambiar de carril");
		escribir_centrado(cy - 45.0f, GLUT_BITMAP_HELVETICA_12, "Espacio o flecha arriba: saltar");
		escribir_centrado(cy - 65.0f, GLUT_BITMAP_HELVETICA_12, "F: lanzar una pelota a la brujita (3 aciertos la aturden)");
		escribir_centrado(cy - 85.0f, GLUT_BITMAP_HELVETICA_12, "P: pausa   R: reiniciar   ESC: salir");
		glColor3f(0.40f, 0.90f, 0.40f);
		escribir_centrado(cy - 118.0f, GLUT_BITMAP_HELVETICA_18, "C: iniciar cinematica e historia");
		escribir_centrado(cy - 145.0f, GLUT_BITMAP_HELVETICA_18, "ENTER: jugar partida directa");
	}
	else if (e == ESTADO_PAUSA)
	{
		panel(360.0f, 180.0f, cy);
		glColor3f(0.95f, 0.75f, 0.10f);
		escribir_centrado(cy + 40.0f, GLUT_BITMAP_TIMES_ROMAN_24, "PAUSA");
		glColor3f(1.0f, 1.0f, 1.0f);
		escribir_centrado(cy, GLUT_BITMAP_HELVETICA_18, "P: continuar");
		escribir_centrado(cy - 25.0f, GLUT_BITMAP_HELVETICA_18, "R: reiniciar");
		escribir_centrado(cy - 50.0f, GLUT_BITMAP_HELVETICA_18, "ESC: menu");
	}
	else if (e == ESTADO_GANO || e == ESTADO_PERDIO)
	{
		panel(460.0f, 220.0f, cy);
		if (e == ESTADO_GANO)
		{
			glColor3f(0.40f, 0.90f, 0.40f);
			escribir_centrado(cy + 60.0f, GLUT_BITMAP_TIMES_ROMAN_24, "GANASTE! LLEGASTE A LA META");
		}
		else
		{
			glColor3f(0.95f, 0.25f, 0.30f);
			escribir_centrado(cy + 60.0f, GLUT_BITMAP_TIMES_ROMAN_24, "PERDISTE, LA BRUJITA GANO");
		}
		glColor3f(1.0f, 1.0f, 1.0f);
		sprintf(texto, "Puntos: %d", puntos);
		escribir_centrado(cy + 15.0f, GLUT_BITMAP_HELVETICA_18, texto);
		escribir_centrado(cy - 25.0f, GLUT_BITMAP_HELVETICA_18, "ENTER o R: jugar otra vez");
		escribir_centrado(cy - 50.0f, GLUT_BITMAP_HELVETICA_18, "ESC: menu");
	}

	//Se restauran las dos matrices y se vuelven a activar la luz y el z-buffer para el 3D del siguiente cuadro
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_LIGHTING);
}

//La brujita

//Elige la expresion segun el estado del juego y la cambia solo si es distinta
void actualizar_expresion(void)
{
	int e = estado_juego();
	int deseada = 2;                    //jugando: enojada

	if (en_cinematica())
		return;                         //en la cinematica el rostro se interpola aparte

	if (e == ESTADO_MENU || e == ESTADO_PAUSA)
		deseada = 0;                    //serio
	else if (e == ESTADO_GANO)
		deseada = 3;                    //el perro gano: triste
	else if (e == ESTADO_PERDIO)
		deseada = 1;                    //el perro perdio: feliz
	else if (aturdida > 0)
		deseada = 3;                    //aturdida: triste
	else if (expr_temporal > 0)
		deseada = expr_reaccion;        //reaccion a un golpe o a una pelota

	if (expr_temporal > 0)
		expr_temporal--;

	if (deseada != expr_actual)
	{
		aplicar_expresion(deseada);     //de rostro.h (cambia los nodos del grafo)
		glutSetWindowTitle(TITULO);     //aplicar_expresion cambia el titulo, se regresa
		expr_actual = deseada;
	}
}

//Dibuja el rostro flotando adelante del perro, mirando hacia el
void dibujar_brujita(void)
{
	GLfloat mat_esp[] = {0.3f, 0.3f, 0.3f, 1.0f};
	GLfloat mat_bri[] = {30.0f};
	float wx, wy, wz;
	float inclina = 0.0f;                         //se tambalea al ser golpeada

	if (en_cinematica() && !cin_bruja_visible)
		return;

	posicion_brujita(&wx, &wy, &wz);

	if (aturdida > 0)
		inclina = 25.0f * sinf(aturdida * 0.25f);
	else if (sacudida > 0)
		inclina = 8.0f * sinf(sacudida * 1.2f);

	//Luz solo para el rostro, en frente de el (como la luz de yo_cara8.c)
	GLfloat luz2_pos[] = {wx - 7.0f, wy + 3.0f, wz, 1.0f};
	glLightfv(GL_LIGHT2, GL_POSITION, luz2_pos);
	glEnable(GL_LIGHT2);

	//El rostro usa glColor como color del material (como en yo_cara8.c)
	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	glEnable(GL_COLOR_MATERIAL);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_esp);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_bri);

	glPushMatrix();
		glTranslatef(wx, wy, wz);
		glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);      //el frente del rostro (+z) mira hacia -x
		glRotatef(inclina, 0.0f, 0.0f, 1.0f);
		glScalef(BRUJA_ESCALA, BRUJA_ESCALA, BRUJA_ESCALA);
		dibujar_rostro();                         //de rostro.h
	glPopMatrix();

	glDisable(GL_COLOR_MATERIAL);
	glDisable(GL_LIGHT2);
}

//Dibuja un cuadro: limpia los buffers, pone la camara y las luces, dibuja la escena 3D
//y encima los indicadores 2D. Con doble buffer se dibuja atras y glutSwapBuffers lo muestra
void display(void)
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	//Camara en tercera persona: atras y a un lado del perro
	if (en_cinematica() && escena != NULL)
		camara_cinematica();                                //camara de la cinematica
	else
		gluLookAt(perro_x - 4.2, 2.7, 6.2 + perro_z * 0.4,    //ojo
				  perro_x + 3.0, 0.8, perro_z * 0.4,          //hacia donde mira
				  0.0, 1.0, 0.0);                             //arriba

	//Luces: se ponen despues de la camara para que queden fijas en la escena
	GLfloat luz0_pos[] = {-0.4f, 1.0f, 0.5f, 0.0f};         //w = 0: direccional
	GLfloat luz1_pos[] = {perro_x, 7.0f, perro_z, 1.0f};     //w = 1: puntual
	GLfloat luz1_dir[] = {0.0f, -1.0f, 0.0f};               //el spot apunta hacia abajo
	glLightfv(GL_LIGHT0, GL_POSITION, luz0_pos);
	glLightfv(GL_LIGHT1, GL_POSITION, luz1_pos);
	glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, luz1_dir);

	//Escena 3D (el z-buffer se encarga de ocultar lo que queda detras)
	dibujar_escenario();
	if (en_cinematica())
		dibujar_extras_cine();                              //pelota y brillo de los ojos
	else
	{
		dibujar_meta();
		dibujar_obstaculos();
		dibujar_premios();
	}
	dibujar_brujita();
	dibujar_proyectiles();

	//Despues de un golpe el perro parpadea
	if (invulnerable == 0 || (invulnerable / 6) % 2 == 0)
		dibujar_perro();

	dibujar_indicadores();

	glutSwapBuffers();
}

//Se llama al abrir o cambiar el tamano de la ventana: ajusta el viewport y la proyeccion en perspectiva
void reshape(int width, int height)
{
	if (height == 0) height = 1;
	glViewport(0, 0, width, height);
	ancho_ventana = width;
	alto_ventana = height;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	//El ancho de la ventana de vista depende del aspecto para no deformar la imagen;
	//glFrustum(izq, der, abajo, arriba, cerca, lejos)
	float aspect = (float)width / (float)height;
	glFrustum(-0.5 * aspect, 0.5 * aspect, -0.5, 0.5, 1.0, 150.0);

	glMatrixMode(GL_MODELVIEW);
}

//Regresa el perro al inicio
void reiniciar(void)
{
	perro_x = 0.0f;
	perro_y = 0.0f;
	perro_z = 0.0f;
	perro_vy = 0.0f;
	perro_yaw = 0.0f;
	carril = 0;
	en_suelo = 1;

	vidas = VIDAS_INICIO;
	puntos = 0;
	invulnerable = 0;
	expr_temporal = 0;

	municion = 1;
	golpes_bruja = 0;
	aturdida = 0;
	sacudida = 0;
	cuenta_disparo = BRUJA_INTERVALO;
	ojo_turno = 0;
	liberar_proyectiles();

	construir_nivel();
}

//Empieza una partida nueva: deja solo el menu en la pila y mete JUGANDO
void reiniciar_juego(void)
{
	while (estado_juego() != ESTADO_MENU)
		desapilar_estado();
	reiniciar();
	apilar_estado(ESTADO_JUGANDO);
}

//Regresa al menu
void ir_al_menu(void)
{
	liberar_cinematica();
	while (estado_juego() != ESTADO_MENU)
		desapilar_estado();
	reiniciar();
}

//Cambia de carril: dir = -1 (izquierda) o 1 (derecha)
void cambiar_carril(int dir)
{
	carril += dir;
	if (carril > 1) carril = 1;
	if (carril < -1) carril = -1;
}

//El salto solo empieza si el perro esta en el suelo (no hay doble salto)
void saltar(void)
{
	if (en_suelo)
	{
		perro_vy = VEL_SALTO;
		en_suelo = 0;
	}
}

//Actualiza al perro un cuadro (60 veces por segundo)
void actualizar_perro(void)
{
	//Avanza por la pista
	perro_x += velocidad * DT;

	//Se acerca poco a poco al carril elegido
	float destino = carril * ANCHO_CARRIL;
	perro_z += (destino - perro_z) * 0.2f;
	//perro_yaw: el perro se voltea un poco mientras cambia de carril
	perro_yaw = (perro_z - destino) * 18.0f;

	//Salto con gravedad
	if (!en_suelo)
	{
		perro_vy += GRAVEDAD * DT;
		perro_y += perro_vy * DT;
		if (perro_y <= 0.0f)
		{
			perro_y = 0.0f;
			perro_vy = 0.0f;
			en_suelo = 1;
		}
	}

	//Animacion de las patas: suben y bajan entre -35 y 35 grados
	if (en_suelo)
	{
		ang_pata += 5.0f * dir_pata;
		if (ang_pata > 35.0f)
		{
			ang_pata = 35.0f;
			dir_pata = -1.0f;
		}
		if (ang_pata < -35.0f)
		{
			ang_pata = -35.0f;
			dir_pata = 1.0f;
		}
		ang_oreja = 10.0f + ang_pata * 0.4f;
	}

	//La cola se menea siempre
	ang_cola += 8.0f * dir_cola;
	if (ang_cola > 25.0f)
	{
		ang_cola = 25.0f;
		dir_cola = -1.0f;
	}
	if (ang_cola < -25.0f)
	{
		ang_cola = -25.0f;
		dir_cola = 1.0f;
	}
}

//Cinematica: cola de escenas, camara con keyframes y arbol de dialogo

static NodoEscena *cola_frente = NULL;      //la cola de escenas: se saca por el frente
static NodoEscena *cola_final = NULL;       //y se agrega por el final
static NodoDialogo *raiz_dialogo = NULL;    //arbol de dialogo
static NodoDialogo *dial_actual = NULL;     //linea que se esta mostrando
static int dial_t = 0;                      //cuadros que faltan de esa linea
static int dial_eleccion = 0;               //0 = ladrar, 1 = huir
static float cin_t = 0.0f;                  //segundos de la escena actual
static float cin_total = 0.0f;              //segundos de toda la cinematica
static float cin_duracion = 0.0f;           //duracion total
static int cin_disparo = 0;                 //ya disparo la brujita en la escena 5
static float cin_pelota_x = 0.0f;           //pelota que recoge el perro en la escena 2
static int cin_pelota_visible = 0;

//Interpolacion lineal y suavizada (arranca y frena despacio)
float lerp(float a, float b, float k)
{
	return a + (b - a) * k;
}

//Version suavizada: k se limita entre 0 y 1 y se curva con k*k*(3 - 2k) (smoothstep)
float suave(float k)
{
	if (k < 0.0f) k = 0.0f;
	if (k > 1.0f) k = 1.0f;
	return k * k * (3.0f - 2.0f * k);
}

//---- Cola de escenas ----

//Crea una escena con valores por defecto (calloc deja todos los campos en cero)
NodoEscena *nueva_escena(int id, float dur)
{
	NodoEscena *e = (NodoEscena *)calloc(1, sizeof(NodoEscena));

	e->id = id;
	e->dur = dur;
	e->visible = 1;
	e->bd_ini = BRUJA_DIST;
	e->bd_fin = BRUJA_DIST;
	e->by_ini = BRUJA_Y;
	e->by_fin = BRUJA_Y;
	return e;
}

//Llena un keyframe de camara: (x, y, z) es el ojo y (cx, cy, cz) hacia donde mira
void poner_camara(Camara *c, float x, float y, float z, float cx, float cy, float cz)
{
	c->x = x;
	c->y = y;
	c->z = z;
	c->cx = cx;
	c->cy = cy;
	c->cz = cz;
}

//Mete una escena al final de la cola
void encolar_escena(NodoEscena *e)
{
	e->sig = NULL;
	if (cola_final == NULL)
	{
		cola_frente = e;
		cola_final = e;
	}
	else
	{
		cola_final->sig = e;
		cola_final = e;
	}
	cin_duracion += e->dur;
}

//Saca la escena del frente de la cola (NULL si ya no hay)
NodoEscena *desencolar_escena(void)
{
	NodoEscena *e = cola_frente;

	if (e != NULL)
	{
		cola_frente = e->sig;
		if (cola_frente == NULL)
			cola_final = NULL;
		e->sig = NULL;
	}
	return e;
}

//---- Arbol de dialogo ----

//Crea un nodo del arbol de dialogo con malloc (izq y der son los hijos, NULL si no hay)
NodoDialogo *crear_dialogo(char *texto, int quien, float dur, int decision, NodoDialogo *izq, NodoDialogo *der)
{
	NodoDialogo *n = (NodoDialogo *)malloc(sizeof(NodoDialogo));

	n->texto = texto;
	n->quien = quien;
	n->dur = dur;
	n->decision = decision;
	n->izq = izq;
	n->der = der;
	return n;
}

//Libera el arbol (primero los hijos y al final el nodo)
void liberar_arbol(NodoDialogo *n)
{
	if (n == NULL) return;
	liberar_arbol(n->izq);
	liberar_arbol(n->der);
	free(n);
}

//El jugador (o el tiempo) elige la respuesta del perro en el nodo de decision
void elegir_dialogo(int eleccion)
{
	if (dial_actual != NULL && dial_actual->decision)
	{
		dial_eleccion = eleccion;
		dial_t = 1;                  //pasa enseguida a la siguiente linea
	}
}

//---- Construccion de la cinematica ----

//Arma la cola con las 6 escenas y el arbol de dialogo (se llama al iniciar la cinematica)
void construir_cinematica(void)
{
	NodoEscena *e;
	NodoDialogo *ladra, *huye;

	cin_duracion = 0.0f;

	//Escena 1: la camara da una vuelta (orbita) alrededor del perro y baja
	//(para las orbitas la camara es: x = radio, y = altura, z = angulo en grados)
	e = nueva_escena(1, 18.0f);
	e->orbital = 1;
	poner_camara(&e->ini, 15.0f, 10.0f, 200.0f, 0.0f, 0.8f, 0.0f);
	poner_camara(&e->fin, 6.5f, 2.2f, 330.0f, 1.5f, 0.8f, 0.0f);
	e->vel_perro = 2.5f;
	e->visible = 0;
	e->linea1 = "Una noche tranquila de luna llena en el parque...";
	e->linea2 = "Un perrito salchicha pasea sin preocupaciones.";
	encolar_escena(e);

	//Escena 2: toma de seguimiento lateral, el perro recoge su pelota
	e = nueva_escena(2, 16.0f);
	poner_camara(&e->ini, -3.0f, 1.3f, 6.0f, 0.5f, 0.7f, 0.0f);
	poner_camara(&e->fin, 0.0f, 1.0f, 5.5f, 1.0f, 0.7f, 0.0f);
	e->vel_perro = 3.5f;
	e->visible = 0;
	e->linea1 = "Le encanta correr y recoger sus pelotas favoritas.";
	e->linea2 = "Es el perro mas feliz de todo el barrio.";
	encolar_escena(e);

	//Escena 3: la brujita baja del cielo y la camara la sigue; su rostro pasa de serio a feliz
	e = nueva_escena(3, 20.0f);
	poner_camara(&e->ini, -4.0f, 2.2f, 5.5f, 40.0f, 22.0f, 0.0f);
	poner_camara(&e->fin, -4.0f, 2.2f, 5.5f, 24.0f, 4.6f, 0.0f);
	e->bd_ini = 40.0f;
	e->bd_fin = 24.0f;
	e->by_ini = 22.0f;
	e->by_fin = BRUJA_Y;
	e->expr_ini = 0;
	e->expr_fin = 1;
	e->linea1 = "Pero alguien lo observaba desde el cielo...";
	e->quien2 = 1;
	e->linea2 = "Jajajaja... Que tenemos aqui?";
	encolar_escena(e);

	//Escena 4: primer plano al rostro de la brujita, habla con el perro (arbol de dialogo)
	e = nueva_escena(4, 30.0f);
	e->ref = 1;
	poner_camara(&e->ini, -6.5f, 4.9f, 1.8f, 0.0f, 4.5f, 0.0f);
	poner_camara(&e->fin, -4.9f, 4.7f, -0.3f, 0.0f, 4.45f, 0.0f);
	e->expr_ini = 1;
	e->expr_fin = 2;
	encolar_escena(e);

	//Escena 5: extremo primer plano a los ojos, brillan y dispara
	e = nueva_escena(5, 14.0f);
	e->ref = 1;
	poner_camara(&e->ini, -5.2f, 5.0f, 0.0f, 0.0f, 4.9f, 0.0f);
	poner_camara(&e->fin, -3.2f, 4.95f, 0.0f, 0.0f, 4.9f, 0.0f);
	e->expr_ini = 2;
	e->expr_fin = 2;
	e->quien1 = 1;
	e->linea1 = "Mis ojos nunca fallan. Ahora veras!";
	e->linea2 = "El perrito no espero a ver mas.";
	encolar_escena(e);

	//Escena 6: camara en tercera persona (igual que en el juego) y el perro sale corriendo
	e = nueva_escena(6, 18.0f);
	poner_camara(&e->ini, -4.2f, 2.7f, 6.2f, 3.0f, 0.8f, 0.0f);
	poner_camara(&e->fin, -4.2f, 2.7f, 6.2f, 3.0f, 0.8f, 0.0f);
	e->vel_perro = 7.0f;
	e->expr_ini = 2;
	e->expr_fin = 2;
	e->linea1 = "Y asi comenzo la carrera por su vida...";
	e->linea2 = "Esquiva los obstaculos, junta pelotas y llega a la meta!";
	encolar_escena(e);

	//Arbol de dialogo de la escena 4. El nodo 3 es una decision: izq = ladrar, der = huir
	ladra = crear_dialogo("GUAU GUAU GUAU!", 2, 4.0f, 0,
				crear_dialogo("Que valiente... pero no te servira de nada!", 1, 6.0f, 0, NULL, NULL), NULL);
	huye = crear_dialogo("(El perrito retrocede temblando...)", 2, 4.0f, 0,
				crear_dialogo("Corre, corre... mis ojos te encontraran!", 1, 6.0f, 0, NULL, NULL), NULL);
	raiz_dialogo = crear_dialogo("Vaya, vaya... un perrito salchicha en mi parque.", 1, 6.0f, 0,
				crear_dialogo("Llevo siglos buscando uno para mi caldero.", 1, 6.0f, 0,
					crear_dialogo("[1] Ladrar          [2] Huir", 2, 8.0f, 1, ladra, huye),
					NULL),
				NULL);
}

//Libera la cola, la escena actual y el arbol
void liberar_cinematica(void)
{
	NodoEscena *e;

	while ((e = desencolar_escena()) != NULL)
		free(e);
	if (escena != NULL)
		free(escena);
	escena = NULL;

	liberar_arbol(raiz_dialogo);
	raiz_dialogo = NULL;
	dial_actual = NULL;
	cin_pelota_visible = 0;
	expr_actual = -1;           //para que el juego vuelva a poner la expresion que toca
}

//Saca la siguiente escena de la cola y la prepara
void iniciar_escena(void)
{
	if (escena != NULL)
		free(escena);
	escena = desencolar_escena();
	cin_t = 0.0f;
	cin_disparo = 0;

	if (escena == NULL) return;

	if (escena->id == 2)
	{
		cin_pelota_x = perro_x + 9.0f;      //la pelota queda adelante del perro
		cin_pelota_visible = 1;
	}
	if (escena->id == 4)
	{
		dial_actual = raiz_dialogo;
		dial_t = (int)(dial_actual->dur * 60.0f);
		dial_eleccion = 0;
	}
}

//Empieza (o reinicia) la cinematica desde el menu
void iniciar_cinematica(void)
{
	liberar_cinematica();
	while (estado_juego() != ESTADO_MENU)
		desapilar_estado();
	reiniciar();
	perro_x = 40.0f;                //lejos de los obstaculos del juego
	apilar_estado(ESTADO_CINEMATICA);

	construir_cinematica();
	cin_total = 0.0f;
	iniciar_escena();
}

//Termina la cinematica y empieza la partida
void terminar_cinematica(void)
{
	liberar_cinematica();
	reiniciar_juego();
}

//Mezcla dos expresiones del rostro: k = 0 es la expresion a y k = 1 la b.
//Mueve los vertices del grafo (igual que aplicar_expresion de rostro.h pero con interpolacion)
void mezclar_expresion(int a, int b, float k)
{
	for (int i = 0; i < TOTAL_NODOS; i++)
	{
		grafo[i].x = rostro[i][0] + lerp(cambioX[a][i], cambioX[b][i], k);
		grafo[i].y = rostro[i][1] + lerp(cambioY[a][i], cambioY[b][i], k);
	}
}

//Un cuadro de la cinematica se llama 60 veces por segundo desde el timer
void actualizar_cinematica(void)
{
	//Se guarda la velocidad del juego porque la cinematica usa la de cada escena
	float vel_guardada = velocidad;
	float k;
	NodoProyectil *p;

	if (escena == NULL)
	{
		terminar_cinematica();
		return;
	}

	cin_t += DT;
	cin_total += DT;
	//k va de 0 a 1 durante la escena; suave() lo curva para que arranque y frene despacio
	k = suave(cin_t / escena->dur);

	//El perro camina o corre segun la escena (se reutiliza actualizar_perro)
	velocidad = escena->vel_perro;
	actualizar_perro();
	velocidad = vel_guardada;
	if (escena->vel_perro == 0.0f)
	{
		ang_pata = 0.0f;
		ang_oreja = 10.0f;
	}

	//La brujita: posicion y expresion interpoladas
	cin_bruja_visible = escena->visible;
	cin_bruja_dist = lerp(escena->bd_ini, escena->bd_fin, k);
	cin_bruja_y = lerp(escena->by_ini, escena->by_fin, k);
	mezclar_expresion(escena->expr_ini, escena->expr_fin, k);

	//La pelota desaparece cuando el perro la recoge
	if (cin_pelota_visible && perro_x + 1.2f >= cin_pelota_x)
		cin_pelota_visible = 0;

	//Escena 5: dispara a mitad de la escena
	if (escena->id == 5 && !cin_disparo && cin_t > escena->dur * 0.55f)
	{
		disparar_bruja();
		cin_disparo = 1;
	}

	//Los proyectiles solo vuelan (en la cinematica no hacen dano)
	for (p = proyectiles; p != NULL; p = p->sig)
	{
		p->x += p->vx * DT;
		p->y += p->vy * DT;
		p->z += p->vz * DT;
	}

	//Arbol de dialogo: al terminar una linea pasa al hijo izquierdo o, si es decision, al elegido
	if (dial_actual != NULL)
	{
		dial_t--;
		if (dial_t <= 0)
		{
			if (dial_actual->decision && dial_eleccion == 1)
				dial_actual = dial_actual->der;
			else
				dial_actual = dial_actual->izq;

			if (dial_actual != NULL)
				dial_t = (int)(dial_actual->dur * 60.0f);
		}
	}

	//Pasa a la siguiente escena (la 4 termina cuando se acaba el dialogo)
	if (cin_t >= escena->dur || (escena->id == 4 && dial_actual == NULL))
		iniciar_escena();
}

//Camara de la cinematica: interpola entre el keyframe inicial y el final de la escena
void camara_cinematica(void)
{
	Camara *a = &escena->ini;
	Camara *b = &escena->fin;
	float k = suave(cin_t / escena->dur);
	float ref = perro_x;                      //las posiciones en x son relativas al perro o a la brujita
	float ex, ey, ez, cx, cy, cz;

	//Si la escena es relativa a la brujita, la referencia se mueve a su posicion
	if (escena->ref == 1)
		ref = perro_x + cin_bruja_dist;

	//Orbital: a->x es el radio, y la altura y z el angulo en grados; con cos y sen se calcula el punto del circulo
	if (escena->orbital)
	{
		float r = lerp(a->x, b->x, k);
		float ang = lerp(a->z, b->z, k) * 0.01745f;

		ex = ref + r * cosf(ang);
		ey = lerp(a->y, b->y, k);
		ez = r * sinf(ang);
	}
	else
	{
		//No orbital: cada coordenada se interpola con lerp entre los dos keyframes
		ex = ref + lerp(a->x, b->x, k);
		ey = lerp(a->y, b->y, k);
		ez = lerp(a->z, b->z, k);
	}
	//El punto al que mira la camara tambien se interpola
	cx = ref + lerp(a->cx, b->cx, k);
	cy = lerp(a->cy, b->cy, k);
	cz = lerp(a->cz, b->cz, k);

	//Cuando habla el perro la camara corta a un primer plano del perro
	if (escena->id == 4 && dial_actual != NULL && dial_actual->quien == 2)
	{
		ex = perro_x + 4.5f;
		ey = 1.2f;
		ez = 3.2f;
		cx = perro_x + 0.5f;
		cy = 0.8f;
		cz = 0.0f;
	}

	//Se coloca la camara: ojo, centro y vector hacia arriba (0, 1, 0)
	gluLookAt(ex, ey, ez, cx, cy, cz, 0.0, 1.0, 0.0);
}

//Cosas que solo se ven en la cinematica: la pelota del perro y el brillo de los ojos
void dibujar_extras_cine(void)
{
	if (cin_pelota_visible)
	{
		glPushMatrix();
			glTranslatef(cin_pelota_x, 0.7f, 0.0f);
			glRotatef(ang_premio, 0.0f, 1.0f, 0.0f);
			poner_material(0.90f, 0.15f, 0.15f, 0.60f, 40.0f);
			glutSolidSphere(0.24, 14, 14);
			poner_material(1.00f, 1.00f, 1.00f, 0.30f, 20.0f);
			caja(0.5f, 0.04f, 0.04f);
		glPopMatrix();
	}

	//Escena 5: los ojos de la brujita brillan
	if (escena != NULL && escena->id == 5)
	{
		float wx, wy, wz;
		float brillo = 0.09f + 0.03f * sinf(cin_t * 10.0f);

		posicion_brujita(&wx, &wy, &wz);
		glDisable(GL_LIGHTING);
		glColor3f(0.75f, 1.0f, 0.15f);
		for (int lado = -1; lado <= 1; lado += 2)
		{
			glPushMatrix();
				glTranslatef(wx - 0.55f, wy + 0.44f, wz + lado * 0.95f);
				glutSolidSphere(brillo, 10, 10);
			glPopMatrix();
		}
		glEnable(GL_LIGHTING);
	}
}

//Barras de cine, subtitulos y barra de avance (se dibuja en proyeccion ortogonal)
void dibujar_overlay_cine(void)
{
	char texto[120];
	char *linea = NULL;
	int quien = 0;

	//Fundido a negro al entrar y al salir de cada escena (0.6 s)
	if (escena != NULL)
	{
		float alfa = 0.0f;

		if (cin_t < 0.6f)
			alfa = 1.0f - cin_t / 0.6f;
		else if (cin_t > escena->dur - 0.6f)
			alfa = 1.0f - (escena->dur - cin_t) / 0.6f;

		if (alfa > 0.0f)
		{
			if (alfa > 1.0f) alfa = 1.0f;
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			glColor4f(0.0f, 0.0f, 0.0f, alfa);
			cuadro(0.0f, 0.0f, ancho_ventana, alto_ventana);
			glDisable(GL_BLEND);
		}
	}

	//Barras negras arriba y abajo
	glColor3f(0.0f, 0.0f, 0.0f);
	cuadro(0.0f, 0.0f, ancho_ventana, 110.0f);
	cuadro(0.0f, alto_ventana - 56.0f, ancho_ventana, 56.0f);

	glColor3f(0.6f, 0.6f, 0.6f);
	escribir(20.0f, alto_ventana - 34.0f, GLUT_BITMAP_HELVETICA_12,
			 "CINEMATICA    P: pausa   R: reiniciar   ENTER: saltar   ESC: menu");

	//Barra de avance de toda la cinematica
	glColor3f(0.25f, 0.25f, 0.25f);
	cuadro(0.0f, 0.0f, ancho_ventana, 6.0f);
	glColor3f(0.95f, 0.75f, 0.10f);
	if (cin_duracion > 0.0f)
		cuadro(0.0f, 0.0f, ancho_ventana * (cin_total / cin_duracion), 6.0f);

	//Subtitulo: en la escena 4 sale del arbol de dialogo, en las demas son dos lineas
	if (escena == NULL) return;

	if (escena->id == 4)
	{
		if (dial_actual != NULL)
		{
			linea = dial_actual->texto;
			quien = dial_actual->quien;
		}
	}
	else if (cin_t < escena->dur * 0.5f)
	{
		linea = (char *)escena->linea1;
		quien = escena->quien1;
	}
	else
	{
		linea = (char *)escena->linea2;
		quien = escena->quien2;
	}

	//Se muestra el subtitulo con un color por personaje: verde la brujita, naranja el perro y blanco el narrador
	if (linea != NULL)
	{
		if (quien == 1)
		{
			glColor3f(0.75f, 1.0f, 0.25f);
			sprintf(texto, "Brujita: %s", linea);
		}
		else if (quien == 2)
		{
			glColor3f(1.0f, 0.70f, 0.30f);
			sprintf(texto, "Perro: %s", linea);
		}
		else
		{
			glColor3f(1.0f, 1.0f, 1.0f);
			sprintf(texto, "%s", linea);
		}
		escribir_centrado(58.0f, GLUT_BITMAP_HELVETICA_18, texto);

		//En la decision se muestra cuanto tiempo queda para elegir
		if (dial_actual != NULL && dial_actual->decision)
		{
			glColor3f(0.8f, 0.8f, 0.8f);
			sprintf(texto, "Elige con 1 o 2 (%d s)", dial_t / 60 + 1);
			escribir_centrado(28.0f, GLUT_BITMAP_HELVETICA_12, texto);
		}
	}
}

//Se ejecuta cada 16 ms
void timer(int valor)
{
	(void)valor;
	//Los premios giran: ang_premio crece 3 grados por cuadro
	ang_premio += 3.0f;
	if (ang_premio >= 360.0f) ang_premio -= 360.0f;

	//Se revisa si debe cambiar la expresion de la brujita
	actualizar_expresion();

	//Segun el estado de la pila se actualiza la partida o la cinematica (en pausa no se actualiza nada)
	if (estado_juego() == ESTADO_JUGANDO)
	{
		actualizar_perro();
		revisar_colisiones();
		actualizar_combate();

		if (invulnerable > 0) invulnerable--;

		//Al llegar a la meta se apila el estado GANO
		if (perro_x >= META)
			apilar_estado(ESTADO_GANO);
	}
	else if (estado_juego() == ESTADO_CINEMATICA)
		actualizar_cinematica();

	//Se pide dibujar otro cuadro y se vuelve a programar el timer (glutTimerFunc solo se ejecuta una vez)
	glutPostRedisplay();
	glutTimerFunc(MS_CUADRO, timer, 0);
}

//Flechas: cambiar de carril y saltar (solo mientras se juega)
void specialKeys(int key, int x, int y)
{
	(void)x; (void)y;
	if (estado_juego() != ESTADO_JUGANDO) return;

	if (key == GLUT_KEY_RIGHT)
		cambiar_carril(1);
	else if (key == GLUT_KEY_LEFT)
		cambiar_carril(-1);
	else if (key == GLUT_KEY_UP)
		saltar();
}

//Teclado normal: lo que hace cada tecla depende del estado actual (e),
//por eso no se puede saltar en el menu ni lanzar pelotas en la pausa
void normalKeys(unsigned char key, int x, int y)
{
	(void)x; (void)y;
	int e = estado_juego();

	switch (key)
	{
		case 27: //escape: en el menu sale, en otro estado regresa al menu
			if (e == ESTADO_MENU)
				exit(0);
			else
				ir_al_menu();
			break;
		case 'q':
		case 'Q':
			exit(0);
			break;
		case 13: //enter: en el menu juega directo, en la cinematica la salta
			if (e == ESTADO_MENU || e == ESTADO_GANO || e == ESTADO_PERDIO)
				reiniciar_juego();
			else if (e == ESTADO_CINEMATICA)
				terminar_cinematica();
			break;
		case 'c':
		case 'C':
			if (e == ESTADO_MENU)
				iniciar_cinematica();
			break;
		case '1':
		case '2':
			if (e == ESTADO_CINEMATICA)
				elegir_dialogo(key == '2');
			break;
		case 'f':
		case 'F':
			if (e == ESTADO_JUGANDO) lanzar_pelota();
			break;
		case 'p':
		case 'P':
			if (e == ESTADO_JUGANDO || e == ESTADO_CINEMATICA)
				apilar_estado(ESTADO_PAUSA);
			else if (e == ESTADO_PAUSA)
				desapilar_estado();
			break;
		case ' ':
		case 'w':
		case 'W':
			if (e == ESTADO_JUGANDO) saltar();
			break;
		case 'a':
		case 'A':
			if (e == ESTADO_JUGANDO) cambiar_carril(-1);
			break;
		case 'd':
		case 'D':
			if (e == ESTADO_JUGANDO) cambiar_carril(1);
			break;
		case 'r':
		case 'R':
			if (en_cinematica())
				iniciar_cinematica();       //reinicia la cinematica
			else if (e != ESTADO_MENU)
				reiniciar_juego();
			break;
	}
}

//Configuracion inicial de OpenGL: luces, texturas, rostro, nivel y estado inicial 
void init(void)
{
	//Colores de las luces: ambiente, difusa y especular
	GLfloat luz0_amb[] = {0.30f, 0.30f, 0.40f, 1.0f};
	GLfloat luz0_dif[] = {0.45f, 0.50f, 0.70f, 1.0f};
	GLfloat luz0_esp[] = {0.30f, 0.30f, 0.40f, 1.0f};

	GLfloat luz1_amb[] = {0.00f, 0.00f, 0.00f, 1.0f};
	GLfloat luz1_dif[] = {1.00f, 0.90f, 0.60f, 1.0f};
	GLfloat luz1_esp[] = {1.00f, 1.00f, 0.80f, 1.0f};

	glClearColor(0.16f, 0.10f, 0.25f, 1.0f);   //cielo morado de atardecer

	//Z-buffer para ocultar lo que esta atras, normales normalizadas (por los escalados) y sombreado suave
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_NORMALIZE);
	glShadeModel(GL_SMOOTH);

	glEnable(GL_LIGHTING);

	//Luz 0: luz de luna global
	glEnable(GL_LIGHT0);
	glLightfv(GL_LIGHT0, GL_AMBIENT, luz0_amb);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, luz0_dif);
	glLightfv(GL_LIGHT0, GL_SPECULAR, luz0_esp);

	//Luz 1: spot que sigue al perro
	glEnable(GL_LIGHT1);
	glLightfv(GL_LIGHT1, GL_AMBIENT, luz1_amb);
	glLightfv(GL_LIGHT1, GL_DIFFUSE, luz1_dif);
	glLightfv(GL_LIGHT1, GL_SPECULAR, luz1_esp);
	glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 30.0f);
	glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 4.0f);

	//Se generan las texturas procedurales (ancho x alto en pixeles)
	cargar_text_piso(128, 128);
	cargar_text_pasto(64, 64);
	cargar_text_pelaje(32, 32);
	cargar_text_oscuro(32, 32);

	//Rostro de la brujita (funciones de rostro.h)
	construir_grafo();
	cargarExpresiones();
	crear_texturas();

	//Luz 2: solo para el rostro (se prende en dibujar_brujita)
	GLfloat luz2_amb[] = {0.30f, 0.30f, 0.30f, 1.0f};
	GLfloat luz2_dif[] = {1.00f, 1.00f, 1.00f, 1.0f};
	GLfloat luz2_esp[] = {0.60f, 0.60f, 0.60f, 1.0f};
	glLightfv(GL_LIGHT2, GL_AMBIENT, luz2_amb);
	glLightfv(GL_LIGHT2, GL_DIFFUSE, luz2_dif);
	glLightfv(GL_LIGHT2, GL_SPECULAR, luz2_esp);

	construir_nivel();
	apilar_estado(ESTADO_MENU);
	actualizar_expresion();
}

//Programa principal: crea la ventana, registra los callbacks y entra al ciclo de eventos
int main(int argc, char **argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(960, 640);
	glutInitWindowPosition(100, 60);
	glutCreateWindow(TITULO);

	init();

	//Callbacks: dibujo, cambio de tamano, teclado normal, teclas especiales y timer
	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutKeyboardFunc(normalKeys);
	glutSpecialFunc(specialKeys);
	glutTimerFunc(MS_CUADRO, timer, 0);

	//El ciclo de eventos de FreeGLUT nunca regresa (el programa termina con exit)
	glutMainLoop();
	return 0;
}