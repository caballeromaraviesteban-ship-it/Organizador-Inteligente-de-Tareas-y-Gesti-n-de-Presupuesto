// =====================================================================
// ui.js - Interfaz web del Organizador (Grupo 8)
// Este archivo se carga ANTES que organizador.js (lo genera Emscripten).
// JavaScript nunca toca los punteros de C++: solo llama a las funciones
// ed_* de wasm_api.cpp y dibuja el JSON que ellas devuelven.
// =====================================================================

var RUTA = 'proyectos.txt';                    // archivo del sistema de archivos virtual
var CLAVE_LOCAL = 'organizador-grupo8-datos';  // clave en localStorage
var salidaC = [];                              // lo que C++ imprime con printf
var api = null;

var estado = {
  proyecto: 0,         // ID del proyecto seleccionado (0 = ninguno)
  adelante: 1,         // recorrido de la lista doble: 1 inicio->fin, 0 fin->inicio
  ordenGastos: 0,      // 0 registro, 1 ascendente, 2 descendente
  busqueda: null       // ultimo resultado de busqueda
};

// Emscripten lee este objeto al arrancar.
var Module = {
  print: function (texto) { salidaC.push(texto); console.log(texto); },
  printErr: function (texto) { console.warn(texto); },
  onRuntimeInitialized: function () { iniciarApp(); }
};

// ----------------------------- Utilidades -----------------------------
function $(id) { return document.getElementById(id); }

function escapar(texto) {
  return String(texto).replace(/[&<>"']/g, function (c) {
    return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
  });
}

function soles(n) { return 'S/ ' + Number(n).toFixed(2); }

var TEXTO_ESTADO = { 1: 'Pendiente', 2: 'En progreso', 3: 'Completada' };
var TEXTO_PRIORIDAD = { 1: 'Alta', 2: 'Media', 3: 'Baja' };
var TEXTO_PRESUPUESTO = {
  ok: '✓ Dentro del presupuesto',
  alerta: '⚠ Se alcanzó el 80 % del presupuesto',
  excedido: '⛔ Presupuesto excedido'
};

function mostrarAviso(texto, tipo) {
  var caja = $('aviso');
  caja.textContent = texto;
  caja.className = 'aviso ' + (tipo || '');
}

function leerJSON(texto) {
  try { return JSON.parse(texto); } catch (e) { console.error('JSON invalido:', texto); return null; }
}

// Ejecuta una funcion de C++, muestra el resultado y vuelve a dibujar.
function ejecutar(funcion, textoExito) {
  salidaC = [];
  var r = funcion();
  var extra = salidaC.length ? '\n' + salidaC.join('\n') : '';
  if (typeof r === 'number' && r < 0) {
    var tipo = (r === -6 || r === -7) ? 'alerta' : 'error';   // no reversible / historial vacio
    mostrarAviso(api.mensaje(r) + extra, tipo);
  } else {
    var hayAlerta = /ALERTA|AVISO/.test(extra);
    mostrarAviso((textoExito || 'Listo.') + extra, hayAlerta ? 'alerta' : 'ok');
  }
  autoguardar();
  dibujar();
  return r;
}

// --------------------- Persistencia en el navegador ---------------------
// Persistencia.cpp escribe proyectos.txt en el sistema de archivos virtual
// de Emscripten (en memoria). Aqui copiamos ese texto a localStorage.
function autoguardar() {
  try {
    api.guardar(0);                                          // 0 = no anotar en el historial
    var texto = Module.FS.readFile(RUTA, { encoding: 'utf8' });
    localStorage.setItem(CLAVE_LOCAL, texto);
  } catch (e) {
    console.warn('No se pudo guardar en localStorage:', e);
  }
}

function restaurarGuardado() {
  try {
    var texto = localStorage.getItem(CLAVE_LOCAL);
    if (texto) {
      Module.FS.writeFile(RUTA, texto);
      api.cargar();
    }
  } catch (e) {
    console.warn('No se pudo leer localStorage:', e);
  }
}

