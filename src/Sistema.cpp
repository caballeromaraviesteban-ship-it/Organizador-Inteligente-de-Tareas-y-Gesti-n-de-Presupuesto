// Sistema.cpp - Responsable: Mateo Silva Gamero
#include "Sistema.h"
#include "Ordenamiento.h"
#include "Persistencia.h"
#include <cstdio>

Sistema::Sistema() {}

const ListaProyectos& Sistema::obtenerProyectos() const { return proyectos; }
const PilaHistorial& Sistema::obtenerHistorial() const { return historial; }

// ---------------------------- Proyectos ----------------------------
Resultado Sistema::crearProyecto(const char* nombre, double presupuesto, int* idNuevo) {
    int id = proyectos.siguienteIdLibre();
    Resultado r = proyectos.crear(id, nombre, presupuesto);
    if (r == RES_OK) {
        if (idNuevo != nullptr) *idNuevo = id;
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Proyecto creado: [%d] %s", id, nombre);
        historial.push(crearAccion(ACCION_CREAR_PROYECTO, mensaje, id));
    }
    return r;
}

Resultado Sistema::modificarProyecto(int id, const char* nuevoNombre, double nuevoPresupuesto) {
    const NodeProyecto* antes = proyectos.buscar(id);
    if (antes == nullptr) return RES_NO_ENCONTRADO;

    DatosAccion accion = crearAccion(ACCION_MODIFICAR_PROYECTO, "", id);
    copiarTexto(accion.nombreAnterior, antes->nombre, MAX_NOMBRE);
    accion.presupuestoAnterior = antes->presupuestoInicial;

    Resultado r = proyectos.modificar(id, nuevoNombre, nuevoPresupuesto);
    if (r == RES_OK) {
        snprintf(accion.texto, sizeof(accion.texto), "Proyecto modificado: [%d]", id);
        historial.push(accion);
    }
    return r;
}

Resultado Sistema::eliminarProyecto(int id) {
    Resultado r = proyectos.eliminar(id);   // libera tambien tareas, gastos y grafo
    if (r == RES_OK) {
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Proyecto eliminado: [%d]", id);
        historial.push(mensaje);
    }
    return r;
}

void Sistema::listarProyectos(bool adelante) const {
    if (adelante) {
        proyectos.listarAdelante();
    } else {
        proyectos.listarAtras();
    }
}

Resultado Sistema::mostrarProyecto(int id) const {
    const NodeProyecto* p = proyectos.buscar(id);
    if (p == nullptr) return RES_NO_ENCONTRADO;
    printf("--- Proyecto [%d] ---\n", p->id);
    printf("Nombre       : %s\n", p->nombre);
    printf("Presupuesto  : %.2f\n", p->presupuestoInicial);
    printf("Gastado      : %.2f (restante %.2f)\n", p->gastos.total(),
           p->gastos.disponible(p->presupuestoInicial));
    printf("Tareas       : %d (%d completadas, progreso %.1f %%)\n", p->tareas.cantidad(),
           p->tareas.contarCompletadas(), p->tareas.porcentajeProgreso());
    printf("Gastos       : %d\n", p->gastos.cantidad());
    printf("Dependencias : %d\n", p->dependencias.cantidadAristas());
    return RES_OK;
}

// ----------------------------- Tareas ------------------------------
Resultado Sistema::agregarTarea(int idProyecto, int idPadre, const char* nombre,
                                PrioridadTarea prioridad, const char* fechaLimite, int* idNuevo) {
    NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    int id = 0;
    Resultado r = proyecto->tareas.agregar(idPadre, nombre, prioridad, fechaLimite, &id);
    if (r != RES_OK) return r;
    if (idNuevo != nullptr) *idNuevo = id;

    char mensaje[MAX_DESCRIPCION];
    if (idPadre == 0) {
        snprintf(mensaje, sizeof(mensaje), "Tarea anadida: [%d] %s (proyecto %d)",
                 id, nombre, idProyecto);
    } else {
        snprintf(mensaje, sizeof(mensaje), "Subtarea anadida: [%d] %s bajo tarea %d (proyecto %d)",
                 id, nombre, idPadre, idProyecto);
    }
    historial.push(crearAccion(ACCION_AGREGAR_TAREA, mensaje, idProyecto, id));
    return RES_OK;
}

