// =====================================================================
// ListaProyectos.h  -  Lista doblemente enlazada de proyectos
// Responsable: Kevin Bolo Lopez (Proyectos)
// =====================================================================
#ifndef LISTA_PROYECTOS_H
#define LISTA_PROYECTOS_H

#include "NodeProyecto.h"

class ListaProyectos {
public:
    ListaProyectos();
    ~ListaProyectos();

    Resultado crear(int id, const char* nombre, double presupuestoInicial);
    // Nombre vacio o presupuesto negativo = no se cambia ese dato.
    Resultado modificar(int id, const char* nuevoNombre, double nuevoPresupuesto);
    Resultado eliminar(int id);

    NodeProyecto* buscar(int id);
    const NodeProyecto* buscar(int id) const;
    const NodeProyecto* primero() const;
    int cantidad() const;
    int siguienteIdLibre() const;   // mayor ID existente + 1 (IDs correlativos)

    void listarAdelante() const;   // de cabeza a cola
    void listarAtras() const;      // de cola a cabeza
    void vaciar();

private:
    NodeProyecto* cabeza;
    NodeProyecto* cola;
    int numProyectos;

    ListaProyectos(const ListaProyectos&);
    ListaProyectos& operator=(const ListaProyectos&);
};

#endif
