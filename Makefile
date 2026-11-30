CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -pedantic -O2
BIN      = organizador

SRC_NUCLEO = src/Comun.cpp src/ListaGastos.cpp src/ArbolTareas.cpp src/GrafoDependencias.cpp \
             src/ListaProyectos.cpp src/PilaHistorial.cpp src/Ordenamiento.cpp \
             src/Persistencia.cpp src/Sistema.cpp
SRC_CONSOLA = $(SRC_NUCLEO) src/Entrada.cpp src/Menu.cpp src/main.cpp
SRC_WASM    = $(SRC_NUCLEO) src/wasm_api.cpp

# Funciones de wasm_api.cpp que JavaScript puede llamar (con '_' delante, separadas por comas).
# (todo en UNA sola linea: un '\' al final de linea agregaria espacios y romperia el comando)
EXPORTADAS = _ed_iniciar,_ed_cerrar,_ed_mensaje,_ed_crear_proyecto,_ed_modificar_proyecto,_ed_eliminar_proyecto,_ed_agregar_tarea,_ed_cambiar_estado_tarea,_ed_eliminar_tarea,_ed_agregar_dependencia,_ed_quitar_dependencia,_ed_registrar_gasto,_ed_eliminar_gasto,_ed_deshacer,_ed_guardar,_ed_cargar,_ed_cargar_demo,_ed_json_proyectos,_ed_json_arbol_y_grafo,_ed_json_gastos,_ed_json_buscar_texto,_ed_json_buscar_monto,_ed_json_historial

all: $(BIN)

$(BIN): $(SRC_CONSOLA)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC_CONSOLA)

# Version web (requiere Emscripten activado en la terminal). Genera docs/organizador.js y .wasm
wasm: $(SRC_WASM)
	em++ -std=c++11 -O2 $(SRC_WASM) -o docs/organizador.js \
	  -sEXPORTED_FUNCTIONS=$(EXPORTADAS) \
	  -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS \
	  -sALLOW_MEMORY_GROWTH=1

# Solo borra lo generado al compilar. NO borra proyectos.txt (son los datos del usuario).
clean:
	rm -f $(BIN) $(BIN).exe

run: $(BIN)
	./$(BIN)

.PHONY: all wasm clean run
