// ArbolTareas.cpp - Responsable: Esteban Caballero Maravi
#include "ArbolTareas.h"
#include <cstdio>

const char* textoEstado(EstadoTarea estado) {
    switch (estado) {
        case ESTADO_PENDIENTE:   return "Pendiente";
        case ESTADO_EN_PROGRESO: return "En progreso";
        case ESTADO_COMPLETADA:  return "Completada";
    }
    return "?";
}

const char* textoPrioridad(PrioridadTarea prioridad) {
    switch (prioridad) {
        case PRIORIDAD_ALTA:  return "Alta";
        case PRIORIDAD_MEDIA: return "Media";
        case PRIORIDAD_BAJA:  return "Baja";
    }
    return "?";
}

ArbolTareas::ArbolTareas() : primera(nullptr), numTareas(0), siguienteId(1) {}

ArbolTareas::~ArbolTareas() {
    vaciar();
}

// Libera 'nodo', todos sus hermanos siguientes y todos los descendientes.
void ArbolTareas::liberar(NodeTarea* nodo) {
    while (nodo != nullptr) {
        NodeTarea* siguiente = nodo->siguienteHermano;
        liberar(nodo->primerHijo);
        delete nodo;
        nodo = siguiente;
    }
}

void ArbolTareas::vaciar() {
    liberar(primera);
    primera = nullptr;
    numTareas = 0;
}

NodeTarea* ArbolTareas::buscarNodo(NodeTarea* nodo, int id) {
    while (nodo != nullptr) {
        if (nodo->id == id) return nodo;
        NodeTarea* enHijos = buscarNodo(nodo->primerHijo, id);
        if (enHijos != nullptr) return enHijos;
        nodo = nodo->siguienteHermano;
    }
    return nullptr;
}

// Devuelve la direccion del puntero que apunta al nodo buscado
// (permite desenlazarlo sin guardar al anterior).
NodeTarea** ArbolTareas::buscarEnlace(NodeTarea** enlace, int id) {
    while (*enlace != nullptr) {
        if ((*enlace)->id == id) return enlace;
        NodeTarea** enHijos = buscarEnlace(&((*enlace)->primerHijo), id);
        if (enHijos != nullptr) return enHijos;
        enlace = &((*enlace)->siguienteHermano);
    }
    return nullptr;
}

int ArbolTareas::contarNodos(const NodeTarea* nodo) {
    int cuenta = 0;
    while (nodo != nullptr) {
        cuenta += 1 + contarNodos(nodo->primerHijo);
        nodo = nodo->siguienteHermano;
    }
    return cuenta;
}

Resultado ArbolTareas::agregar(int idPadre, const char* nombre, PrioridadTarea prioridad,
                               const char* fechaLimite, int* idNuevo) {
    int id = siguienteId;
    Resultado r = insertar(id, idPadre, nombre, prioridad, ESTADO_PENDIENTE, fechaLimite);
    if (r == RES_OK && idNuevo != nullptr) *idNuevo = id;
    return r;
}

Resultado ArbolTareas::agregarConId(int id, int idPadre, const char* nombre,
                                    PrioridadTarea prioridad, EstadoTarea estado,
                                    const char* fechaLimite) {
    if (id <= 0) return RES_DATO_INVALIDO;
    if (buscarNodo(primera, id) != nullptr) return RES_ID_DUPLICADO;
    return insertar(id, idPadre, nombre, prioridad, estado, fechaLimite);
}

// '|' esta reservado como separador del archivo .txt (ver Persistencia).
Resultado ArbolTareas::insertar(int id, int idPadre, const char* nombre, PrioridadTarea prioridad,
                                EstadoTarea estado, const char* fechaLimite) {
    if (idPadre < 0 || textoVacio(nombre) || textoContiene(nombre, '|') ||
        !fechaValida(fechaLimite)) {
        return RES_DATO_INVALIDO;
    }
    NodeTarea** enlace = nullptr;
    if (idPadre == 0) {
        enlace = &primera;
    } else {
        NodeTarea* padre = buscarNodo(primera, idPadre);
        if (padre == nullptr) return RES_NO_ENCONTRADO;
        enlace = &(padre->primerHijo);
    }
    // Se agrega al final de la lista de hermanos para conservar el orden de insercion.
    while (*enlace != nullptr) {
        enlace = &((*enlace)->siguienteHermano);
    }

    NodeTarea* nuevo = new NodeTarea;
    nuevo->id = id;
    copiarTexto(nuevo->nombre, nombre, MAX_NOMBRE);
    nuevo->estado = estado;
    nuevo->prioridad = prioridad;
    copiarTexto(nuevo->fechaLimite, fechaLimite, LEN_FECHA);
    nuevo->primerHijo = nullptr;
    nuevo->siguienteHermano = nullptr;

    *enlace = nuevo;
    numTareas++;
    if (id >= siguienteId) siguienteId = id + 1;
    return RES_OK;
}

Resultado ArbolTareas::cambiarEstado(int id, EstadoTarea nuevoEstado) {
    NodeTarea* nodo = buscarNodo(primera, id);
    if (nodo == nullptr) return RES_NO_ENCONTRADO;
    nodo->estado = nuevoEstado;
    return RES_OK;
}

Resultado ArbolTareas::eliminar(int id) {
    NodeTarea** enlace = buscarEnlace(&primera, id);
    if (enlace == nullptr) return RES_NO_ENCONTRADO;

    NodeTarea* nodo = *enlace;
    *enlace = nodo->siguienteHermano;   // desenlazar del nivel actual
    nodo->siguienteHermano = nullptr;   // aislar: solo se libera su subarbol

    numTareas -= contarNodos(nodo);
    liberar(nodo);
    return RES_OK;
}

const NodeTarea* ArbolTareas::buscar(int id) const {
    return buscarNodo(primera, id);
}

int ArbolTareas::cantidad() const {
    return numTareas;
}

int ArbolTareas::contarCompletadasRec(const NodeTarea* nodo) {
    int cuenta = 0;
    while (nodo != nullptr) {
        if (nodo->estado == ESTADO_COMPLETADA) cuenta++;
        cuenta += contarCompletadasRec(nodo->primerHijo);
        nodo = nodo->siguienteHermano;
    }
    return cuenta;
}

int ArbolTareas::contarCompletadas() const {
    return contarCompletadasRec(primera);
}

double ArbolTareas::porcentajeProgreso() const {
    if (numTareas == 0) return 0.0;
    return (contarCompletadas() * 100.0) / numTareas;
}

const NodeTarea* ArbolTareas::raiz() const {
    return primera;
}

void ArbolTareas::imprimirRec(const NodeTarea* nodo, int nivel) {
    for (; nodo != nullptr; nodo = nodo->siguienteHermano) {
        printf("%*s- [%d] %s | %s | Prioridad: %s | Limite: %s\n",
               nivel * 4, "", nodo->id, nodo->nombre,
               textoEstado(nodo->estado), textoPrioridad(nodo->prioridad),
               nodo->fechaLimite[0] != '\0' ? nodo->fechaLimite : "sin fecha");
        imprimirRec(nodo->primerHijo, nivel + 1);   // preorden
    }
}

void ArbolTareas::imprimir() const {
    if (primera == nullptr) {
        printf("(el proyecto no tiene tareas)\n");
        return;
    }
    imprimirRec(primera, 0);
}
