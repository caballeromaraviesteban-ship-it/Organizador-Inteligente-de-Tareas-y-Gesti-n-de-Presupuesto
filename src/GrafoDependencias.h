// =====================================================================
// GrafoDependencias.h  -  Grafo dirigido aciclico (DAG) de dependencias
// Responsable: Kevin Bolo Lopez
// Representacion: lista enlazada de vertices; cada vertice tiene su
// propia lista enlazada de aristas salientes (lista de adyacencia).
// Una arista A -> B significa: "A es prerrequisito de B"
// (B no puede pasar a En progreso ni a Completada hasta que A este Completada).
// =====================================================================
#ifndef GRAFO_DEPENDENCIAS_H
#define GRAFO_DEPENDENCIAS_H

#include "ArbolTareas.h"

struct NodoArista {
    int         destino;        // ID de la tarea que depende del vertice
    NodoArista* siguiente;
};

struct NodoVertice {
    int          id;            // ID de la tarea (origen de las aristas)
    bool         visitado;      // marca usada por el DFS
    NodoArista*  adyacentes;    // aristas salientes
    NodoVertice* siguiente;
};

class GrafoDependencias {
public:
    GrafoDependencias();
    ~GrafoDependencias();

    // Valida que ambas tareas existan en el arbol, que no se repita y que no forme ciclo.
    Resultado agregarDependencia(int idOrigen, int idDestino, const ArbolTareas& arbol);
    Resultado quitarDependencia(int idOrigen, int idDestino);

    // true si todos los prerrequisitos de idTarea estan completados.
    // Si imprimirMotivo es true, muestra que tareas faltan.
    bool puedeIniciarTarea(int idTarea, const ArbolTareas& arbol, bool imprimirMotivo) const;

    // true si alguna tarea que depende de idTarea ya empezo (en progreso o completada).
    bool tieneDependientesIniciados(int idTarea, const ArbolTareas& arbol, bool imprimirMotivo) const;

    // Quita las aristas entrantes y salientes de idTarea.
    void eliminarNodoGrafo(int idTarea);

    // Quita las aristas cuyas tareas ya no existen en el arbol
    // (se usa despues de borrar una tarea con todo su subarbol).
    void limpiarHuerfanos(const ArbolTareas& arbol);

    bool existeArista(int idOrigen, int idDestino) const;
    int cantidadAristas() const;
    const NodoVertice* primero() const;
    void imprimir(const ArbolTareas& arbol) const;
    void vaciar();

private:
    NodoVertice* cabeza;
    int numAristas;

    NodoVertice* buscarVertice(int id) const;
    NodoVertice* obtenerOCrearVertice(int id);
    void desmarcarTodos();
    bool hayCamino(int desde, int hasta);     // DFS recursivo
    void quitarVerticesVacios();

    GrafoDependencias(const GrafoDependencias&);
    GrafoDependencias& operator=(const GrafoDependencias&);
};

#endif
