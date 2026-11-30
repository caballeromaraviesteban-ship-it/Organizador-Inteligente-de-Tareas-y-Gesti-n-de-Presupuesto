// =====================================================================
// NodeProyecto.h  -  Nodo de la lista doblemente enlazada de proyectos
// Responsable: Kevin Bolo Lopez (Proyectos)
// Cada proyecto es duenio de su arbol de tareas, de su lista de gastos
// y de su grafo de dependencias: al hacer 'delete' del nodo se liberan
// los tres en cadena (destructores).
// =====================================================================
#ifndef NODE_PROYECTO_H
#define NODE_PROYECTO_H

#include "Comun.h"
#include "ArbolTareas.h"
#include "ListaGastos.h"
#include "GrafoDependencias.h"

struct NodeProyecto {
    int           id;
    char          nombre[MAX_NOMBRE];
    double        presupuestoInicial;
    ArbolTareas   tareas;        // raiz del arbol N-ario
    ListaGastos   gastos;        // cabeza de la lista simple
    GrafoDependencias dependencias;   // DAG de dependencias entre tareas
    NodeProyecto* anterior;
    NodeProyecto* siguiente;

    NodeProyecto(int idProyecto, const char* nombreProyecto, double presupuesto)
        : id(idProyecto), presupuestoInicial(presupuesto),
          anterior(nullptr), siguiente(nullptr) {
        copiarTexto(nombre, nombreProyecto, MAX_NOMBRE);
    }

private:
    NodeProyecto(const NodeProyecto&);
    NodeProyecto& operator=(const NodeProyecto&);
};

#endif
