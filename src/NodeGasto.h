// =====================================================================
// NodeGasto.h  -  Registro de gasto y nodo de la lista simple
// Responsable: Edson Ccopa Mamani (Gastos)
// =====================================================================
#ifndef NODE_GASTO_H
#define NODE_GASTO_H

#include "Comun.h"

// Registro con los datos del gasto (se copia a un arreglo para Quicksort).
struct RegistroGasto {
    int    id;
    double monto;
    char   categoria[MAX_NOMBRE];
    char   descripcion[MAX_DESCRIPCION];
};

struct NodeGasto {
    RegistroGasto datos;
    NodeGasto*    siguiente;
};

#endif
