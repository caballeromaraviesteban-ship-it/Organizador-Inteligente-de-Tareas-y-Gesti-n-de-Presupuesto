// GrafoDependencias.cpp - Responsable: Kevin Bolo Lopez
#include "GrafoDependencias.h"
#include <cstdio>

GrafoDependencias::GrafoDependencias() : cabeza(nullptr), numAristas(0) {}

GrafoDependencias::~GrafoDependencias() {
    vaciar();
}

void GrafoDependencias::vaciar() {
    while (cabeza != nullptr) {
        NodoVertice* vertice = cabeza;
        cabeza = cabeza->siguiente;
        while (vertice->adyacentes != nullptr) {
            NodoArista* arista = vertice->adyacentes;
            vertice->adyacentes = arista->siguiente;
            delete arista;
        }
        delete vertice;
    }
    numAristas = 0;
}

NodoVertice* GrafoDependencias::buscarVertice(int id) const {
    for (NodoVertice* v = cabeza; v != nullptr; v = v->siguiente) {
        if (v->id == id) return v;
    }
    return nullptr;
}

NodoVertice* GrafoDependencias::obtenerOCrearVertice(int id) {
    NodoVertice* v = buscarVertice(id);
    if (v != nullptr) return v;
    v = new NodoVertice;
    v->id = id;
    v->visitado = false;
    v->adyacentes = nullptr;
    v->siguiente = nullptr;
    // Insercion al final: el orden se conserva al guardar y volver a cargar.
    NodoVertice** enlace = &cabeza;
    while (*enlace != nullptr) enlace = &((*enlace)->siguiente);
    *enlace = v;
    return v;
}

void GrafoDependencias::desmarcarTodos() {
    for (NodoVertice* v = cabeza; v != nullptr; v = v->siguiente) v->visitado = false;
}

// Recorrido en profundidad (DFS): hay camino desde 'desde' hasta 'hasta'?
bool GrafoDependencias::hayCamino(int desde, int hasta) {
    if (desde == hasta) return true;
    NodoVertice* v = buscarVertice(desde);
    if (v == nullptr || v->visitado) return false;
    v->visitado = true;
    for (NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
        if (hayCamino(a->destino, hasta)) return true;
    }
    return false;
}

bool GrafoDependencias::existeArista(int idOrigen, int idDestino) const {
    NodoVertice* v = buscarVertice(idOrigen);
    if (v == nullptr) return false;
    for (NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
        if (a->destino == idDestino) return true;
    }
    return false;
}

Resultado GrafoDependencias::agregarDependencia(int idOrigen, int idDestino,
                                                const ArbolTareas& arbol) {
    if (idOrigen == idDestino) return RES_CICLO;                 // A -> A
    if (arbol.buscar(idOrigen) == nullptr || arbol.buscar(idDestino) == nullptr) {
        return RES_NO_ENCONTRADO;
    }
    if (existeArista(idOrigen, idDestino)) return RES_ID_DUPLICADO;

    // Agregar A -> B crea un ciclo si ya existe un camino B -> ... -> A.
    desmarcarTodos();
    if (hayCamino(idDestino, idOrigen)) return RES_CICLO;

    NodoVertice* origen = obtenerOCrearVertice(idOrigen);
    obtenerOCrearVertice(idDestino);     // el destino tambien queda como vertice
    NodoArista* nueva = new NodoArista;
    nueva->destino = idDestino;
    nueva->siguiente = nullptr;
    NodoArista** enlace = &(origen->adyacentes);      // insercion al final
    while (*enlace != nullptr) enlace = &((*enlace)->siguiente);
    *enlace = nueva;
    numAristas++;
    return RES_OK;
}

Resultado GrafoDependencias::quitarDependencia(int idOrigen, int idDestino) {
    NodoVertice* v = buscarVertice(idOrigen);
    if (v == nullptr) return RES_NO_ENCONTRADO;
    NodoArista** enlace = &(v->adyacentes);
    while (*enlace != nullptr) {
        if ((*enlace)->destino == idDestino) {
            NodoArista* borrar = *enlace;
            *enlace = borrar->siguiente;
            delete borrar;
            numAristas--;
            quitarVerticesVacios();
            return RES_OK;
        }
        enlace = &((*enlace)->siguiente);
    }
    return RES_NO_ENCONTRADO;
}

