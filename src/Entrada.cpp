// Entrada.cpp - Responsable: Mateo Silva Gamero
#include "Entrada.h"
#include "Comun.h"
#include <cstdio>
#include <cstdlib>
#include <climits>

static const int TAM_BUFFER = 256;

// Lee una linea de stdin sin el salto final. Si es mas larga que el buffer,
// descarta el resto para que no se mezcle con la siguiente lectura.
static bool leerCruda(const char* mensaje, char* destino, int capacidad) {
    if (mensaje != nullptr) printf("%s", mensaje);
    fflush(stdout);
    if (fgets(destino, capacidad, stdin) == nullptr) return false;

    int largo = 0;
    while (destino[largo] != '\0') largo++;
    if (largo > 0 && destino[largo - 1] == '\n') {
        destino[--largo] = '\0';
    } else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
    if (largo > 0 && destino[largo - 1] == '\r') destino[--largo] = '\0';   // Windows
    return true;
}

// Quita espacios al inicio y al final (en el mismo arreglo).
static char* recortar(char* texto) {
    while (*texto == ' ' || *texto == '\t') texto++;
    int largo = 0;
    while (texto[largo] != '\0') largo++;
    while (largo > 0 && (texto[largo - 1] == ' ' || texto[largo - 1] == '\t')) {
        texto[--largo] = '\0';
    }
    return texto;
}

bool leerLinea(const char* mensaje, char* destino, int capacidad) {
    char buffer[TAM_BUFFER];
    if (!leerCruda(mensaje, buffer, TAM_BUFFER)) return false;
    copiarTexto(destino, recortar(buffer), capacidad);
    return true;
}

static bool convertirEntero(const char* texto, int& valor) {
    if (texto[0] == '\0') return false;
    char* fin = nullptr;
    long numero = strtol(texto, &fin, 10);
    if (*fin != '\0' || numero < INT_MIN || numero > INT_MAX) return false;
    valor = static_cast<int>(numero);
    return true;
}

static bool convertirReal(const char* texto, double& valor) {
    if (texto[0] == '\0') return false;
    char* fin = nullptr;
    double numero = strtod(texto, &fin);
    // numero == numero descarta NaN; el rango descarta infinitos.
    if (*fin != '\0' || !(numero == numero) || numero > MAX_MONTO * 10 || numero < -MAX_MONTO * 10) {
        return false;
    }
    valor = numero;
    return true;
}

bool leerEntero(const char* mensaje, int& valor) {
    char buffer[TAM_BUFFER];
    while (leerCruda(mensaje, buffer, TAM_BUFFER)) {
        if (convertirEntero(recortar(buffer), valor)) return true;
        printf("Debe ingresar un numero entero.\n");
    }
    return false;
}

bool leerEnteroEnRango(const char* mensaje, int minimo, int maximo, int& valor) {
    int numero = 0;
    while (leerEntero(mensaje, numero)) {
        if (numero >= minimo && numero <= maximo) {
            valor = numero;
            return true;
        }
        printf("Debe ingresar un valor entre %d y %d.\n", minimo, maximo);
    }
    return false;
}

bool leerReal(const char* mensaje, double& valor) {
    char buffer[TAM_BUFFER];
    while (leerCruda(mensaje, buffer, TAM_BUFFER)) {
        if (convertirReal(recortar(buffer), valor)) return true;
        printf("Debe ingresar un numero (use punto decimal, por ejemplo 150.50).\n");
    }
    return false;
}

bool leerRealOpcional(const char* mensaje, double& valor, bool& hayValor) {
    char buffer[TAM_BUFFER];
    while (leerCruda(mensaje, buffer, TAM_BUFFER)) {
        char* texto = recortar(buffer);
        if (texto[0] == '\0') {
            hayValor = false;
            return true;
        }
        if (convertirReal(texto, valor)) {
            hayValor = true;
            return true;
        }
        printf("Debe ingresar un numero o dejarlo vacio.\n");
    }
    return false;
}
