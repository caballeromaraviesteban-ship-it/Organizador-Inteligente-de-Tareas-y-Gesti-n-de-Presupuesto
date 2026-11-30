// Menu.cpp - Responsable: Mateo Silva Gamero
#include "Menu.h"
#include "Entrada.h"
#include "Persistencia.h"
#include <cstdio>

static void mostrarResultado(Resultado r) {
    printf("%s\n", mensajeResultado(r));
}

static void imprimirMenu() {
    printf("\n============ ORGANIZADOR DE TAREAS Y PRESUPUESTO ============\n");
    printf(" PROYECTOS (lista doble)        TAREAS (arbol N-ario)\n");
    printf("  1. Crear proyecto              6. Agregar tarea / subtarea\n");
    printf("  2. Modificar proyecto          7. Cambiar estado de una tarea\n");
    printf("  3. Eliminar proyecto           8. Eliminar tarea (y subtareas)\n");
    printf("  4. Listar proyectos            9. Ver arbol de tareas\n");
    printf("  5. Buscar proyecto por ID     10. Ver progreso del proyecto\n");
    printf(" DEPENDENCIAS (grafo)           GASTOS (lista simple)\n");
    printf(" 11. Agregar dependencia        14. Registrar gasto\n");
    printf(" 12. Quitar dependencia         15. Eliminar gasto\n");
    printf(" 13. Ver dependencias           16. Ver gastos y presupuesto\n");
    printf(" UTILIDADES                     ARCHIVOS\n");
    printf(" 17. Ordenar gastos (Quicksort) 21. Guardar datos\n");
    printf(" 18. Buscar gastos              22. Cargar datos\n");
    printf(" 19. Ver historial (pila)       23. Cargar datos de demostracion\n");
    printf(" 20. Deshacer ultima accion      0. Salir\n");
    printf("==============================================================\n");
}

// ----------------------------- Proyectos -----------------------------
static void opCrearProyecto(Sistema& sistema) {
    char nombre[MAX_NOMBRE];
    double presupuesto = 0.0;
    if (!leerLinea("Nombre: ", nombre, MAX_NOMBRE)) return;
    if (!leerReal("Presupuesto inicial: ", presupuesto)) return;
    int id = 0;
    Resultado r = sistema.crearProyecto(nombre, presupuesto, &id);
    mostrarResultado(r);
    if (r == RES_OK) printf("ID asignado al proyecto: %d\n", id);
}

static void opModificarProyecto(Sistema& sistema) {
    int id = 0;
    char nombre[MAX_NOMBRE];
    double presupuesto = NO_CAMBIAR_PRESUPUESTO;
    bool hayPresupuesto = false;
    if (!leerEntero("ID del proyecto a modificar: ", id)) return;
    if (!leerLinea("Nuevo nombre (Enter = sin cambio): ", nombre, MAX_NOMBRE)) return;
    if (!leerRealOpcional("Nuevo presupuesto (Enter = sin cambio): ", presupuesto, hayPresupuesto)) return;
    if (hayPresupuesto && presupuesto < 0.0) {
        printf("Error: el presupuesto no puede ser negativo.\n");
        return;
    }
    if (!hayPresupuesto) presupuesto = NO_CAMBIAR_PRESUPUESTO;
    if (textoVacio(nombre) && !hayPresupuesto) {
        printf("No se indico ningun cambio.\n");
        return;
    }
    mostrarResultado(sistema.modificarProyecto(id, nombre, presupuesto));
}

static void opEliminarProyecto(Sistema& sistema) {
    int id = 0, confirmar = 2;
    if (!leerEntero("ID del proyecto a eliminar: ", id)) return;
    if (!leerEnteroEnRango("Se borraran sus tareas, gastos y dependencias. 1) Si  2) No: ",
                           1, 2, confirmar)) return;
    if (confirmar == 1) mostrarResultado(sistema.eliminarProyecto(id));
}

static void opListarProyectos(const Sistema& sistema) {
    int orden = 1;
    if (!leerEnteroEnRango("Orden: 1) inicio a fin  2) fin a inicio: ", 1, 2, orden)) return;
    sistema.listarProyectos(orden == 1);
}

static void opBuscarProyecto(const Sistema& sistema) {
    int id = 0;
    if (!leerEntero("ID del proyecto: ", id)) return;
    Resultado r = sistema.mostrarProyecto(id);
    if (r != RES_OK) mostrarResultado(r);
}

