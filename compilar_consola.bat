@echo off
REM compilar_consola.bat - Compila la version de consola en Windows (MinGW g++)
g++ -std=c++11 -Wall -Wextra -pedantic -O2 -o organizador.exe src\Comun.cpp src\ListaGastos.cpp src\ArbolTareas.cpp src\GrafoDependencias.cpp src\ListaProyectos.cpp src\PilaHistorial.cpp src\Ordenamiento.cpp src\Persistencia.cpp src\Sistema.cpp src\Entrada.cpp src\Menu.cpp src\main.cpp
if errorlevel 1 (
  echo ERROR: la compilacion fallo.
  exit /b 1
)
echo Listo: ejecuta organizador.exe
