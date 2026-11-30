// Persistencia.cpp - Responsable: Mateo Silva Gamero
#include "Persistencia.h"
#include <cstdio>
#include <cstdlib>
#include <climits>

static const int MAX_CAMPOS = 8;
static const int TAM_LINEA = 512;

// ------------------------------ Guardar ------------------------------

// Recorrido en preorden: se escribe la tarea y luego sus subtareas.
static bool guardarTareas(FILE* archivo, int idProyecto, const NodeTarea* nodo, int idPadre) {
    bool correcto = true;
    for (; nodo != nullptr; nodo = nodo->siguienteHermano) {
        if (fprintf(archivo, "T|%d|%d|%d|%s|%d|%d|%s\n", idProyecto, nodo->id, idPadre,
                    nodo->nombre, static_cast<int>(nodo->prioridad),
                    static_cast<int>(nodo->estado), nodo->fechaLimite) < 0) {
            correcto = false;
        }
        if (!guardarTareas(archivo, idProyecto, nodo->primerHijo, nodo->id)) correcto = false;
    }
    return correcto;
}

bool guardarProyectos(const ListaProyectos& lista, const char* ruta) {
    FILE* archivo = fopen(ruta, "w");
    if (archivo == nullptr) return false;

    bool correcto = true;
    for (const NodeProyecto* p = lista.primero(); p != nullptr; p = p->siguiente) {
        if (fprintf(archivo, "P|%d|%s|%.2f\n", p->id, p->nombre, p->presupuestoInicial) < 0) {
            correcto = false;
        }
        if (!guardarTareas(archivo, p->id, p->tareas.raiz(), 0)) correcto = false;

        for (const NodeGasto* g = p->gastos.primero(); g != nullptr; g = g->siguiente) {
            if (fprintf(archivo, "G|%d|%d|%.2f|%s|%s\n", p->id, g->datos.id, g->datos.monto,
                        g->datos.categoria, g->datos.descripcion) < 0) {
                correcto = false;
            }
        }
        for (const NodoVertice* v = p->dependencias.primero(); v != nullptr; v = v->siguiente) {
            for (const NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
                if (fprintf(archivo, "D|%d|%d|%d\n", p->id, v->id, a->destino) < 0) {
                    correcto = false;
                }
            }
        }
    }
    if (fclose(archivo) != 0) correcto = false;
    return correcto;
}

// ------------------------------ Cargar -------------------------------

// Separa 'linea' por '|' (modifica la linea). Devuelve la cantidad de campos.
static int dividirCampos(char* linea, char** campos, int maximo) {
    int cantidad = 0;
    campos[cantidad++] = linea;
    for (int i = 0; linea[i] != '\0'; i++) {
        if (linea[i] == '|') {
            if (cantidad == maximo) return maximo + 1;   // demasiados campos
            linea[i] = '\0';
            campos[cantidad++] = linea + i + 1;
        }
    }
    return cantidad;
}

static bool aEntero(const char* texto, int& valor) {
    char* fin = nullptr;
    long numero = strtol(texto, &fin, 10);
    if (fin == texto || *fin != '\0' || numero < INT_MIN || numero > INT_MAX) return false;
    valor = static_cast<int>(numero);
    return true;
}

static bool aReal(const char* texto, double& valor) {
    char* fin = nullptr;
    double numero = strtod(texto, &fin);
    if (fin == texto || *fin != '\0') return false;
    valor = numero;
    return true;
}

// Procesa una linea ya dividida. Devuelve true si se aplico correctamente.
static bool procesarRegistro(ListaProyectos& lista, char** c, int n, int& cargados) {
    char tipo = c[0][0];
    if (c[0][1] != '\0') tipo = '?';

    if (tipo == 'P' && n == 4) {
        int id = 0;
        double presupuesto = 0.0;
        if (!aEntero(c[1], id) || !aReal(c[3], presupuesto)) return false;
        if (lista.crear(id, c[2], presupuesto) != RES_OK) return false;
        cargados++;
        return true;
    }

    int idProyecto = 0;
    if (n < 2 || !aEntero(c[1], idProyecto)) return false;
    NodeProyecto* proyecto = lista.buscar(idProyecto);
    if (proyecto == nullptr) return false;

    if (tipo == 'T' && n == 8) {
        int id = 0, padre = 0, prioridad = 0, estado = 0;
        if (!aEntero(c[2], id) || !aEntero(c[3], padre) || !aEntero(c[5], prioridad) ||
            !aEntero(c[6], estado)) return false;
        if (prioridad < 0 || prioridad > 2 || estado < 0 || estado > 2) return false;
        return proyecto->tareas.agregarConId(id, padre, c[4], static_cast<PrioridadTarea>(prioridad),
                                             static_cast<EstadoTarea>(estado), c[7]) == RES_OK;
    }
    if (tipo == 'G' && n == 6) {
        int id = 0;
        double monto = 0.0;
        if (!aEntero(c[2], id) || !aReal(c[3], monto)) return false;
        return proyecto->gastos.registrarConId(id, monto, c[4], c[5]) == RES_OK;
    }
    if (tipo == 'D' && n == 4) {
        int origen = 0, destino = 0;
        if (!aEntero(c[2], origen) || !aEntero(c[3], destino)) return false;
        return proyecto->dependencias.agregarDependencia(origen, destino, proyecto->tareas) == RES_OK;
    }
    return false;
}

int cargarProyectos(ListaProyectos& lista, const char* ruta, int* lineasInvalidas) {
    if (lineasInvalidas != nullptr) *lineasInvalidas = 0;
    FILE* archivo = fopen(ruta, "r");
    if (archivo == nullptr) return -1;

    int cargados = 0;
    int invalidas = 0;
    char linea[TAM_LINEA];

    while (fgets(linea, TAM_LINEA, archivo) != nullptr) {
        int largo = 0;
        while (linea[largo] != '\0') largo++;
        while (largo > 0 && (linea[largo - 1] == '\n' || linea[largo - 1] == '\r')) {
            linea[--largo] = '\0';
        }
        if (largo == 0) continue;                    // linea en blanco

        char* campos[MAX_CAMPOS];
        int n = dividirCampos(linea, campos, MAX_CAMPOS);
        bool correcto = false;

        if (n == 3 && campos[0][0] >= '0' && campos[0][0] <= '9') {
            // Formato antiguo (Entregable 2): id|nombre|presupuesto
            int id = 0;
            double presupuesto = 0.0;
            if (aEntero(campos[0], id) && aReal(campos[2], presupuesto) &&
                lista.crear(id, campos[1], presupuesto) == RES_OK) {
                cargados++;
                correcto = true;
            }
        } else if (n <= MAX_CAMPOS) {
            correcto = procesarRegistro(lista, campos, n, cargados);
        }
        if (!correcto) invalidas++;
    }
    fclose(archivo);
    if (lineasInvalidas != nullptr) *lineasInvalidas = invalidas;
    return cargados;
}