// ------------------------------- Inicio -------------------------------
function iniciarApp() {
  var c = Module.cwrap;
  api = {
    iniciar:           c('ed_iniciar', null, []),
    mensaje:           c('ed_mensaje', 'string', ['number']),
    crearProyecto:     c('ed_crear_proyecto', 'number', ['string', 'number']),
    modificarProyecto: c('ed_modificar_proyecto', 'number', ['number', 'string', 'number', 'number']),
    eliminarProyecto:  c('ed_eliminar_proyecto', 'number', ['number']),
    agregarTarea:      c('ed_agregar_tarea', 'number', ['number', 'number', 'string', 'number', 'string']),
    cambiarEstado:     c('ed_cambiar_estado_tarea', 'number', ['number', 'number', 'number']),
    eliminarTarea:     c('ed_eliminar_tarea', 'number', ['number', 'number']),
    agregarDep:        c('ed_agregar_dependencia', 'number', ['number', 'number', 'number']),
    quitarDep:         c('ed_quitar_dependencia', 'number', ['number', 'number', 'number']),
    registrarGasto:    c('ed_registrar_gasto', 'number', ['number', 'number', 'string', 'string']),
    eliminarGasto:     c('ed_eliminar_gasto', 'number', ['number', 'number']),
    deshacer:          c('ed_deshacer', 'number', []),
    guardar:           c('ed_guardar', 'number', ['number']),
    cargar:            c('ed_cargar', 'number', []),
    cargarDemo:        c('ed_cargar_demo', 'number', []),
    jsonProyectos:     c('ed_json_proyectos', 'string', ['number']),
    jsonArbol:         c('ed_json_arbol_y_grafo', 'string', ['number']),
    jsonGastos:        c('ed_json_gastos', 'string', ['number', 'number']),
    buscarTexto:       c('ed_json_buscar_texto', 'string', ['number', 'string']),
    buscarMonto:       c('ed_json_buscar_monto', 'string', ['number', 'number']),
    jsonHistorial:     c('ed_json_historial', 'string', [])
  };

  api.iniciar();
  restaurarGuardado();
  salidaC = [];
  conectarEventos();
  dibujar();
  $('estado-carga').textContent = 'WebAssembly listo';
  $('estado-carga').className = 'estado-carga listo';
}

// Si organizador.js no se pudo cargar (por ejemplo, abriendo el archivo con doble clic).
window.addEventListener('load', function () {
  setTimeout(function () {
    if (api === null) {
      $('estado-carga').textContent = 'No se cargó WebAssembly: abra la página desde un servidor (ver guía).';
      $('estado-carga').className = 'estado-carga error';
    }
  }, 4000);
});

// ------------------------------- Dibujo -------------------------------
function dibujar() {
  var proyectos = leerJSON(api.jsonProyectos(estado.adelante)) || [];
  var existe = proyectos.some(function (p) { return p.id === estado.proyecto; });
  if (!existe) estado.proyecto = proyectos.length ? proyectos[0].id : 0;

  dibujarProyectos(proyectos);
  var detalle = estado.proyecto ? leerJSON(api.jsonArbol(estado.proyecto)) : null;
  dibujarCentro(detalle);
  dibujarDerecha(detalle);
  dibujarHistorial();
}

function htmlBarraPresupuesto(p) {
  var ancho = Math.min(100, p.porcentajeGastado);
  return '<div class="barra" role="img" aria-label="Gastado ' + p.porcentajeGastado.toFixed(1) + ' %">' +
         '<div class="relleno ' + p.estadoPresupuesto + '" style="width:' + ancho + '%"></div></div>' +
         '<div class="estado-pres ' + p.estadoPresupuesto + '">' + TEXTO_PRESUPUESTO[p.estadoPresupuesto] +
         ' (' + p.porcentajeGastado.toFixed(1) + ' %)</div>';
}

function dibujarProyectos(proyectos) {
  var lista = $('lista-proyectos');
  if (!proyectos.length) {
    lista.innerHTML = '<div class="vacio">Todavía no hay proyectos.</div>';
  } else {
    lista.innerHTML = proyectos.map(function (p) {
      return '<button type="button" class="tarjeta' + (p.id === estado.proyecto ? ' seleccionada' : '') +
             '" data-proyecto="' + p.id + '">' +
             '<div class="tarjeta-cab"><strong>' + escapar(p.nombre) + '</strong><span class="tid">#' + p.id + '</span></div>' +
             '<div class="meta">' + soles(p.gastado) + ' de ' + soles(p.presupuesto) + ' · ' +
             p.completadas + '/' + p.tareas + ' tareas · ' + p.dependencias + ' dependencias</div>' +
             htmlBarraPresupuesto(p) + '</button>';
    }).join('');
  }
  $('orden-adelante').classList.toggle('activo', estado.adelante === 1);
  $('orden-atras').classList.toggle('activo', estado.adelante === 0);

  var seleccionado = proyectos.filter(function (p) { return p.id === estado.proyecto; })[0];
  $('editar-proyecto').classList.toggle('oculto', !seleccionado);
  if (seleccionado && document.activeElement !== $('e-nombre') && document.activeElement !== $('e-presupuesto')) {
    $('e-nombre').value = seleccionado.nombre;
    $('e-presupuesto').value = seleccionado.presupuesto.toFixed(2);
  }
}