// ------------------------------ Tareas -------------------------------
static void opAgregarTarea(Sistema& sistema) {
    int idProyecto = 0, idPadre = 0, prioridad = 2;
    char nombre[MAX_NOMBRE];
    char fecha[32];
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEntero("ID de la tarea padre (0 = tarea de primer nivel): ", idPadre)) return;
    if (!leerLinea("Nombre de la tarea: ", nombre, MAX_NOMBRE)) return;
    if (!leerEnteroEnRango("Prioridad: 1) Alta  2) Media  3) Baja: ", 1, 3, prioridad)) return;
    if (!leerLinea("Fecha limite AAAA-MM-DD (Enter = sin fecha): ", fecha, static_cast<int>(sizeof(fecha)))) return;

    int idNueva = 0;
    Resultado r = sistema.agregarTarea(idProyecto, idPadre, nombre,
                                       static_cast<PrioridadTarea>(prioridad - 1), fecha, &idNueva);
    mostrarResultado(r);
    if (r == RES_OK) printf("ID asignado a la tarea: %d\n", idNueva);
}

static void opCambiarEstado(Sistema& sistema) {
    int idProyecto = 0, idTarea = 0, estado = 1;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEntero("ID de la tarea: ", idTarea)) return;
    if (!leerEnteroEnRango("Estado: 1) Pendiente  2) En progreso  3) Completada: ", 1, 3, estado)) return;
    mostrarResultado(sistema.cambiarEstadoTarea(idProyecto, idTarea,
                                                static_cast<EstadoTarea>(estado - 1)));
}

static void opEliminarTarea(Sistema& sistema) {
    int idProyecto = 0, idTarea = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEntero("ID de la tarea a eliminar: ", idTarea)) return;
    mostrarResultado(sistema.eliminarTarea(idProyecto, idTarea));
}

static void opVerArbol(const Sistema& sistema) {
    int idProyecto = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    Resultado r = sistema.imprimirArbol(idProyecto);
    if (r != RES_OK) mostrarResultado(r);
}

static void opProgreso(const Sistema& sistema) {
    int idProyecto = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    Resultado r = sistema.mostrarProgreso(idProyecto);
    if (r != RES_OK) mostrarResultado(r);
}

// --------------------------- Dependencias ----------------------------
static void opAgregarDependencia(Sistema& sistema) {
    int idProyecto = 0, origen = 0, destino = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEntero("ID de la tarea PREVIA (la que se debe terminar primero): ", origen)) return;
    if (!leerEntero("ID de la tarea que DEPENDE de ella: ", destino)) return;
    mostrarResultado(sistema.agregarDependencia(idProyecto, origen, destino));
}

static void opQuitarDependencia(Sistema& sistema) {
    int idProyecto = 0, origen = 0, destino = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEntero("ID de la tarea previa: ", origen)) return;
    if (!leerEntero("ID de la tarea dependiente: ", destino)) return;
    mostrarResultado(sistema.quitarDependencia(idProyecto, origen, destino));
}

static void opVerDependencias(const Sistema& sistema) {
    int idProyecto = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    Resultado r = sistema.mostrarDependencias(idProyecto);
    if (r != RES_OK) mostrarResultado(r);
}

// ------------------------------ Gastos -------------------------------
static void opRegistrarGasto(Sistema& sistema) {
    int idProyecto = 0;
    double monto = 0.0;
    char categoria[MAX_NOMBRE];
    char descripcion[MAX_DESCRIPCION];
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerReal("Monto (mayor que 0): ", monto)) return;
    if (!leerLinea("Categoria: ", categoria, MAX_NOMBRE)) return;
    if (!leerLinea("Descripcion: ", descripcion, MAX_DESCRIPCION)) return;
    mostrarResultado(sistema.registrarGasto(idProyecto, monto, categoria, descripcion));
}

static void opEliminarGasto(Sistema& sistema) {
    int idProyecto = 0, idGasto = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEntero("ID del gasto a eliminar: ", idGasto)) return;
    mostrarResultado(sistema.eliminarGasto(idProyecto, idGasto));
}

static void opVerGastos(const Sistema& sistema) {
    int idProyecto = 0;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    Resultado r = sistema.mostrarGastos(idProyecto);
    if (r != RES_OK) {
        mostrarResultado(r);
        return;
    }
    printf("\n");
    sistema.mostrarResumenPresupuesto(idProyecto);
}

