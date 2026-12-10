# assets

Las texturas del juego se generan por codigo (funciones cargar_text_* en src/juego.c
y crear_texturas en src/rostro.h), por eso el juego no necesita archivos externos.

En `texturas/` estan las imagenes de referencia de las texturas del escenario y del perro,
exportadas desde la memoria de OpenGL con el juego en ejecucion:

- piso.png (128x128), pasto.png (64x64), pelaje.png (32x32), oscuro.png (32x32)
- las versiones `_xN` son las mismas imagenes ampliadas para verlas mejor

