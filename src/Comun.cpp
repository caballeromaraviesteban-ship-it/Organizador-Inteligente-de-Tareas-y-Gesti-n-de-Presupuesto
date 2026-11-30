// Comun.cpp - Responsable: Mateo Silva Gamero
#include "Comun.h"

const char* mensajeResultado(Resultado r) {
    switch (r) {
        case RES_OK:            return "Operacion realizada correctamente.";
        case RES_DATO_INVALIDO: return "Error: datos invalidos.";
        case RES_NO_ENCONTRADO: return "Error: no se encontro el elemento indicado.";
        case RES_ID_DUPLICADO:  return "Error: ese elemento ya existe.";
        case RES_BLOQUEADA:     return "Bloqueado: hay tareas previas (dependencias) sin completar.";
        case RES_CICLO:         return "Error: esa dependencia formaria un ciclo.";
        case RES_NO_REVERSIBLE: return "La ultima accion no se puede deshacer; solo se retiro del historial.";
        case RES_HISTORIAL_VACIO: return "El historial esta vacio.";
    }
    return "Error desconocido.";
}

void copiarTexto(char* destino, const char* origen, int capacidad) {
    if (destino == nullptr || capacidad <= 0) return;
    int i = 0;
    if (origen != nullptr) {
        while (i < capacidad - 1 && origen[i] != '\0') {
            destino[i] = origen[i];
            i++;
        }
    }
    destino[i] = '\0';
}

bool textoVacio(const char* texto) {
    if (texto == nullptr) return true;
    for (int i = 0; texto[i] != '\0'; i++) {
        if (texto[i] != ' ' && texto[i] != '\t') return false;
    }
    return true;
}

bool textoContiene(const char* texto, char c) {
    if (texto == nullptr) return false;
    for (int i = 0; texto[i] != '\0'; i++) {
        if (texto[i] == c) return true;
    }
    return false;
}

static char minuscula(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

bool contieneIgnorandoMayusculas(const char* texto, const char* patron) {
    if (texto == nullptr || patron == nullptr) return false;
    if (patron[0] == '\0') return true;
    for (int i = 0; texto[i] != '\0'; i++) {
        int j = 0;
        while (patron[j] != '\0' && texto[i + j] != '\0' &&
               minuscula(texto[i + j]) == minuscula(patron[j])) {
            j++;
        }
        if (patron[j] == '\0') return true;
    }
    return false;
}

static bool esDigito(char c) { return c >= '0' && c <= '9'; }

bool fechaValida(const char* fecha) {
    if (fecha == nullptr || fecha[0] == '\0') return true;   // tarea sin fecha

    // Formato exacto AAAA-MM-DD (10 caracteres).
    for (int i = 0; i < 10; i++) {
        if (fecha[i] == '\0') return false;
        if (i == 4 || i == 7) {
            if (fecha[i] != '-') return false;
        } else if (!esDigito(fecha[i])) {
            return false;
        }
    }
    if (fecha[10] != '\0') return false;

    int anio = (fecha[0] - '0') * 1000 + (fecha[1] - '0') * 100 +
               (fecha[2] - '0') * 10 + (fecha[3] - '0');
    int mes = (fecha[5] - '0') * 10 + (fecha[6] - '0');
    int dia = (fecha[8] - '0') * 10 + (fecha[9] - '0');

    if (anio < 1900 || mes < 1 || mes > 12 || dia < 1) return false;

    int diasMes[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool bisiesto = (anio % 4 == 0 && anio % 100 != 0) || (anio % 400 == 0);
    int maximo = diasMes[mes - 1];
    if (mes == 2 && bisiesto) maximo = 29;
    return dia <= maximo;
}

double absoluto(double x) {
    return x < 0.0 ? -x : x;
}
