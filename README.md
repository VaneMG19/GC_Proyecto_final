# El perro salchicha y la brujita

Proyecto final de Graficacion por Computadora (C y OpenGL/FreeGLUT).

Un perro salchicha corre por un camino de noche, esquiva obstaculos y recoge premios mientras
una brujita lo persigue y le dispara con los ojos. Tiene 3 vidas y gana si llega a la meta.

## Estado del proyecto

- [x] Etapa 1: escenario base (camara, luces, camino con textura)
- [x] Etapa 2: perro salchicha, correr, carriles y salto
- [ ] Etapa 3: obstaculos, premios y vidas
- [ ] Etapa 4: menu, pausa y HUD
- [ ] Etapa 5: la brujita (rostro 3D con expresiones)
- [ ] Etapa 6: disparos de la brujita
- [ ] Etapa 7: cinematica y dialogos
- [ ] Etapa 8: pulido y pruebas
- [ ] Etapa 9: documentacion y entrega

## Dependencias

- Compilador de C (gcc).
- FreeGLUT y OpenGL.
  - Windows (MinGW): instalar freeglut y poner sus carpetas include y lib en el compilador.
  - Linux: `sudo apt install freeglut3-dev`

## Clonar y compilar

```
git clone <URL-DEL-REPOSITORIO>
cd ProyectoFinalGC/build
```

Linux o MSYS2:

```
make
./juego
```

Windows (MinGW): ejecutar `compilar.bat` y luego `juego.exe`.

## Controles (etapa actual)

| Tecla | Accion |
|-------|--------|
| Flecha izquierda o A | Carril a la izquierda |
| Flecha derecha o D | Carril a la derecha |
| Espacio, flecha arriba o W | Saltar |
| R | Reiniciar al perro |
| ESC o Q | Salir |

## Estructura del repositorio

- `src`: codigo fuente (.c y .h)
- `assets`: texturas, modelos y shaders
- `doc`: documento final en PDF y diagramas
- `build`: scripts de compilacion
- `README.md`: este archivo
