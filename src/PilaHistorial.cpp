// PilaHistorial.cpp - Responsable: Mia Sanchez Soto
#include "PilaHistorial.h"
#include <cstdio>

DatosAccion crearAccion(TipoAccion tipo, const char* texto, int idProyecto,
                        int idElemento, int idExtra) {
    DatosAccion a;
    copiarTexto(a.texto, texto, MAX_DESCRIPCION);
    a.tipo = tipo;
    a.idProyecto = idProyecto;
    a.idElemento = idElemento;
    a.idExtra = idExtra;
    a.estadoAnterior = 0;
    a.presupuestoAnterior = 0.0;
    a.nombreAnterior[0] = '\0';
    return a;
}

PilaHistorial::PilaHistorial() : tope(nullptr), numAcciones(0) {}

PilaHistorial::~PilaHistorial() {
    vaciar();
}

void PilaHistorial::vaciar() {
    while (tope != nullptr) {
        NodeAccion* temporal = tope;
        tope = tope->siguiente;
        delete temporal;
    }
    numAcciones = 0;
}

bool PilaHistorial::push(const char* texto) {
    return push(crearAccion(ACCION_INFORMATIVA, texto, 0));
}

bool PilaHistorial::push(const DatosAccion& accion) {
    if (textoVacio(accion.texto)) return false;
    NodeAccion* nuevo = new NodeAccion;
    nuevo->datos = accion;
    nuevo->siguiente = tope;
    tope = nuevo;
    numAcciones++;
    return true;
}

bool PilaHistorial::pop(DatosAccion& destino) {
    if (tope == nullptr) return false;
    NodeAccion* temporal = tope;
    destino = temporal->datos;
    tope = tope->siguiente;
    delete temporal;
    numAcciones--;
    return true;
}

bool PilaHistorial::pop(char* destino, int capacidad) {
    DatosAccion datos;
    if (!pop(datos)) return false;
    copiarTexto(destino, datos.texto, capacidad);
    return true;
}

bool PilaHistorial::peek(DatosAccion& destino) const {
    if (tope == nullptr) return false;
    destino = tope->datos;
    return true;
}

bool PilaHistorial::peek(char* destino, int capacidad) const {
    if (tope == nullptr) return false;
    copiarTexto(destino, tope->datos.texto, capacidad);
    return true;
}

bool PilaHistorial::vacia() const { return tope == nullptr; }
int PilaHistorial::tamano() const { return numAcciones; }
const NodeAccion* PilaHistorial::primero() const { return tope; }

void PilaHistorial::imprimir() const {
    if (tope == nullptr) {
        printf("(el historial esta vacio)\n");
        return;
    }
    printf("--- Historial de acciones (mas reciente primero) ---\n");
    int posicion = numAcciones;
    for (const NodeAccion* n = tope; n != nullptr; n = n->siguiente) {
        printf("%3d. %s%s\n", posicion--, n->datos.texto,
               n->datos.tipo == ACCION_INFORMATIVA ? "" : "  (reversible)");
    }
}
