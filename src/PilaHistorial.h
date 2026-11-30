// =====================================================================
// PilaHistorial.h  -  Pila dinamica (LIFO) con el historial de acciones
// Responsable: Mia Sanchez Soto (Utilidades)
// Cada accion guarda, ademas del texto, los datos necesarios para
// revertirla (deshacer). Las acciones "informativas" no se revierten.
// =====================================================================
#ifndef PILA_HISTORIAL_H
#define PILA_HISTORIAL_H

#include "Comun.h"

enum TipoAccion {
    ACCION_INFORMATIVA = 0,        // eliminar, guardar, cargar...: no reversible
    ACCION_CREAR_PROYECTO,         // se revierte eliminando el proyecto
    ACCION_MODIFICAR_PROYECTO,     // se revierte restaurando nombre y presupuesto
    ACCION_AGREGAR_TAREA,          // se revierte eliminando la tarea
    ACCION_CAMBIAR_ESTADO,         // se revierte restaurando el estado anterior
    ACCION_REGISTRAR_GASTO,        // se revierte eliminando el gasto
    ACCION_AGREGAR_DEPENDENCIA     // se revierte quitando la arista
};

struct DatosAccion {
    char       texto[MAX_DESCRIPCION];
    TipoAccion tipo;
    int        idProyecto;
    int        idElemento;           // tarea, gasto u origen de la dependencia
    int        idExtra;              // destino de la dependencia
    int        estadoAnterior;       // para ACCION_CAMBIAR_ESTADO
    double     presupuestoAnterior;  // para ACCION_MODIFICAR_PROYECTO
    char       nombreAnterior[MAX_NOMBRE];
};

struct NodeAccion {
    DatosAccion datos;
    NodeAccion* siguiente;
};

// Prepara un DatosAccion con valores por defecto.
DatosAccion crearAccion(TipoAccion tipo, const char* texto, int idProyecto,
                        int idElemento = 0, int idExtra = 0);

class PilaHistorial {
public:
    PilaHistorial();
    ~PilaHistorial();

    bool push(const char* texto);                    // accion informativa
    bool push(const DatosAccion& accion);
    bool pop(DatosAccion& destino);                  // retira el tope
    bool pop(char* destino, int capacidad);
    bool peek(DatosAccion& destino) const;           // consulta el tope
    bool peek(char* destino, int capacidad) const;
    bool vacia() const;
    int tamano() const;
    const NodeAccion* primero() const;               // tope (para recorrer)
    void imprimir() const;                           // del mas reciente al mas antiguo
    void vaciar();

private:
    NodeAccion* tope;
    int numAcciones;

    PilaHistorial(const PilaHistorial&);
    PilaHistorial& operator=(const PilaHistorial&);
};

#endif
