# Organizador Inteligente de Tareas y Gestion de Presupuesto
Entregable 3 - Grupo 8 - Estructura de Datos (UNMSM - FISI)

Nucleo en C++11 con estructuras propias (sin STL): lista doblemente enlazada
(proyectos), arbol N-ario (tareas), grafo dirigido aciclico con listas de
adyacencia (dependencias), lista simple (gastos), pila (historial/deshacer),
Quicksort y busquedas secuencial y binaria. El mismo nucleo se usa en consola
y en la web, compilado a WebAssembly con Emscripten.

Pagina web: https://USUARIO.github.io/proyecto-ed-grupo8/   (cambiar USUARIO)

## Estructura
    src/        codigo C++ (nucleo + consola + wasm_api.cpp)
    docs/       version web publicada con GitHub Pages
                (index.html, styles.css, ui.js, organizador.js, organizador.wasm)
    informes/   PDF de los entregables

## Consola
    make                    # Linux/macOS -> ./organizador
    compilar_consola.bat    # Windows (MinGW) -> organizador.exe

## Web (requiere Emscripten activado en la terminal)
    make wasm               # o: compilar_web.bat (Windows) / ./compilar_web.sh
    cd docs
    python -m http.server 8000
    # abrir http://localhost:8000

Prueba rapida en consola: opcion 23 (demostracion), luego 9, 10, 13, 16, 17, 18, 19 y 20.

## Archivos por responsable
| Responsable | Archivos |
|---|---|
| Kevin Bolo Lopez | NodeProyecto.h, ListaProyectos.h/.cpp, GrafoDependencias.h/.cpp |
| Esteban Caballero Maravi | NodeTarea.h, ArbolTareas.h/.cpp |
| Edson Ccopa Mamani | NodeGasto.h, ListaGastos.h/.cpp, docs/styles.css |
| Mia Sanchez Soto | PilaHistorial.h/.cpp, Ordenamiento.h/.cpp, docs/index.html, docs/ui.js |
| Mateo Silva Gamero | Comun, Sistema, Persistencia, Entrada, Menu, main.cpp, wasm_api.cpp, Makefile, scripts |
