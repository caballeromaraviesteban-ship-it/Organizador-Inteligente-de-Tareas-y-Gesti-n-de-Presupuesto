// =====================================================================
// Entrada.h  -  Lectura validada desde el teclado (solo version consola)
// Responsable: Mateo Silva Gamero (Integracion, Menu y Archivos)
// Todas las funciones devuelven false solo si se termina la entrada
// (EOF / Ctrl+Z / Ctrl+D). Si el dato es invalido, lo vuelven a pedir.
// =====================================================================
#ifndef ENTRADA_H
#define ENTRADA_H

// Lee una linea completa (puede quedar vacia si el usuario pulsa Enter).
bool leerLinea(const char* mensaje, char* destino, int capacidad);

bool leerEntero(const char* mensaje, int& valor);
bool leerEnteroEnRango(const char* mensaje, int minimo, int maximo, int& valor);
bool leerReal(const char* mensaje, double& valor);

// Enter vacio -> hayValor = false (el usuario no quiere cambiar el dato).
bool leerRealOpcional(const char* mensaje, double& valor, bool& hayValor);

#endif