function opcionesTareas(tareas, conNinguna) {
  var html = conNinguna ? '<option value="0">— Ninguna (tarea principal) —</option>' : '';
  return html + tareas.map(function (t) {
    return '<option value="' + t.id + '">' + '  '.repeat(t.nivel) + '#' + t.id + ' ' + escapar(t.nombre) + '</option>';
  }).join('');
}

function dibujarCentro(d) {
  $('sin-proyecto-centro').classList.toggle('oculto', !!d);
  $('contenido-centro').classList.toggle('oculto', !d);
  if (!d) { $('titulo-proyecto').firstChild.textContent = 'Tareas '; return; }

  $('titulo-proyecto').firstChild.textContent = 'Tareas de «' + d.nombre + '» ';
  $('progreso-valor').textContent = d.progreso.toFixed(1) + ' %';
  $('progreso-barra').style.width = d.progreso + '%';

  var porId = {};
  d.tareas.forEach(function (t) { porId[t.id] = t; });

  var padreElegido = $('t-padre').value;
  $('t-padre').innerHTML = opcionesTareas(d.tareas, true);
  if (porId[padreElegido]) $('t-padre').value = padreElegido;
  $('d-origen').innerHTML = opcionesTareas(d.tareas, false);
  $('d-destino').innerHTML = opcionesTareas(d.tareas, false);

  if (!d.tareas.length) {
    $('arbol').innerHTML = '<li class="vacio">Este proyecto aún no tiene tareas.</li>';
  } else {
    $('arbol').innerHTML = d.tareas.map(function (t) {
      var deps = t.dependeDe.map(function (id) {
        var previa = porId[id];
        var lista = previa && previa.estado === 3 ? ' ✓' : '';
        return '<span class="chip dep">Depende de #' + id + lista + '</span>';
      }).join('');
      var candado = t.bloqueada ? '<span class="chip bloqueo">🔒 Bloqueada</span>' : '';
      var opciones = [1, 2, 3].map(function (e) {
        var desactivar = t.bloqueada && e !== 1 && e !== t.estado ? ' disabled' : '';
        return '<option value="' + e + '"' + (e === t.estado ? ' selected' : '') + desactivar + '>' + TEXTO_ESTADO[e] + '</option>';
      }).join('');
      return '<li style="--nivel:' + t.nivel + '" class="' + (t.nivel > 0 ? 'hijo' : '') + '">' +
             '<div class="tarea e' + t.estado + '">' +
             '<div class="tarea-cab"><span class="tid">#' + t.id + '</span><strong>' + escapar(t.nombre) + '</strong>' +
             '<span class="chip p' + t.prioridad + '">' + TEXTO_PRIORIDAD[t.prioridad] + '</span>' +
             '<span class="chip">' + (t.fecha ? escapar(t.fecha) : 'sin fecha') + '</span>' + candado + deps + '</div>' +
             '<div class="tarea-pie"><label>Estado <select data-estado-tarea="' + t.id + '" aria-label="Estado de la tarea ' + t.id + '">' +
             opciones + '</select></label>' +
             '<button type="button" class="btn chico peligro" data-eliminar-tarea="' + t.id + '">Eliminar (con subtareas)</button></div>' +
             '</div></li>';
    }).join('');
  }

  $('lista-dep').innerHTML = d.dependencias.length ? d.dependencias.map(function (a) {
    var o = porId[a.origen], de = porId[a.destino];
    return '<li><span>#' + a.origen + ' ' + escapar(o ? o.nombre : '?') + ' → #' + a.destino + ' ' +
           escapar(de ? de.nombre : '?') + '</span><button type="button" class="btn chico" data-quitar-dep="' +
           a.origen + ',' + a.destino + '">Quitar</button></li>';
  }).join('') : '<li>No hay dependencias. Ejemplo: «Comprar materiales → Armado».</li>';
}