// Reglas del grafo (se aplican tambien al deshacer):
//  1) Para pasar a En progreso o Completada, todos los prerrequisitos deben estar completados.
//  2) Una tarea Completada no puede volver atras si alguna tarea que depende de ella ya empezo.
Resultado Sistema::aplicarCambioEstado(NodeProyecto* proyecto, int idTarea, EstadoTarea estado) {
    const NodeTarea* tarea = proyecto->tareas.buscar(idTarea);
    if (tarea == nullptr) return RES_NO_ENCONTRADO;

    if (estado != ESTADO_PENDIENTE &&
        !proyecto->dependencias.puedeIniciarTarea(idTarea, proyecto->tareas, true)) {
        return RES_BLOQUEADA;
    }
    if (tarea->estado == ESTADO_COMPLETADA && estado != ESTADO_COMPLETADA &&
        proyecto->dependencias.tieneDependientesIniciados(idTarea, proyecto->tareas, true)) {
        return RES_BLOQUEADA;
    }
    return proyecto->tareas.cambiarEstado(idTarea, estado);
}

Resultado Sistema::cambiarEstadoTarea(int idProyecto, int idTarea, EstadoTarea estado) {
    NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;
    const NodeTarea* tarea = proyecto->tareas.buscar(idTarea);
    if (tarea == nullptr) return RES_NO_ENCONTRADO;

    EstadoTarea anterior = tarea->estado;
    if (anterior == estado) return RES_OK;      // sin cambio: no se anota en el historial
    Resultado r = aplicarCambioEstado(proyecto, idTarea, estado);
    if (r == RES_OK) {
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Estado de tarea [%d] cambiado a %s (proyecto %d)",
                 idTarea, textoEstado(estado), idProyecto);
        DatosAccion accion = crearAccion(ACCION_CAMBIAR_ESTADO, mensaje, idProyecto, idTarea);
        accion.estadoAnterior = static_cast<int>(anterior);
        historial.push(accion);
    }
    return r;
}

Resultado Sistema::eliminarTarea(int idProyecto, int idTarea) {
    NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    Resultado r = proyecto->tareas.eliminar(idTarea);
    if (r == RES_OK) {
        // Se borraron la tarea y sus subtareas: se quitan sus aristas del grafo.
        proyecto->dependencias.limpiarHuerfanos(proyecto->tareas);
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Tarea eliminada con su subarbol: [%d] (proyecto %d)",
                 idTarea, idProyecto);
        historial.push(mensaje);
    }
    return r;
}

Resultado Sistema::imprimirArbol(int idProyecto) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;
    printf("--- Tareas del proyecto [%d] %s ---\n", proyecto->id, proyecto->nombre);
    proyecto->tareas.imprimir();
    if (proyecto->dependencias.cantidadAristas() > 0) {
        printf("Dependencias (A --> B: B necesita que A este completada):\n");
        proyecto->dependencias.imprimir(proyecto->tareas);
    }
    return RES_OK;
}

Resultado Sistema::mostrarProgreso(int idProyecto) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;
    int total = proyecto->tareas.cantidad();
    int completadas = proyecto->tareas.contarCompletadas();
    printf("Progreso del proyecto [%d] %s: %d de %d tarea(s) completada(s) = %.1f %%\n",
           proyecto->id, proyecto->nombre, completadas, total,
           proyecto->tareas.porcentajeProgreso());
    return RES_OK;
}

// -------------------------- Dependencias ---------------------------
Resultado Sistema::agregarDependencia(int idProyecto, int idOrigen, int idDestino) {
    NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    Resultado r = proyecto->dependencias.agregarDependencia(idOrigen, idDestino, proyecto->tareas);
    if (r == RES_OK) {
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Dependencia anadida: tarea %d --> tarea %d (proyecto %d)",
                 idOrigen, idDestino, idProyecto);
        historial.push(crearAccion(ACCION_AGREGAR_DEPENDENCIA, mensaje, idProyecto,
                                   idOrigen, idDestino));
    }
    return r;
}

Resultado Sistema::quitarDependencia(int idProyecto, int idOrigen, int idDestino) {
    NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    Resultado r = proyecto->dependencias.quitarDependencia(idOrigen, idDestino);
    if (r == RES_OK) {
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Dependencia quitada: tarea %d --> tarea %d (proyecto %d)",
                 idOrigen, idDestino, idProyecto);
        historial.push(mensaje);
    }
    return r;
}

Resultado Sistema::mostrarDependencias(int idProyecto) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;
    printf("--- Dependencias del proyecto [%d] %s ---\n", proyecto->id, proyecto->nombre);
    proyecto->dependencias.imprimir(proyecto->tareas);
    return RES_OK;
}

