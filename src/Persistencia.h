// =====================================================================
// Persistencia.h  -  Guardar y cargar todo el sistema en un archivo .txt
// Responsable: Mateo Silva Gamero (Integracion, Menu y Archivos)
//
// Formato (una linea por registro, campos separados por '|'):
//   P|idProyecto|nombre|presupuesto
//   T|idProyecto|idTarea|idPadre|nombre|prioridad|estado|fecha
//   G|idProyecto|idGasto|monto|categoria|descripcion
//   D|idProyecto|idOrigen|idDestino
// Las tareas se escriben en preorden: el padre siempre va antes que sus hijos.
// Tambien se acepta el formato del Entregable 2:  id|nombre|presupuesto
// =====================================================================
#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "ListaProyectos.h"

#define RUTA_PROYECTOS_DEFECTO "proyectos.txt"

bool guardarProyectos(const ListaProyectos& lista, const char* ruta);

// Agrega a 'lista' lo que hay en el archivo. Devuelve los proyectos
// cargados, o -1 si el archivo no existe.
int cargarProyectos(ListaProyectos& lista, const char* ruta, int* lineasInvalidas = nullptr);

#endif
