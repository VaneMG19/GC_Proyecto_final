# El perro salchicha y la brujita

Proyecto final individual de Graficacion por Computadora (C y OpenGL/FreeGLUT).

Un perro salchicha corre por un camino de noche, esquiva cajas y piedras y recoge pelotas mientras
una brujita lo persigue y le dispara con los ojos. Tiene 3 vidas y gana si llega a la meta (x = 200).
La brujita es el villano: su rostro es el modelo 3D de las fases 1 y 2 (`yo_cara8.c`, integrado en `src/rostro.h` sin cambios).
El juego incluye una cinematica de unos 2 minutos con camaras dinamicas, subtitulos y un dialogo con decision del jugador.

## Estado del proyecto

- [x] Etapa 1: escenario base (camara, luces, camino con textura)
- [x] Etapa 2: perro salchicha, correr, carriles y salto
- [x] Etapa 3: obstaculos, premios y vidas
- [x] Etapa 4: menu, pausa y HUD
- [x] Etapa 5: la brujita (rostro 3D con expresiones)
- [x] Etapa 6: disparos de la brujita y ataque del perro
- [x] Etapa 7: cinematica y dialogos
- [x] Etapa 8: pulido y pruebas
- [x] Etapa 9: documentacion y entrega

## Dependencias

- Compilador de C (gcc).
- FreeGLUT y OpenGL.
  - Windows (MSYS2 MinGW64): `pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-freeglut make`
  - Linux: `sudo apt install gcc make freeglut3-dev`

## Clonar y compilar

```
git clone https://github.com/VaneMG19/GC_Proyecto_final.git
cd GC_Proyecto_final/build
```

Linux o MSYS2 (terminal MINGW64):

```
make
./juego
```

En Windows con MSYS2 el ejecutable se llama `juego.exe` (`./juego.exe`).

Sin make, directo con gcc:

```
# Windows (MSYS2)
gcc -std=c99 -Wall ../src/juego.c -o juego.exe -lfreeglut -lopengl32 -lglu32 -lm

# Linux
gcc -std=c99 -Wall ../src/juego.c -o juego -lglut -lGLU -lGL -lm
```

Windows con MinGW: ejecutar `compilar.bat` y luego `juego.exe`.

## Controles

| Tecla | Accion |
|-------|--------|
| C | Iniciar la cinematica e historia (menu) |
| ENTER | Partida directa (menu), jugar otra vez (al ganar o perder) o saltar la cinematica |
| 1 / 2 | Elegir la respuesta del perro en el dialogo de la cinematica (ladrar / huir) |
| Flecha izquierda / derecha (o A / D) | Cambiar de carril |
| Flecha arriba, espacio o W | Saltar |
| F | Lanzar una pelota a la brujita |
| P | Pausa / continuar (tambien en la cinematica) |
| R | Reiniciar la partida o la cinematica |
| ESC | Regresar al menu (en el menu, salir) |
| Q | Salir |

## Reglas del juego

- Tres vidas (barra de cuadros rojos arriba a la izquierda). Los obstaculos son cajas y piedras; chocar con uno o recibir un disparo quita una vida y da 1.5 segundos de invulnerabilidad.
- Las pelotas giran y dan 20 puntos cada una. Algunas estan en el aire sobre un obstaculo (hay que brincar).
- La barra amarilla muestra el avance hacia la meta. Llegar a la meta gana (GANASTE); quedarse sin vidas pierde (PERDISTE).
- El HUD muestra vidas, avance, puntos, pelotas guardadas y aciertos a la brujita. El menu, la pausa y las pantallas finales son paneles con texto.

## Combate

- La brujita dispara bolas verdes desde sus ojos cada 1.5 segundos hacia donde estara el perro. Se esquivan cambiando de carril o brincando.
- Cada pelota que el perro recoge se guarda (maximo 9, empieza con 1). Con F la lanza hacia la brujita.
- Con 3 aciertos la brujita se aturde 4 segundos (se tambalea, no dispara y se pone triste) y el perro gana 100 puntos.

## La brujita

Flota adelante del perro, mirandolo, y su expresion cambia con el juego: enojada mientras lo persigue,
feliz cuando el perro recibe un golpe o pierde, triste cuando recoge una pelota o gana, y seria en el menu.
Usa el rostro de `yo_cara8.c` (expresiones 0 Serio, 1 Feliz, 2 Enojado, 3 Triste) sin modificarlo:
relieve en Z, normales unitarias por triangulo y textura por regiones.

## Cinematica

Dura entre 1:40 y 2:00 minutos (6 escenas) y se controla con el temporizador de 16 ms. Cuenta como la brujita aparece y empieza la persecucion:
orbita sobre el perro, seguimiento lateral, la brujita baja del cielo (su rostro se interpola de serio a feliz), primer plano con dialogo,
extremo primer plano a los ojos y camara en tercera persona para empezar a correr. Los subtitulos se dibujan con `glOrtho` y hay un fundido a negro de 0.6 s entre escenas.
En el dialogo el jugador elige con 1 o 2 la respuesta del perro; si no elige, se escoge ladrar.

## Iluminacion y materiales

- LIGHT0: luz direccional global (luna). LIGHT1: spot sobre el perro. LIGHT2: luz solo para el rostro de la brujita.
- Materiales diferentes para el perro, el entorno y el rostro (ambiental, difusa, especular y brillo).

## Estructuras de datos usadas

- Lista enlazada (`NodoObjeto`, `agregar_objeto`, `liberar_lista`): obstaculos y premios de la pista.
- Lista enlazada de proyectiles (`NodoProyectil`, `agregar_proyectil`, `actualizar_combate`): disparos de la brujita y pelotas del perro; los nodos se borran de la lista al chocar o salir de la pista.
- Pila de estados (`apilar_estado`, `desapilar_estado`, `estado_juego`): MENU, CINEMATICA, JUGANDO, PAUSA, GANO y PERDIO.
- Cola de escenas (`NodoEscena`, `encolar_escena`, `desencolar_escena`): cada escena trae duracion, keyframes de camara, subtitulos y expresiones.
- Arbol binario de dialogo (`NodoDialogo`, `crear_dialogo`, `liberar_arbol`): la brujita habla, el perro responde (nodo de decision) y la historia sigue por la rama elegida.
- Jerarquia del perro (arbol de transformaciones con `glPushMatrix` y `glPopMatrix`): cuerpo, cabeza, orejas, cola y patas.
- Lista de adyacencia (grafo): el rostro de la brujita (59 nodos, 102 triangulos) en `rostro.h`.

## Pruebas

El registro de pruebas esta en `doc/PRUEBAS.md` (12,000 cuadros con teclas aleatorias bajo AddressSanitizer y UBSan, sin errores).

## Estructura del repositorio

- `src`: codigo fuente: `juego.c` (el juego) y `rostro.h` (rostro 3D de la brujita, de yo_cara8.c sin cambios)
- `assets`: texturas de referencia (el juego las genera por codigo)
- `doc`: documento final en PDF, registro de pruebas, diagramas de la arquitectura (`diagramas/`) y capturas (`capturas/`)
- `build`: Makefile y compilar.bat
- `README.md`: este archivo