// ----------------------------- Gastos ------------------------------
Resultado Sistema::registrarGasto(int idProyecto, double monto, const char* categoria,
                                  const char* descripcion, int* idNuevo) {
    NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    int id = 0;
    Resultado r = proyecto->gastos.registrar(monto, categoria, descripcion, &id);
    if (r != RES_OK) return r;
    if (idNuevo != nullptr) *idNuevo = id;

    char mensaje[MAX_DESCRIPCION];
    snprintf(mensaje, sizeof(mensaje), "Gasto anadido: [%d] %.2f en %s (proyecto %d)",
             id, monto, categoria, idProyecto);
    historial.push(crearAccion(ACCION_REGISTRAR_GASTO, mensaje, idProyecto, id));

    proyecto->gastos.imprimirAlerta(proyecto->presupuestoInicial);   // alerta de umbral
    return RES_OK;
}

Resultado Sistema::eliminarGasto(int idProyecto, int idGasto) {
    NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    Resultado r = proyecto->gastos.eliminar(idGasto);
    if (r == RES_OK) {
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Gasto eliminado: [%d] (proyecto %d)", idGasto, idProyecto);
        historial.push(mensaje);
        printf("Presupuesto restante: %.2f\n",
               proyecto->gastos.disponible(proyecto->presupuestoInicial));
    }
    return r;
}

Resultado Sistema::mostrarGastos(int idProyecto) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;
    printf("--- Gastos del proyecto [%d] %s ---\n", proyecto->id, proyecto->nombre);
    proyecto->gastos.imprimir();
    return RES_OK;
}

Resultado Sistema::mostrarResumenPresupuesto(int idProyecto) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;
    printf("--- Presupuesto del proyecto [%d] %s ---\n", proyecto->id, proyecto->nombre);
    proyecto->gastos.imprimirResumen(proyecto->presupuestoInicial);
    return RES_OK;
}

// --------------------------- Utilidades ----------------------------
Resultado Sistema::ordenarGastos(int idProyecto, bool ascendente) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    int n = 0;
    RegistroGasto* arreglo = copiarGastosAArreglo(proyecto->gastos, n);
    quicksortGastos(arreglo, n, ascendente);
    printf("--- Gastos ordenados por monto (%s) ---\n", ascendente ? "ascendente" : "descendente");
    imprimirArregloGastos(arreglo, n);
    delete[] arreglo;           // delete[] sobre nullptr es seguro
    return RES_OK;
}

Resultado Sistema::buscarGastosPorTexto(int idProyecto, const char* texto) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;
    if (textoVacio(texto)) return RES_DATO_INVALIDO;

    printf("--- Busqueda secuencial de \"%s\" (categoria o descripcion) ---\n", texto);
    int encontrados = busquedaSecuencialPorTexto(proyecto->gastos, texto, true);
    if (encontrados == 0) printf("(sin coincidencias)\n");
    return RES_OK;
}

Resultado Sistema::buscarGastoPorMonto(int idProyecto, double monto) const {
    const NodeProyecto* proyecto = proyectos.buscar(idProyecto);
    if (proyecto == nullptr) return RES_NO_ENCONTRADO;

    int n = 0;
    RegistroGasto* arreglo = copiarGastosAArreglo(proyecto->gastos, n);
    quicksortGastos(arreglo, n, true);                  // la binaria exige orden ascendente
    int indice = busquedaBinariaPorMonto(arreglo, n, monto);
    printf("--- Busqueda binaria por monto %.2f ---\n", monto);
    if (indice < 0) {
        printf("(no existe un gasto con ese monto)\n");
    } else {
        int desde = indice, hasta = indice;
        rangoMontosIguales(arreglo, n, indice, desde, hasta);
        printf("Encontrado(s) %d gasto(s), posiciones %d a %d del arreglo ordenado:\n",
               hasta - desde + 1, desde, hasta);
        imprimirArregloGastos(&arreglo[desde], hasta - desde + 1);
    }
    delete[] arreglo;
    return RES_OK;
}

void Sistema::mostrarHistorial() const {
    historial.imprimir();
}

