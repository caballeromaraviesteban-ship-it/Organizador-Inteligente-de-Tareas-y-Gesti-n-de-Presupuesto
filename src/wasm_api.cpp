// =====================================================================
// wasm_api.cpp  -  Puente entre C++ y JavaScript (WebAssembly)
// Responsable: Mateo Silva Gamero (Integracion, Menu y Archivos)
//
// Reemplaza a main.cpp/Menu.cpp/Entrada.cpp al compilar con Emscripten.
// - Funciones de ACCION: reciben tipos simples (int, double, const char*)
//   y devuelven un int: >= 0 = OK (o el ID creado), negativo = -(Resultado).
// - Funciones de LECTURA (ed_json_*): recorren las estructuras y devuelven
//   un texto JSON. El texto vive en un buffer interno y es valido hasta la
//   siguiente llamada; cwrap(..., 'string', ...) lo copia de inmediato.
// - Lo que el nucleo imprime con printf aparece en Module.print (JS).
// Con g++ normal este archivo tambien compila (sirve para probarlo).
// =====================================================================
#include <cstdio>
#include "Sistema.h"
#include "Ordenamiento.h"
#include "Persistencia.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define ED_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define ED_EXPORT
#endif

// --------------------- Buffer de texto dinamico ----------------------
// Arreglo de char que crece duplicando su capacidad (sin std::string).
class BufferTexto {
public:
    BufferTexto() : datos(nullptr), largo(0), capacidad(0) { reservar(1024); }
    ~BufferTexto() { delete[] datos; }

    void limpiar() { largo = 0; datos[0] = '\0'; }
    const char* texto() const { return datos; }

    void agregar(const char* s) {
        for (int i = 0; s[i] != '\0'; i++) agregarCaracter(s[i]);
    }
    void agregarCaracter(char c) {
        if (largo + 2 > capacidad) reservar(capacidad * 2);
        datos[largo++] = c;
        datos[largo] = '\0';
    }
    void agregarEntero(int n) {
        char tmp[32];
        snprintf(tmp, sizeof(tmp), "%d", n);
        agregar(tmp);
    }
    void agregarReal(double x) {
        char tmp[64];
        snprintf(tmp, sizeof(tmp), "%.2f", x);
        agregar(tmp);
    }
    // Texto entre comillas, escapando los caracteres especiales de JSON.
    void agregarCadena(const char* s) {
        agregarCaracter('"');
        for (int i = 0; s != nullptr && s[i] != '\0'; i++) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c == '"' || c == '\\') {
                agregarCaracter('\\');
                agregarCaracter(static_cast<char>(c));
            } else if (c < 0x20) {
                char tmp[8];
                snprintf(tmp, sizeof(tmp), "\\u%04x", c);
                agregar(tmp);
            } else {
                agregarCaracter(static_cast<char>(c));
            }
        }
        agregarCaracter('"');
    }
    // Agrega  "clave":
    void clave(const char* nombre) {
        agregarCadena(nombre);
        agregarCaracter(':');
    }

private:
    char* datos;
    int largo;
    int capacidad;

    void reservar(int nueva) {
        char* otro = new char[nueva];
        for (int i = 0; i < largo; i++) otro[i] = datos[i];
        otro[largo] = '\0';
        delete[] datos;
        datos = otro;
        capacidad = nueva;
    }
    BufferTexto(const BufferTexto&);
    BufferTexto& operator=(const BufferTexto&);
};

static Sistema* g_sistema = nullptr;
static BufferTexto* g_json = nullptr;

static int codigo(Resultado r) {
    return -static_cast<int>(r);
}

static const NodeProyecto* proyectoPorId(int id) {
    if (g_sistema == nullptr) return nullptr;
    return g_sistema->obtenerProyectos().buscar(id);
}

static const char* textoEstadoPresupuesto(EstadoPresupuesto e) {
    if (e == PRESUPUESTO_EXCEDIDO) return "excedido";
    if (e == PRESUPUESTO_ALERTA) return "alerta";
    return "ok";
}