function filasGastos(gastos, conBorrar) {
  if (!gastos.length) return '<tr><td colspan="5">Sin gastos.</td></tr>';
  return gastos.map(function (g) {
    return '<tr><td>' + g.id + '</td><td class="num">' + soles(g.monto) + '</td><td>' + escapar(g.categoria) +
           '</td><td>' + escapar(g.descripcion) + '</td><td>' +
           (conBorrar ? '<button type="button" class="btn chico peligro" data-eliminar-gasto="' + g.id + '">Eliminar</button>' : '') +
           '</td></tr>';
  }).join('');
}

function dibujarDerecha(d) {
  $('sin-proyecto-derecha').classList.toggle('oculto', !!d);
  $('contenido-derecha').classList.toggle('oculto', !d);
  if (!d) return;

  var g = leerJSON(api.jsonGastos(estado.proyecto, estado.ordenGastos));
  if (!g) return;
  $('resumen-presupuesto').innerHTML =
    '<div class="dato"><span>Presupuesto</span><strong>' + soles(g.presupuesto) + '</strong></div>' +
    '<div class="dato"><span>Gastado</span><strong>' + soles(g.gastado) + '</strong></div>' +
    '<div class="dato"><span>Restante</span><strong>' + soles(g.restante) + '</strong></div>' +
    '<div class="completo">' + htmlBarraPresupuesto(g) + '</div>';
  $('tabla-gastos').innerHTML = filasGastos(g.gastos, true);

  document.querySelectorAll('[data-orden]').forEach(function (b) {
    b.classList.toggle('activo', Number(b.getAttribute('data-orden')) === estado.ordenGastos);
  });

  if (estado.busqueda) {
    $('resultado-busqueda').innerHTML = '<p><strong>' + escapar(estado.busqueda.titulo) + '</strong> — ' +
      estado.busqueda.gastos.length + ' resultado(s)</p><table class="tabla"><tbody>' +
      filasGastos(estado.busqueda.gastos, false) + '</tbody></table>';
  } else {
    $('resultado-busqueda').innerHTML = '';
  }
}

function dibujarHistorial() {
  var h = leerJSON(api.jsonHistorial()) || [];
  $('lista-historial').innerHTML = h.length ? h.map(function (a, i) {
    return '<li>' + escapar(a.texto) + (i === 0 ? '<span class="tope">tope</span>' : '') +
           (a.reversible ? '' : ' <span class="no-rev">(no reversible)</span>') + '</li>';
  }).join('') : '<li>El historial está vacío.</li>';
  $('btn-deshacer').disabled = h.length === 0;
}

