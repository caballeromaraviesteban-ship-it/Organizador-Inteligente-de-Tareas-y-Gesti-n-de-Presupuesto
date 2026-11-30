// =====================================================================
// Sistema.h  -  Fachada que une todos los modulos
// Responsable: Mateo Silva Gamero (Integracion, Menu y Archivos)
// No lee del teclado: recibe parametros y escribe con printf, por eso
// lo usan igual la consola (Menu.cpp) y la version web (wasm_api.cpp).
// =====================================================================
#ifndef SISTEMA_H
#define SISTEMA_H

#include "ListaProyectos.h"
#include "PilaHistorial.h"

class Sistema {
public:
    Sistema();

    // Proyectos (lista doblemente enlazada). El ID se genera de forma correlativa.
    Resultado crearProyecto(const char* nombre, double presupuesto, int* idNuevo);
    // Nombre vacio o presupuesto negativo (NO_CAMBIAR_PRESUPUESTO) = no se cambia.
    Resultado modificarProyecto(int id, const char* nuevoNombre, double nuevoPresupuesto);
    Resultado eliminarProyecto(int id);
    void listarProyectos(bool adelante) const;
    Resultado mostrarProyecto(int id) const;              // busqueda por ID

    // Tareas (arbol N-ario)
    Resultado agregarTarea(int idProyecto, int idPadre, const char* nombre,
                           PrioridadTarea prioridad, const char* fechaLimite, int* idNuevo);
    Resultado cambiarEstadoTarea(int idProyecto, int idTarea, EstadoTarea estado);
    Resultado eliminarTarea(int idProyecto, int idTarea);
    Resultado imprimirArbol(int idProyecto) const;
    Resultado mostrarProgreso(int idProyecto) const;

    // Dependencias (grafo dirigido aciclico)
    Resultado agregarDependencia(int idProyecto, int idOrigen, int idDestino);
    Resultado quitarDependencia(int idProyecto, int idOrigen, int idDestino);
    Resultado mostrarDependencias(int idProyecto) const;

    // Gastos (lista simple)
    Resultado registrarGasto(int idProyecto, double monto, const char* categoria,
                             const char* descripcion, int* idNuevo = nullptr);
    Resultado eliminarGasto(int idProyecto, int idGasto);
    Resultado mostrarGastos(int idProyecto) const;
    Resultado mostrarResumenPresupuesto(int idProyecto) const;

    // Utilidades (Quicksort, busquedas, pila)
    Resultado ordenarGastos(int idProyecto, bool ascendente) const;
    Resultado buscarGastosPorTexto(int idProyecto, const char* texto) const;
    Resultado buscarGastoPorMonto(int idProyecto, double monto) const;
    void mostrarHistorial() const;
    Resultado deshacer();                                  // revierte la ultima accion

    // Archivos. 'registrar' = anotar la accion en el historial.
    bool guardar(const char* ruta, bool registrar = true);
    int cargar(const char* ruta);                          // reemplaza los datos en memoria
    Resultado cargarDemostracion();

    // Solo lectura, para recorrer las estructuras desde wasm_api.cpp.
    const ListaProyectos& obtenerProyectos() const;
    const PilaHistorial& obtenerHistorial() const;

private:
    ListaProyectos proyectos;
    PilaHistorial historial;

    Resultado aplicarCambioEstado(NodeProyecto* proyecto, int idTarea, EstadoTarea estado);

    Sistema(const Sistema&);
    Sistema& operator=(const Sistema&);
};

#endif