static void jsonGasto(BufferTexto& b, const RegistroGasto& g) {
    b.agregarCaracter('{');
    b.clave("id");          b.agregarEntero(g.id);        b.agregarCaracter(',');
    b.clave("monto");       b.agregarReal(g.monto);       b.agregarCaracter(',');
    b.clave("categoria");   b.agregarCadena(g.categoria); b.agregarCaracter(',');
    b.clave("descripcion"); b.agregarCadena(g.descripcion);
    b.agregarCaracter('}');
}

static void jsonArregloGastos(BufferTexto& b, const RegistroGasto* arreglo, int desde, int hasta) {
    b.agregarCaracter('[');
    for (int i = desde; i <= hasta; i++) {
        if (i > desde) b.agregarCaracter(',');
        jsonGasto(b, arreglo[i]);
    }
    b.agregarCaracter(']');
}

// Resumen del presupuesto (lo usan varias funciones JSON).
static void jsonResumen(BufferTexto& b, const NodeProyecto* p) {
    double gastado = p->gastos.total();
    double porcentaje = p->presupuestoInicial > 0.0 ? gastado * 100.0 / p->presupuestoInicial
                                                    : (gastado > 0.0 ? 100.0 : 0.0);
    b.clave("presupuesto"); b.agregarReal(p->presupuestoInicial); b.agregarCaracter(',');
    b.clave("gastado");     b.agregarReal(gastado);               b.agregarCaracter(',');
    b.clave("restante");    b.agregarReal(p->gastos.disponible(p->presupuestoInicial)); b.agregarCaracter(',');
    b.clave("porcentajeGastado"); b.agregarReal(porcentaje);      b.agregarCaracter(',');
    b.clave("estadoPresupuesto");
    b.agregarCadena(textoEstadoPresupuesto(p->gastos.evaluar(p->presupuestoInicial)));
}

// Recorrido en preorden del arbol: cada tarea lleva su padre, su nivel,
// los IDs de sus prerrequisitos (grafo) y si esta bloqueada.
static void jsonTareas(BufferTexto& b, const NodeProyecto* p, const NodeTarea* nodo,
                       int idPadre, int nivel, bool& primera) {
    for (; nodo != nullptr; nodo = nodo->siguienteHermano) {
        if (!primera) b.agregarCaracter(',');
        primera = false;
        b.agregarCaracter('{');
        b.clave("id");        b.agregarEntero(nodo->id);                         b.agregarCaracter(',');
        b.clave("padre");     b.agregarEntero(idPadre);                          b.agregarCaracter(',');
        b.clave("nivel");     b.agregarEntero(nivel);                            b.agregarCaracter(',');
        b.clave("nombre");    b.agregarCadena(nodo->nombre);                     b.agregarCaracter(',');
        b.clave("prioridad"); b.agregarEntero(static_cast<int>(nodo->prioridad) + 1); b.agregarCaracter(',');
        b.clave("estado");    b.agregarEntero(static_cast<int>(nodo->estado) + 1);    b.agregarCaracter(',');
        b.clave("fecha");     b.agregarCadena(nodo->fechaLimite);                b.agregarCaracter(',');
        b.clave("dependeDe"); b.agregarCaracter('[');
        bool primeraDep = true;
        for (const NodoVertice* v = p->dependencias.primero(); v != nullptr; v = v->siguiente) {
            for (const NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
                if (a->destino == nodo->id) {
                    if (!primeraDep) b.agregarCaracter(',');
                    primeraDep = false;
                    b.agregarEntero(v->id);
                }
            }
        }
        b.agregarCaracter(']'); b.agregarCaracter(',');
        b.clave("bloqueada");
        b.agregar(p->dependencias.puedeIniciarTarea(nodo->id, p->tareas, false) ? "false" : "true");
        b.agregarCaracter('}');
        jsonTareas(b, p, nodo->primerHijo, nodo->id, nivel + 1, primera);
    }
}

