@echo off
REM ==================================================================
REM compilar_web.bat - Compila la version web (WebAssembly) en Windows
REM Antes de usarlo, en la MISMA ventana de "Simbolo del sistema":
REM    cd C:\emsdk
REM    emsdk_env.bat
REM    cd C:\ruta\a\proyecto-ed-grupo8
REM    compilar_web.bat
REM Genera docs\organizador.js y docs\organizador.wasm
REM ==================================================================
where em++ >nul 2>nul
if errorlevel 1 (
  echo ERROR: no se encontro em++. Ejecuta primero emsdk_env.bat en esta ventana.
  exit /b 1
)
if not exist docs mkdir docs
call em++ -std=c++11 -O2 src\Comun.cpp src\ListaGastos.cpp src\ArbolTareas.cpp src\GrafoDependencias.cpp src\ListaProyectos.cpp src\PilaHistorial.cpp src\Ordenamiento.cpp src\Persistencia.cpp src\Sistema.cpp src\wasm_api.cpp -o docs\organizador.js -sEXPORTED_FUNCTIONS=_ed_iniciar,_ed_cerrar,_ed_mensaje,_ed_crear_proyecto,_ed_modificar_proyecto,_ed_eliminar_proyecto,_ed_agregar_tarea,_ed_cambiar_estado_tarea,_ed_eliminar_tarea,_ed_agregar_dependencia,_ed_quitar_dependencia,_ed_registrar_gasto,_ed_eliminar_gasto,_ed_deshacer,_ed_guardar,_ed_cargar,_ed_cargar_demo,_ed_json_proyectos,_ed_json_arbol_y_grafo,_ed_json_gastos,_ed_json_buscar_texto,_ed_json_buscar_monto,_ed_json_historial -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS -sALLOW_MEMORY_GROWTH=1
if errorlevel 1 (
  echo ERROR: la compilacion fallo. Revisa los mensajes de arriba.
  exit /b 1
)
echo Listo: se generaron docs\organizador.js y docs\organizador.wasm
