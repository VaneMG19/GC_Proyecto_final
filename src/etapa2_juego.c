/*
	EL PERRO SALCHICHA Y LA BRUJITA
	Proyecto final de Graficacion por Computadora (C y OpenGL/GLUT)

	ETAPA 2: El perro salchicha

	Que se agrego en esta etapa:
		- Perro salchicha modelado con cubos y esferas, con modelado jerarquico
		  (glPushMatrix / glPopMatrix): cuerpo, cabeza, hocico, orejas, cola y 4 patas.
		- Textura de pelaje en el perro (glTexGen, como la tetera de clase).
		- Animacion de correr con el timer (patas, orejas y cola).
		- 3 carriles (flechas izquierda y derecha) y salto con gravedad (espacio o flecha arriba).
		- La camara sigue al perro.

	Controles:
		Flecha izquierda / derecha (o A / D): Cambiar de carril.
		Espacio o flecha arriba (o W): Saltar.
		R: Reiniciar.
		ESC o Q: Pa' salir del programa.
*/
#include <stdlib.h>
#include <math.h>
#include <GL/glut.h>

//Para el timer: 16 ms entre cuadros son aprox. 60 cuadros por segundo
#define MS_CUADRO 16
#define DT 0.016f

//Fisica del perro
#define ANCHO_CARRIL 1.8f
#define GRAVEDAD -24.0f
#define VEL_SALTO 9.0f

//Texturas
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
static float velocidad = 7.0f;

//Angulos de la animacion de correr
static float ang_pata = 0.0f;
static float dir_pata = 1.0f;
static float ang_cola = 0.0f;
static float dir_cola = 1.0f;
static float ang_oreja = 10.0f;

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
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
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

	glGenTextures(1, &tex_piso_id);
	glBindTexture(GL_TEXTURE_2D, tex_piso_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	free(imagen);
}

//Textura del pasto: dos verdes y algunos puntos claros
void cargar_text_pasto(int width, int height)
{
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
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

	glGenTextures(1, &tex_pasto_id);
	glBindTexture(GL_TEXTURE_2D, tex_pasto_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	free(imagen);
}

//Textura del pelaje: dos cafes parecidos en tablero, como la cara de clase
void cargar_text_pelaje(int width, int height)
{
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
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

	glGenTextures(1, &tex_pelaje_id);
	glBindTexture(GL_TEXTURE_2D, tex_pelaje_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	free(imagen);
}

//Textura del pelo oscuro (orejas, patas, nariz y ojos)
void cargar_text_oscuro(int width, int height)
{
	GLubyte *imagen = (GLubyte *)malloc(width * height * 3 * sizeof(GLubyte));

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			int idx = (i * width + j) * 3;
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

	glGenTextures(1, &tex_oscuro_id);
	glBindTexture(GL_TEXTURE_2D, tex_oscuro_id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
				 GL_RGB, GL_UNSIGNED_BYTE, imagen);

	free(imagen);
}

//Dibuja un rectangulo horizontal con textura (dos triangulos)
//esc dice cada cuantas unidades se repite la textura
void suelo(float xa, float xb, float za, float zb, float esc)
{
	glNormal3f(0.0f, 1.0f, 0.0f);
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
	float x0 = perro_x - 30.0f;
	float x1 = perro_x + 90.0f;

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

	glDisable(GL_TEXTURE_2D);

	//Vallas: un poste cada 3 unidades y dos barras largas
	poner_material(0.55f, 0.36f, 0.18f, 0.05f, 5.0f);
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

	glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
	glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
	glTexGenfv(GL_S, GL_OBJECT_PLANE, plano_s);
	glTexGenfv(GL_T, GL_OBJECT_PLANE, plano_t);
	glEnable(GL_TEXTURE_GEN_S);
	glEnable(GL_TEXTURE_GEN_T);
}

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

void display(void)
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	//Camara en tercera persona: atras y a un lado del perro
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

	dibujar_escenario();

	dibujar_perro();

	glutSwapBuffers();
}

void reshape(int width, int height)
{
	if (height == 0) height = 1;
	glViewport(0, 0, width, height);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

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
}

//Cambia de carril: dir = -1 (izquierda) o 1 (derecha)
void cambiar_carril(int dir)
{
	carril += dir;
	if (carril > 1) carril = 1;
	if (carril < -1) carril = -1;
}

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

//Se ejecuta cada 16 ms
void timer(int valor)
{
	actualizar_perro();

	glutPostRedisplay();
	glutTimerFunc(MS_CUADRO, timer, 0);
}

//Flechas: cambiar de carril y saltar
void specialKeys(int key, int x, int y)
{
	if (key == GLUT_KEY_RIGHT)
		cambiar_carril(1);
	else if (key == GLUT_KEY_LEFT)
		cambiar_carril(-1);
	else if (key == GLUT_KEY_UP)
		saltar();
}

void normalKeys(unsigned char key, int x, int y)
{
	switch (key)
	{
		case 27: //escape
		case 'q':
		case 'Q':
			exit(0);
			break;
		case ' ':
		case 'w':
		case 'W':
			saltar();
			break;
		case 'a':
		case 'A':
			cambiar_carril(-1);
			break;
		case 'd':
		case 'D':
			cambiar_carril(1);
			break;
		case 'r':
		case 'R':
			reiniciar();
			break;
	}
}

void init(void)
{
	GLfloat luz0_amb[] = {0.30f, 0.30f, 0.40f, 1.0f};
	GLfloat luz0_dif[] = {0.45f, 0.50f, 0.70f, 1.0f};
	GLfloat luz0_esp[] = {0.30f, 0.30f, 0.40f, 1.0f};

	GLfloat luz1_amb[] = {0.00f, 0.00f, 0.00f, 1.0f};
	GLfloat luz1_dif[] = {1.00f, 0.90f, 0.60f, 1.0f};
	GLfloat luz1_esp[] = {1.00f, 1.00f, 0.80f, 1.0f};

	glClearColor(0.16f, 0.10f, 0.25f, 1.0f);   //cielo morado de atardecer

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

	cargar_text_piso(128, 128);
	cargar_text_pasto(64, 64);
	cargar_text_pelaje(32, 32);
	cargar_text_oscuro(32, 32);
}

int main(int argc, char **argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(960, 640);
	glutInitWindowPosition(100, 60);
	glutCreateWindow("El perro salchicha y la brujita");

	init();

	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutKeyboardFunc(normalKeys);
	glutSpecialFunc(specialKeys);
	glutTimerFunc(MS_CUADRO, timer, 0);

	glutMainLoop();
	return 0;
}