// ----------------------------- Utilidades ----------------------------
static void opOrdenarGastos(const Sistema& sistema) {
    int idProyecto = 0, orden = 1;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEnteroEnRango("Orden: 1) ascendente  2) descendente: ", 1, 2, orden)) return;
    Resultado r = sistema.ordenarGastos(idProyecto, orden == 1);
    if (r != RES_OK) mostrarResultado(r);
}

static void opBuscarGastos(const Sistema& sistema) {
    int idProyecto = 0, tipo = 1;
    if (!leerEntero("ID del proyecto: ", idProyecto)) return;
    if (!leerEnteroEnRango("Buscar por: 1) texto en categoria/descripcion (secuencial)  "
                           "2) monto exacto (binaria): ", 1, 2, tipo)) return;
    Resultado r = RES_OK;
    if (tipo == 1) {
        char texto[MAX_NOMBRE];
        if (!leerLinea("Texto a buscar: ", texto, MAX_NOMBRE)) return;
        r = sistema.buscarGastosPorTexto(idProyecto, texto);
    } else {
        double monto = 0.0;
        if (!leerReal("Monto exacto: ", monto)) return;
        r = sistema.buscarGastoPorMonto(idProyecto, monto);
    }
    if (r != RES_OK) mostrarResultado(r);
}

static void opDeshacer(Sistema& sistema) {
    Resultado r = sistema.deshacer();
    if (r == RES_HISTORIAL_VACIO || r == RES_BLOQUEADA) mostrarResultado(r);
}

// ------------------------------ Archivos -----------------------------
static void opGuardar(Sistema& sistema) {
    if (sistema.guardar(RUTA_PROYECTOS_DEFECTO)) {
        printf("Datos guardados en %s\n", RUTA_PROYECTOS_DEFECTO);
    } else {
        printf("Error: no se pudo escribir %s\n", RUTA_PROYECTOS_DEFECTO);
    }
}

static void opCargar(Sistema& sistema) {
    int confirmar = 2;
    if (!leerEnteroEnRango("Se reemplazaran los datos actuales por los del archivo. 1) Si  2) No: ",
                           1, 2, confirmar)) return;
    if (confirmar != 1) return;
    int cargados = sistema.cargar(RUTA_PROYECTOS_DEFECTO);
    if (cargados < 0) {
        printf("No existe el archivo %s\n", RUTA_PROYECTOS_DEFECTO);
    } else {
        printf("Se cargaron %d proyecto(s) desde %s\n", cargados, RUTA_PROYECTOS_DEFECTO);
    }
}

static void opDemostracion(Sistema& sistema) {
    Resultado r = sistema.cargarDemostracion();
    if (r != RES_OK) mostrarResultado(r);
}

void ejecutarMenu(Sistema& sistema) {
    bool salir = false;
    while (!salir) {
        imprimirMenu();
        int opcion = 0;
        if (!leerEntero("Opcion: ", opcion)) break;       // fin de la entrada

        switch (opcion) {
            case 1:  opCrearProyecto(sistema);      break;
            case 2:  opModificarProyecto(sistema);  break;
            case 3:  opEliminarProyecto(sistema);   break;
            case 4:  opListarProyectos(sistema);    break;
            case 5:  opBuscarProyecto(sistema);     break;
            case 6:  opAgregarTarea(sistema);       break;
            case 7:  opCambiarEstado(sistema);      break;
            case 8:  opEliminarTarea(sistema);      break;
            case 9:  opVerArbol(sistema);           break;
            case 10: opProgreso(sistema);           break;
            case 11: opAgregarDependencia(sistema); break;
            case 12: opQuitarDependencia(sistema);  break;
            case 13: opVerDependencias(sistema);    break;
            case 14: opRegistrarGasto(sistema);     break;
            case 15: opEliminarGasto(sistema);      break;
            case 16: opVerGastos(sistema);          break;
            case 17: opOrdenarGastos(sistema);      break;
            case 18: opBuscarGastos(sistema);       break;
            case 19: sistema.mostrarHistorial();    break;
            case 20: opDeshacer(sistema);           break;
            case 21: opGuardar(sistema);            break;
            case 22: opCargar(sistema);             break;
            case 23: opDemostracion(sistema);       break;
            case 0:  salir = true;                  break;
            default: printf("Opcion no valida.\n"); break;
        }
    }
}
