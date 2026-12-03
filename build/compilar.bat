@echo off
REM Compilar en Windows con MinGW y freeglut
gcc -std=c99 -Wall ..\src\juego.c -o juego.exe -lfreeglut -lopengl32 -lglu32 -lm
if %errorlevel% neq 0 (
    echo Error al compilar
) else (
    echo Listo: ejecuta juego.exe
)
pause
