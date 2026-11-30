// =====================================================================
// NodeTarea.h  -  Nodo del arbol N-ario (primer hijo / siguiente hermano)
// Responsable: Esteban Caballero Maravi (Tareas)
// =====================================================================
#ifndef NODE_TAREA_H
#define NODE_TAREA_H

#include "Comun.h"

enum EstadoTarea {
    ESTADO_PENDIENTE = 0,
    ESTADO_EN_PROGRESO = 1,
    ESTADO_COMPLETADA = 2
};

enum PrioridadTarea {
    PRIORIDAD_ALTA = 0,
    PRIORIDAD_MEDIA = 1,
    PRIORIDAD_BAJA = 2
};

struct NodeTarea {
    int            id;
    char           nombre[MAX_NOMBRE];
    EstadoTarea    estado;
    PrioridadTarea prioridad;
    char           fechaLimite[LEN_FECHA];   // "AAAA-MM-DD" o vacia
    NodeTarea*     primerHijo;               // primera subtarea
    NodeTarea*     siguienteHermano;         // siguiente tarea del mismo nivel
};

#endif