// ------------------------------- Eventos -------------------------------
function conectarEventos() {
  $('form-proyecto').addEventListener('submit', function (ev) {
    ev.preventDefault();
    var r = ejecutar(function () {
      return api.crearProyecto($('p-nombre').value.trim(), Number($('p-presupuesto').value));
    }, 'Proyecto creado.');
    if (r > 0) { estado.proyecto = r; estado.busqueda = null; $('form-proyecto').reset(); dibujar(); }
  });

  $('orden-adelante').addEventListener('click', function () { estado.adelante = 1; dibujar(); });
  $('orden-atras').addEventListener('click', function () { estado.adelante = 0; dibujar(); });

  $('lista-proyectos').addEventListener('click', function (ev) {
    var tarjeta = ev.target.closest('[data-proyecto]');
    if (!tarjeta) return;
    estado.proyecto = Number(tarjeta.getAttribute('data-proyecto'));
    estado.busqueda = null;
    dibujar();
  });

  $('form-editar').addEventListener('submit', function (ev) {
    ev.preventDefault();
    var texto = $('e-presupuesto').value;
    ejecutar(function () {
      return api.modificarProyecto(estado.proyecto, $('e-nombre').value.trim(),
                                   texto === '' ? 0 : Number(texto), texto === '' ? 0 : 1);
    }, 'Proyecto modificado.');
  });

  $('form-tarea').addEventListener('submit', function (ev) {
    ev.preventDefault();
    var r = ejecutar(function () {
      return api.agregarTarea(estado.proyecto, Number($('t-padre').value), $('t-nombre').value.trim(),
                              Number($('t-prioridad').value), $('t-fecha').value);   // <input type=date> da AAAA-MM-DD
    }, 'Tarea agregada.');
    if (r > 0) { $('t-nombre').value = ''; $('t-fecha').value = ''; }
  });

  $('arbol').addEventListener('change', function (ev) {
    var id = ev.target.getAttribute('data-estado-tarea');
    if (!id) return;
    ejecutar(function () {
      return api.cambiarEstado(estado.proyecto, Number(id), Number(ev.target.value));
    }, 'Estado actualizado.');
  });

  $('arbol').addEventListener('click', function (ev) {
    var id = ev.target.getAttribute('data-eliminar-tarea');
    if (!id || !confirm('¿Eliminar la tarea #' + id + ' y todas sus subtareas?')) return;
    ejecutar(function () { return api.eliminarTarea(estado.proyecto, Number(id)); }, 'Tarea eliminada.');
  });

  $('form-dep').addEventListener('submit', function (ev) {
    ev.preventDefault();
    ejecutar(function () {
      return api.agregarDep(estado.proyecto, Number($('d-origen').value), Number($('d-destino').value));
    }, 'Dependencia agregada.');
  });

  $('lista-dep').addEventListener('click', function (ev) {
    var par = ev.target.getAttribute('data-quitar-dep');
    if (!par) return;
    var ids = par.split(',').map(Number);
    ejecutar(function () { return api.quitarDep(estado.proyecto, ids[0], ids[1]); }, 'Dependencia quitada.');
  });

  $('form-gasto').addEventListener('submit', function (ev) {
    ev.preventDefault();
    var r = ejecutar(function () {
      return api.registrarGasto(estado.proyecto, Number($('g-monto').value), $('g-categoria').value.trim(),
                                $('g-descripcion').value.trim());
    }, 'Gasto registrado.');
    if (r > 0) $('form-gasto').reset();
  });

  $('tabla-gastos').addEventListener('click', function (ev) {
    var id = ev.target.getAttribute('data-eliminar-gasto');
    if (!id) return;
    ejecutar(function () { return api.eliminarGasto(estado.proyecto, Number(id)); }, 'Gasto eliminado.');
  });

  document.querySelectorAll('[data-orden]').forEach(function (b) {
    b.addEventListener('click', function () { estado.ordenGastos = Number(b.getAttribute('data-orden')); dibujar(); });
  });

  $('form-buscar-texto').addEventListener('submit', function (ev) {
    ev.preventDefault();
    var texto = $('b-texto').value.trim();
    estado.busqueda = { titulo: 'Búsqueda secuencial de «' + texto + '»',
                        gastos: leerJSON(api.buscarTexto(estado.proyecto, texto)) || [] };
    dibujar();
  });

  $('form-buscar-monto').addEventListener('submit', function (ev) {
    ev.preventDefault();
    var monto = Number($('b-monto').value);
    estado.busqueda = { titulo: 'Búsqueda binaria de ' + soles(monto) + ' (tras Quicksort)',
                        gastos: leerJSON(api.buscarMonto(estado.proyecto, monto)) || [] };
    dibujar();
  });

  $('btn-deshacer').addEventListener('click', function () {
    ejecutar(function () { return api.deshacer(); }, 'Se deshizo la última acción.');
  });

  $('btn-demo').addEventListener('click', function () {
    var r = ejecutar(function () { return api.cargarDemo(); }, 'Datos de demostración cargados.');
    if (r === 0) {
      var lista = leerJSON(api.jsonProyectos(1)) || [];
      if (lista.length) { estado.proyecto = lista[lista.length - 1].id; dibujar(); }
    }
  });

  $('btn-exportar').addEventListener('click', function () {
    api.guardar(1);
    var texto = Module.FS.readFile(RUTA, { encoding: 'utf8' });
    var enlace = document.createElement('a');
    enlace.href = URL.createObjectURL(new Blob([texto], { type: 'text/plain' }));
    enlace.download = 'proyectos.txt';
    enlace.click();
    URL.revokeObjectURL(enlace.href);
    mostrarAviso('Se descargó proyectos.txt', 'ok');
    autoguardar();
    dibujar();
  });

  $('archivo-importar').addEventListener('change', function (ev) {
    var archivo = ev.target.files[0];
    if (!archivo) return;
    archivo.text().then(function (texto) {
      Module.FS.writeFile(RUTA, texto);
      ejecutar(function () { return api.cargar(); }, 'Archivo importado.');
      ev.target.value = '';
    });
  });

  $('btn-borrar-todo').addEventListener('click', function () {
    if (!confirm('¿Borrar todos los proyectos de este navegador?')) return;
    Module.FS.writeFile(RUTA, '');
    ejecutar(function () { return api.cargar(); }, 'Se borraron todos los datos.');
  });
}
