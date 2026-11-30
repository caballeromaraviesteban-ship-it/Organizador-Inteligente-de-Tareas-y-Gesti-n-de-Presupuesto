// =====================================================================
// Comun.h  -  Constantes, codigos de resultado y utilidades de texto
// Responsable: Mateo Silva Gamero (Integracion, Menu y Archivos)
// Se usa en todos los modulos. No depende de la STL: solo arreglos char.
// =====================================================================
#ifndef COMUN_H
#define COMUN_H

// ---------------------- Tamanos y limites ----------------------
const int    MAX_NOMBRE      = 64;    // nombres de proyectos, tareas y categorias
const int    MAX_DESCRIPCION = 160;   // descripciones de gastos y textos del historial
const int    LEN_FECHA       = 11;    // "AAAA-MM-DD" + '\0'
const double MAX_MONTO       = 1000000000.0;   // tope para presupuestos y montos

// Valor que indica "no cambiar el presupuesto" al modificar un proyecto.
const double NO_CAMBIAR_PRESUPUESTO = -1.0;

// ------------------ Resultado de las operaciones -----------------
// RES_OK debe valer 0: wasm_api.cpp devuelve -(codigo) al navegador.
enum Resultado {
    RES_OK = 0,
    RES_DATO_INVALIDO = 1,
    RES_NO_ENCONTRADO = 2,
    RES_ID_DUPLICADO = 3,
    RES_BLOQUEADA = 4,          // la tarea depende de otras sin completar
    RES_CICLO = 5,              // la dependencia formaria un ciclo
    RES_NO_REVERSIBLE = 6,      // la ultima accion no se puede deshacer
    RES_HISTORIAL_VACIO = 7
};

const char* mensajeResultado(Resultado r);

// ---------------------- Utilidades de texto ----------------------
// Copia 'origen' en 'destino' sin pasar de 'capacidad' (incluye '\0').
void copiarTexto(char* destino, const char* origen, int capacidad);

// true si el texto es nulo, vacio o solo contiene espacios.
bool textoVacio(const char* texto);

// true si 'texto' contiene el caracter 'c'.
bool textoContiene(const char* texto, char c);

// true si 'patron' aparece dentro de 'texto' sin distinguir mayusculas.
bool contieneIgnorandoMayusculas(const char* texto, const char* patron);

// Fecha vacia (sin fecha) o con formato AAAA-MM-DD y dia valido del mes.
bool fechaValida(const char* fecha);

double absoluto(double x);

#endif
