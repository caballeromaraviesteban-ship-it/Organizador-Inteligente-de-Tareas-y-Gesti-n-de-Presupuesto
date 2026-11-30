// =====================================================================
// ListaGastos.h  -  Lista simplemente enlazada de gastos de un proyecto
// Responsable: Edson Ccopa Mamani (Gastos)
// =====================================================================
#ifndef LISTA_GASTOS_H
#define LISTA_GASTOS_H

#include "NodeGasto.h"

const double UMBRAL_ALERTA = 0.80;   // aviso al llegar al 80 % del presupuesto

enum EstadoPresupuesto {
    PRESUPUESTO_OK,
    PRESUPUESTO_ALERTA,
    PRESUPUESTO_EXCEDIDO
};

class ListaGastos {
public:
    ListaGastos();
    ~ListaGastos();

    Resultado registrar(double monto, const char* categoria,
                        const char* descripcion, int* idNuevo);
    // Para Persistencia: inserta un gasto con un ID ya conocido.
    Resultado registrarConId(int id, double monto, const char* categoria, const char* descripcion);
    Resultado eliminar(int id);
    const NodeGasto* buscarPorId(int id) const;

    const NodeGasto* primero() const;
    int cantidad() const;
    double total() const;
    double disponible(double presupuesto) const;
    EstadoPresupuesto evaluar(double presupuesto, double umbral = UMBRAL_ALERTA) const;

    void imprimir() const;
    void imprimirResumen(double presupuesto, double umbral = UMBRAL_ALERTA) const;
    void imprimirAlerta(double presupuesto, double umbral = UMBRAL_ALERTA) const;
    void vaciar();

private:
    NodeGasto* cabeza;
    NodeGasto* cola;         // permite insertar al final sin recorrer
    int numGastos;
    int siguienteId;

    ListaGastos(const ListaGastos&);
    ListaGastos& operator=(const ListaGastos&);
};

#endif