extern "C" {

// ------------------------------ Ciclo de vida ------------------------------
ED_EXPORT void ed_iniciar() {
    if (g_sistema == nullptr) g_sistema = new Sistema();
    if (g_json == nullptr) g_json = new BufferTexto();
}

ED_EXPORT void ed_cerrar() {
    delete g_sistema;
    g_sistema = nullptr;
    delete g_json;
    g_json = nullptr;
}

ED_EXPORT const char* ed_mensaje(int codigoNegativo) {
    return mensajeResultado(static_cast<Resultado>(-codigoNegativo));
}

// -------------------------------- Proyectos --------------------------------
// Devuelve el ID del proyecto creado (> 0) o un codigo negativo.
ED_EXPORT int ed_crear_proyecto(const char* nombre, double presupuesto) {
    if (g_sistema == nullptr) return -99;
    int id = 0;
    Resultado r = g_sistema->crearProyecto(nombre, presupuesto, &id);
    return (r == RES_OK) ? id : codigo(r);
}

// cambiarPresupuesto = 0 -> se conserva el presupuesto actual.
ED_EXPORT int ed_modificar_proyecto(int id, const char* nombre, double presupuesto,
                                    int cambiarPresupuesto) {
    if (g_sistema == nullptr) return -99;
    if (cambiarPresupuesto != 0 && presupuesto < 0.0) return codigo(RES_DATO_INVALIDO);
    return codigo(g_sistema->modificarProyecto(id, nombre,
                  cambiarPresupuesto != 0 ? presupuesto : NO_CAMBIAR_PRESUPUESTO));
}

ED_EXPORT int ed_eliminar_proyecto(int id) {
    if (g_sistema == nullptr) return -99;
    return codigo(g_sistema->eliminarProyecto(id));
}

// --------------------------------- Tareas ----------------------------------
// prioridad: 1 alta, 2 media, 3 baja. Devuelve el ID de la tarea (> 0) o un codigo negativo.
ED_EXPORT int ed_agregar_tarea(int idProyecto, int idPadre, const char* nombre,
                               int prioridad, const char* fecha) {
    if (g_sistema == nullptr) return -99;
    if (prioridad < 1 || prioridad > 3) return codigo(RES_DATO_INVALIDO);
    int idNuevo = 0;
    Resultado r = g_sistema->agregarTarea(idProyecto, idPadre, nombre,
                                          static_cast<PrioridadTarea>(prioridad - 1), fecha, &idNuevo);
    return (r == RES_OK) ? idNuevo : codigo(r);
}

// estado: 1 pendiente, 2 en progreso, 3 completada.
ED_EXPORT int ed_cambiar_estado_tarea(int idProyecto, int idTarea, int estado) {
    if (g_sistema == nullptr) return -99;
    if (estado < 1 || estado > 3) return codigo(RES_DATO_INVALIDO);
    return codigo(g_sistema->cambiarEstadoTarea(idProyecto, idTarea,
                                                static_cast<EstadoTarea>(estado - 1)));
}

ED_EXPORT int ed_eliminar_tarea(int idProyecto, int idTarea) {
    if (g_sistema == nullptr) return -99;
    return codigo(g_sistema->eliminarTarea(idProyecto, idTarea));
}

// ------------------------------ Dependencias -------------------------------
ED_EXPORT int ed_agregar_dependencia(int idProyecto, int idOrigen, int idDestino) {
    if (g_sistema == nullptr) return -99;
    return codigo(g_sistema->agregarDependencia(idProyecto, idOrigen, idDestino));
}

ED_EXPORT int ed_quitar_dependencia(int idProyecto, int idOrigen, int idDestino) {
    if (g_sistema == nullptr) return -99;
    return codigo(g_sistema->quitarDependencia(idProyecto, idOrigen, idDestino));
}

// --------------------------------- Gastos ----------------------------------
// Devuelve el ID del gasto (> 0) o un codigo negativo.
ED_EXPORT int ed_registrar_gasto(int idProyecto, double monto, const char* categoria,
                                 const char* descripcion) {
    if (g_sistema == nullptr) return -99;
    int id = 0;
    Resultado r = g_sistema->registrarGasto(idProyecto, monto, categoria, descripcion, &id);
    return (r == RES_OK) ? id : codigo(r);
}

ED_EXPORT int ed_eliminar_gasto(int idProyecto, int idGasto) {
    if (g_sistema == nullptr) return -99;
    return codigo(g_sistema->eliminarGasto(idProyecto, idGasto));
}

// -------------------------- Historial y archivos ---------------------------
ED_EXPORT int ed_deshacer() {
    if (g_sistema == nullptr) return -99;
    return codigo(g_sistema->deshacer());
}

// registrar = 0 para el autoguardado (no llena el historial).
ED_EXPORT int ed_guardar(int registrar) {
    if (g_sistema == nullptr) return -99;
    return g_sistema->guardar(RUTA_PROYECTOS_DEFECTO, registrar != 0) ? 0 : -98;
}

// Devuelve la cantidad de proyectos cargados, o -1 si no hay archivo.
ED_EXPORT int ed_cargar() {
    if (g_sistema == nullptr) return -99;
    return g_sistema->cargar(RUTA_PROYECTOS_DEFECTO);
}

ED_EXPORT int ed_cargar_demo() {
    if (g_sistema == nullptr) return -99;
    return codigo(g_sistema->cargarDemostracion());
}

// --------------------------- Lecturas en JSON ------------------------------
// [{"id":1,"nombre":"...","presupuesto":..,"gastado":..,"restante":..,
//   "porcentajeGastado":..,"estadoPresupuesto":"ok|alerta|excedido",
//   "tareas":n,"completadas":n,"progreso":..,"gastos":n,"dependencias":n}, ...]
// adelante = 1 recorre de cabeza a cola; 0 de cola a cabeza (lista doble).
ED_EXPORT const char* ed_json_proyectos(int adelante) {
    if (g_sistema == nullptr || g_json == nullptr) return "[]";
    BufferTexto& b = *g_json;
    b.limpiar();
    b.agregarCaracter('[');

    const NodeProyecto* inicio = g_sistema->obtenerProyectos().primero();
    if (adelante == 0) {
        while (inicio != nullptr && inicio->siguiente != nullptr) inicio = inicio->siguiente;
    }
    bool primero = true;
    for (const NodeProyecto* p = inicio; p != nullptr;
         p = (adelante != 0) ? p->siguiente : p->anterior) {
        if (!primero) b.agregarCaracter(',');
        primero = false;
        b.agregarCaracter('{');
        b.clave("id");     b.agregarEntero(p->id);     b.agregarCaracter(',');
        b.clave("nombre"); b.agregarCadena(p->nombre); b.agregarCaracter(',');
        jsonResumen(b, p);                              b.agregarCaracter(',');
        b.clave("tareas");      b.agregarEntero(p->tareas.cantidad());          b.agregarCaracter(',');
        b.clave("completadas"); b.agregarEntero(p->tareas.contarCompletadas()); b.agregarCaracter(',');
        b.clave("progreso");    b.agregarReal(p->tareas.porcentajeProgreso());  b.agregarCaracter(',');
        b.clave("gastos");      b.agregarEntero(p->gastos.cantidad());          b.agregarCaracter(',');
        b.clave("dependencias"); b.agregarEntero(p->dependencias.cantidadAristas());
        b.agregarCaracter('}');
    }
    b.agregarCaracter(']');
    return b.texto();
}

// {"id":..,"nombre":..,(resumen),"progreso":..,
//  "tareas":[{id,padre,nivel,nombre,prioridad,estado,fecha,dependeDe:[..],bloqueada}],
//  "dependencias":[{"origen":a,"destino":b}]}   o  null si no existe.
ED_EXPORT const char* ed_json_arbol_y_grafo(int idProyecto) {
    const NodeProyecto* p = proyectoPorId(idProyecto);
    if (p == nullptr || g_json == nullptr) return "null";
    BufferTexto& b = *g_json;
    b.limpiar();
    b.agregarCaracter('{');
    b.clave("id");       b.agregarEntero(p->id);                         b.agregarCaracter(',');
    b.clave("nombre");   b.agregarCadena(p->nombre);                     b.agregarCaracter(',');
    jsonResumen(b, p);                                                    b.agregarCaracter(',');
    b.clave("progreso"); b.agregarReal(p->tareas.porcentajeProgreso());  b.agregarCaracter(',');
    b.clave("tareas");   b.agregarCaracter('[');
    bool primera = true;
    jsonTareas(b, p, p->tareas.raiz(), 0, 0, primera);
    b.agregarCaracter(']'); b.agregarCaracter(',');
    b.clave("dependencias"); b.agregarCaracter('[');
    bool primeraArista = true;
    for (const NodoVertice* v = p->dependencias.primero(); v != nullptr; v = v->siguiente) {
        for (const NodoArista* a = v->adyacentes; a != nullptr; a = a->siguiente) {
            if (!primeraArista) b.agregarCaracter(',');
            primeraArista = false;
            b.agregarCaracter('{');
            b.clave("origen");  b.agregarEntero(v->id);      b.agregarCaracter(',');
            b.clave("destino"); b.agregarEntero(a->destino);
            b.agregarCaracter('}');
        }
    }
    b.agregar("]}");
    return b.texto();
}

// orden: 0 = orden de registro (lista), 1 = ascendente, 2 = descendente (Quicksort).
// {(resumen),"gastos":[...]}
ED_EXPORT const char* ed_json_gastos(int idProyecto, int orden) {
    const NodeProyecto* p = proyectoPorId(idProyecto);
    if (p == nullptr || g_json == nullptr) return "null";
    BufferTexto& b = *g_json;
    b.limpiar();
    b.agregarCaracter('{');
    jsonResumen(b, p);
    b.agregarCaracter(',');
    b.clave("gastos");

    int n = 0;
    RegistroGasto* arreglo = copiarGastosAArreglo(p->gastos, n);
    if (orden == 1 || orden == 2) quicksortGastos(arreglo, n, orden == 1);
    jsonArregloGastos(b, arreglo, 0, n - 1);
    delete[] arreglo;
    b.agregarCaracter('}');
    return b.texto();
}

// Busqueda secuencial por texto (categoria o descripcion): [gastos...]
ED_EXPORT const char* ed_json_buscar_texto(int idProyecto, const char* texto) {
    const NodeProyecto* p = proyectoPorId(idProyecto);
    if (p == nullptr || g_json == nullptr || textoVacio(texto)) return "[]";
    BufferTexto& b = *g_json;
    b.limpiar();
    b.agregarCaracter('[');
    bool primero = true;
    for (const NodeGasto* n = p->gastos.primero(); n != nullptr; n = n->siguiente) {
        if (contieneIgnorandoMayusculas(n->datos.categoria, texto) ||
            contieneIgnorandoMayusculas(n->datos.descripcion, texto)) {
            if (!primero) b.agregarCaracter(',');
            primero = false;
            jsonGasto(b, n->datos);
        }
    }
    b.agregarCaracter(']');
    return b.texto();
}

// Busqueda binaria por monto exacto (ordena antes con Quicksort): [gastos...]
ED_EXPORT const char* ed_json_buscar_monto(int idProyecto, double monto) {
    const NodeProyecto* p = proyectoPorId(idProyecto);
    if (p == nullptr || g_json == nullptr) return "[]";
    BufferTexto& b = *g_json;
    b.limpiar();

    int n = 0;
    RegistroGasto* arreglo = copiarGastosAArreglo(p->gastos, n);
    quicksortGastos(arreglo, n, true);
    int indice = busquedaBinariaPorMonto(arreglo, n, monto);
    if (indice < 0) {
        b.agregar("[]");
    } else {
        int desde = indice, hasta = indice;
        rangoMontosIguales(arreglo, n, indice, desde, hasta);
        jsonArregloGastos(b, arreglo, desde, hasta);
    }
    delete[] arreglo;
    return b.texto();
}

// Recorre la pila desde el tope: [{"texto":"...","reversible":true}, ...]
ED_EXPORT const char* ed_json_historial() {
    if (g_sistema == nullptr || g_json == nullptr) return "[]";
    BufferTexto& b = *g_json;
    b.limpiar();
    b.agregarCaracter('[');
    bool primero = true;
    for (const NodeAccion* n = g_sistema->obtenerHistorial().primero(); n != nullptr; n = n->siguiente) {
        if (!primero) b.agregarCaracter(',');
        primero = false;
        b.agregarCaracter('{');
        b.clave("texto");      b.agregarCadena(n->datos.texto); b.agregarCaracter(',');
        b.clave("reversible"); b.agregar(n->datos.tipo == ACCION_INFORMATIVA ? "false" : "true");
        b.agregarCaracter('}');
    }
    b.agregarCaracter(']');
    return b.texto();
}

}  // extern "C"
