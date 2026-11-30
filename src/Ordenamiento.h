// =====================================================================
// Ordenamiento.h  -  Quicksort y busquedas sobre los gastos
// Responsable: Mia Sanchez Soto (Utilidades)
// =====================================================================
#ifndef ORDENAMIENTO_H
#define ORDENAMIENTO_H

#include "ListaGastos.h"

// Copia la lista a un arreglo dinamico (new[]). El llamador hace delete[].
// Devuelve nullptr si la lista esta vacia.
RegistroGasto* copiarGastosAArreglo(const ListaGastos& lista, int& cantidad);

void quicksortGastos(RegistroGasto* arreglo, int n, bool ascendente);

// Requiere el arreglo ordenado de forma ascendente. Devuelve el indice o -1.
int busquedaBinariaPorMonto(const RegistroGasto* arreglo, int n, double monto);

// A partir de un indice encontrado, extiende a izquierda y derecha para
// abarcar todos los gastos con el mismo monto (pueden repetirse).
void rangoMontosIguales(const RegistroGasto* arreglo, int n, int indice,
                        int& desde, int& hasta);

// Busca el texto en la categoria O en la descripcion (sin distinguir mayusculas).
// Devuelve cuantas coincidencias hubo.
int busquedaSecuencialPorTexto(const ListaGastos& lista, const char* texto,
                               bool imprimirCoincidencias);

void imprimirArregloGastos(const RegistroGasto* arreglo, int n);

#endif