bool GrafoDependencias::puedeIniciarTarea(int idTarea, const ArbolTareas& arbol,
                                          bool imprimirMotivo) const {
    bool puede = true;
    // Los prerrequisitos de idTarea son los vertices con una arista hacia idTarea.
    for (const NodoVertice* v = cabeza; v != nullptr; v = v->siguiente) {
        for (const NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
            if (a->destino != idTarea) continue;
            const NodeTarea* previa = arbol.buscar(v->id);
            if (previa != nullptr && previa->estado != ESTADO_COMPLETADA) {
                puede = false;
                if (imprimirMotivo) {
                    printf("Falta completar la tarea [%d] %s (estado: %s).\n",
                           previa->id, previa->nombre, textoEstado(previa->estado));
                }
            }
        }
    }
    return puede;
}

bool GrafoDependencias::tieneDependientesIniciados(int idTarea, const ArbolTareas& arbol,
                                                   bool imprimirMotivo) const {
    const NodoVertice* v = buscarVertice(idTarea);
    if (v == nullptr) return false;
    bool hay = false;
    for (const NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
        const NodeTarea* dependiente = arbol.buscar(a->destino);
        if (dependiente != nullptr && dependiente->estado != ESTADO_PENDIENTE) {
            hay = true;
            if (imprimirMotivo) {
                printf("La tarea [%d] %s depende de esta y ya esta %s.\n",
                       dependiente->id, dependiente->nombre, textoEstado(dependiente->estado));
            }
        }
    }
    return hay;
}

void GrafoDependencias::eliminarNodoGrafo(int idTarea) {
    // 1) Aristas entrantes: se buscan en todas las listas de adyacencia.
    for (NodoVertice* v = cabeza; v != nullptr; v = v->siguiente) {
        NodoArista** enlace = &(v->adyacentes);
        while (*enlace != nullptr) {
            if ((*enlace)->destino == idTarea) {
                NodoArista* borrar = *enlace;
                *enlace = borrar->siguiente;
                delete borrar;
                numAristas--;
            } else {
                enlace = &((*enlace)->siguiente);
            }
        }
    }
    // 2) Aristas salientes: se vacia la lista del propio vertice.
    NodoVertice* propio = buscarVertice(idTarea);
    if (propio != nullptr) {
        while (propio->adyacentes != nullptr) {
            NodoArista* borrar = propio->adyacentes;
            propio->adyacentes = borrar->siguiente;
            delete borrar;
            numAristas--;
        }
    }
    quitarVerticesVacios();
}

void GrafoDependencias::limpiarHuerfanos(const ArbolTareas& arbol) {
    bool cambio = true;
    while (cambio) {
        cambio = false;
        for (NodoVertice* v = cabeza; v != nullptr; v = v->siguiente) {
            if (arbol.buscar(v->id) == nullptr) {
                eliminarNodoGrafo(v->id);   // puede liberar vertices: se reinicia el recorrido
                cambio = true;
                break;
            }
            for (NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
                if (arbol.buscar(a->destino) == nullptr) {
                    eliminarNodoGrafo(a->destino);
                    cambio = true;
                    break;
                }
            }
            if (cambio) break;
        }
    }
}

// Un vertice sin aristas salientes ni entrantes ya no aporta nada: se libera.
void GrafoDependencias::quitarVerticesVacios() {
    NodoVertice** enlace = &cabeza;
    while (*enlace != nullptr) {
        NodoVertice* v = *enlace;
        bool tieneEntrantes = false;
        for (NodoVertice* otro = cabeza; otro != nullptr && !tieneEntrantes; otro = otro->siguiente) {
            for (NodoArista* a = otro->adyacentes; a != nullptr; a = a->siguiente) {
                if (a->destino == v->id) {
                    tieneEntrantes = true;
                    break;
                }
            }
        }
        if (v->adyacentes == nullptr && !tieneEntrantes) {
            *enlace = v->siguiente;
            delete v;
        } else {
            enlace = &(v->siguiente);
        }
    }
}

int GrafoDependencias::cantidadAristas() const { return numAristas; }
const NodoVertice* GrafoDependencias::primero() const { return cabeza; }

void GrafoDependencias::imprimir(const ArbolTareas& arbol) const {
    if (numAristas == 0) {
        printf("(no hay dependencias registradas)\n");
        return;
    }
    for (const NodoVertice* v = cabeza; v != nullptr; v = v->siguiente) {
        for (const NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
            const NodeTarea* origen = arbol.buscar(v->id);
            const NodeTarea* destino = arbol.buscar(a->destino);
            printf("[%d] %s  -->  [%d] %s\n",
                   v->id, origen != nullptr ? origen->nombre : "?",
                   a->destino, destino != nullptr ? destino->nombre : "?");
        }
    }
}