// Deshacer: se consulta el tope de la pila (peek), se intenta revertir y,
// si se pudo (o la accion ya no aplica), se retira de la pila (pop).
Resultado Sistema::deshacer() {
    DatosAccion accion;
    if (!historial.peek(accion)) return RES_HISTORIAL_VACIO;

    if (accion.tipo == ACCION_INFORMATIVA) {
        historial.pop(accion);
        printf("La accion \"%s\" no es reversible; se retiro del historial.\n", accion.texto);
        return RES_NO_REVERSIBLE;
    }

    NodeProyecto* proyecto = proyectos.buscar(accion.idProyecto);
    Resultado r = RES_NO_ENCONTRADO;
    switch (accion.tipo) {
        case ACCION_CREAR_PROYECTO:
            r = proyectos.eliminar(accion.idProyecto);
            break;
        case ACCION_MODIFICAR_PROYECTO:
            if (proyecto != nullptr) {
                r = proyectos.modificar(accion.idProyecto, accion.nombreAnterior,
                                        accion.presupuestoAnterior);
            }
            break;
        case ACCION_AGREGAR_TAREA:
            if (proyecto != nullptr) {
                r = proyecto->tareas.eliminar(accion.idElemento);
                if (r == RES_OK) proyecto->dependencias.limpiarHuerfanos(proyecto->tareas);
            }
            break;
        case ACCION_CAMBIAR_ESTADO:
            if (proyecto != nullptr) {
                r = aplicarCambioEstado(proyecto, accion.idElemento,
                                        static_cast<EstadoTarea>(accion.estadoAnterior));
            }
            break;
        case ACCION_REGISTRAR_GASTO:
            if (proyecto != nullptr) r = proyecto->gastos.eliminar(accion.idElemento);
            break;
        case ACCION_AGREGAR_DEPENDENCIA:
            if (proyecto != nullptr) {
                r = proyecto->dependencias.quitarDependencia(accion.idElemento, accion.idExtra);
            }
            break;
        case ACCION_INFORMATIVA:
            break;
    }

    if (r == RES_BLOQUEADA) return r;     // se queda en la pila: primero hay que liberar el bloqueo

    historial.pop(accion);
    if (r == RES_OK) {
        printf("Deshecho: %s\n", accion.texto);
    } else {
        printf("No se pudo deshacer \"%s\": el elemento ya no existe. Se retiro del historial.\n",
               accion.texto);
    }
    return r;
}

// ----------------------------- Archivos ----------------------------
bool Sistema::guardar(const char* ruta, bool registrar) {
    bool ok = guardarProyectos(proyectos, ruta);
    if (ok && registrar) {
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Datos guardados en %s", ruta);
        historial.push(mensaje);
    }
    return ok;
}

int Sistema::cargar(const char* ruta) {
    FILE* prueba = fopen(ruta, "r");
    if (prueba == nullptr) return -1;     // no existe: no se toca lo que hay en memoria
    fclose(prueba);

    // Se reemplaza todo: el historial anterior ya no corresponde a los datos nuevos.
    proyectos.vaciar();
    historial.vaciar();

    int invalidas = 0;
    int cargados = cargarProyectos(proyectos, ruta, &invalidas);
    if (cargados >= 0) {
        char mensaje[MAX_DESCRIPCION];
        snprintf(mensaje, sizeof(mensaje), "Datos cargados desde %s: %d proyecto(s)", ruta, cargados);
        historial.push(mensaje);
        if (invalidas > 0) {
            printf("Aviso: %d linea(s) invalida(s) o repetida(s) fueron ignoradas.\n", invalidas);
        }
    }
    return cargados;
}

// Datos de ejemplo para probar rapidamente todos los modulos.
Resultado Sistema::cargarDemostracion() {
    int id = 0;
    Resultado r = crearProyecto("Proyecto Demo", 1000.0, &id);
    if (r != RES_OK) return r;

    int investigacion = 0, fuentes = 0, resumen = 0, diseno = 0;
    agregarTarea(id, 0, "Investigacion", PRIORIDAD_ALTA, "2026-11-15", &investigacion);
    agregarTarea(id, investigacion, "Revisar fuentes", PRIORIDAD_MEDIA, "2026-11-05", &fuentes);
    agregarTarea(id, investigacion, "Redactar resumen", PRIORIDAD_BAJA, "", &resumen);
    agregarTarea(id, 0, "Diseno", PRIORIDAD_MEDIA, "2026-11-30", &diseno);
    agregarDependencia(id, fuentes, resumen);        // resumen necesita las fuentes revisadas
    agregarDependencia(id, investigacion, diseno);   // el diseno necesita la investigacion
    registrarGasto(id, 350.0, "Materiales", "Libros y papeleria");
    registrarGasto(id, 120.5, "Transporte", "Movilidad");
    registrarGasto(id, 400.0, "Software", "Licencia de herramientas");
    printf("Datos de demostracion cargados en el proyecto %d.\n", id);
    return RES_OK;
}
