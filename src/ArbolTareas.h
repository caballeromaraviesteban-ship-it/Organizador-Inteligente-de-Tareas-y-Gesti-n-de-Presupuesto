// =====================================================================
// ArbolTareas.h  -  Arbol N-ario de tareas y subtareas de un proyecto
// Responsable: Esteban Caballero Maravi (Tareas)
// =====================================================================
#ifndef ARBOL_TAREAS_H
#define ARBOL_TAREAS_H

#include "NodeTarea.h"

const char* textoEstado(EstadoTarea estado);
const char* textoPrioridad(PrioridadTarea prioridad);

class ArbolTareas {
public:
    ArbolTareas();
    ~ArbolTareas();

    // idPadre = 0 agrega una tarea de primer nivel.
    Resultado agregar(int idPadre, const char* nombre, PrioridadTarea prioridad,
                      const char* fechaLimite, int* idNuevo);
    // Para Persistencia: inserta una tarea con un ID y estado ya conocidos.
    Resultado agregarConId(int id, int idPadre, const char* nombre, PrioridadTarea prioridad,
                           EstadoTarea estado, const char* fechaLimite);
    Resultado cambiarEstado(int id, EstadoTarea nuevoEstado);
    Resultado eliminar(int id);                 // elimina la tarea y su subarbol

    const NodeTarea* buscar(int id) const;
    int cantidad() const;
    int contarCompletadas() const;
    double porcentajeProgreso() const;          // 0 a 100
    const NodeTarea* raiz() const;              // primera tarea de primer nivel
    void imprimir() const;                      // recorrido en preorden con sangria
    void vaciar();

private:
    NodeTarea* primera;      // primera tarea de primer nivel
    int numTareas;
    int siguienteId;         // IDs correlativos dentro del proyecto

    Resultado insertar(int id, int idPadre, const char* nombre, PrioridadTarea prioridad,
                       EstadoTarea estado, const char* fechaLimite);
    static void liberar(NodeTarea* nodo);
    static int contarCompletadasRec(const NodeTarea* nodo);
    static NodeTarea* buscarNodo(NodeTarea* nodo, int id);
    static NodeTarea** buscarEnlace(NodeTarea** enlace, int id);
    static int contarNodos(const NodeTarea* nodo);
    static void imprimirRec(const NodeTarea* nodo, int nivel);

    // No se permite copiar: cada arbol es duenio de sus nodos.
    ArbolTareas(const ArbolTareas&);
    ArbolTareas& operator=(const ArbolTareas&);
};

#endif
