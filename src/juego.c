/*
	EL PERRO SALCHICHA Y LA BRUJITA
	Proyecto final de Graficacion por Computadora (C y OpenGL/GLUT)

	ETAPA 1: Escenario base

	Que hace esta etapa:
		- Doble buffer y Z-buffer.
		- Camara en perspectiva con glFrustum (en reshape) y gluLookAt.
		- Dos luces: una luz de luna global (direccional) y un spot sobre el perro.
		- Camino con textura de losas, pasto, vallas, arboles y luna.
		- Timer de 16 ms (~60 FPS) para que la camara avance sola por la pista.
		- Una tetera hace de perro (en la etapa 2 se cambia por el perro salchicha).

	Controles:
		ESC o Q: Pa' salir del programa.
*/
#include <stdlib.h>
#include <math.h>
#include <GL/glut.h>

//Para el timer: 16 ms entre cuadros son aprox. 60 cuadros por segundo
#define MS_CUADRO 16
#define DT 0.016f

//Texturas
static GLuint tex_piso_id;
static GLuint tex_pasto_id;

//Posicion del perro (por ahora solo avanza en x)
static float perro_x = 0.0f;
static float velocidad = 7.0f;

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

void display(void)
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	//Camara en tercera persona: atras y a un lado del perro
	gluLookAt(perro_x - 4.2, 2.7, 6.2,    //ojo
			  perro_x + 3.0, 0.8, 0.0,    //hacia donde mira
			  0.0, 1.0, 0.0);             //arriba

	//Luces: se ponen despues de la camara para que queden fijas en la escena
	GLfloat luz0_pos[] = {-0.4f, 1.0f, 0.5f, 0.0f};         //w = 0: direccional
	GLfloat luz1_pos[] = {perro_x, 7.0f, 0.0f, 1.0f};       //w = 1: puntual
	GLfloat luz1_dir[] = {0.0f, -1.0f, 0.0f};               //el spot apunta hacia abajo
	glLightfv(GL_LIGHT0, GL_POSITION, luz0_pos);
	glLightfv(GL_LIGHT1, GL_POSITION, luz1_pos);
	glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, luz1_dir);

	dibujar_escenario();

	//Tetera en lugar del perro
	poner_material(0.9f, 0.7f, 0.2f, 0.8f, 60.0f);
	glPushMatrix();
		glTranslatef(perro_x, 0.7f, 0.0f);
		glutSolidTeapot(0.6);
	glPopMatrix();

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

//Se ejecuta cada 16 ms
void timer(int valor)
{
	perro_x += velocidad * DT;

	glutPostRedisplay();
	glutTimerFunc(MS_CUADRO, timer, 0);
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
	glutTimerFunc(MS_CUADRO, timer, 0);

	glutMainLoop();
	return 0;
}
