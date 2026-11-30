#!/bin/sh
# compilar_web.sh - Compila la version web en Linux/macOS (sin make).
# Antes:  source /ruta/a/emsdk/emsdk_env.sh
set -e
command -v em++ >/dev/null 2>&1 || { echo "ERROR: no se encontro em++. Ejecuta: source emsdk/emsdk_env.sh"; exit 1; }
mkdir -p docs
em++ -std=c++11 -O2 src/Comun.cpp src/ListaGastos.cpp src/ArbolTareas.cpp src/GrafoDependencias.cpp src/ListaProyectos.cpp src/PilaHistorial.cpp src/Ordenamiento.cpp src/Persistencia.cpp src/Sistema.cpp src/wasm_api.cpp -o docs/organizador.js -sEXPORTED_FUNCTIONS=_ed_iniciar,_ed_cerrar,_ed_mensaje,_ed_crear_proyecto,_ed_modificar_proyecto,_ed_eliminar_proyecto,_ed_agregar_tarea,_ed_cambiar_estado_tarea,_ed_eliminar_tarea,_ed_agregar_dependencia,_ed_quitar_dependencia,_ed_registrar_gasto,_ed_eliminar_gasto,_ed_deshacer,_ed_guardar,_ed_cargar,_ed_cargar_demo,_ed_json_proyectos,_ed_json_arbol_y_grafo,_ed_json_gastos,_ed_json_buscar_texto,_ed_json_buscar_monto,_ed_json_historial -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS -sALLOW_MEMORY_GROWTH=1
echo "Listo: docs/organizador.js y docs/organizador.wasm"
