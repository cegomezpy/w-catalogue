# Design

## Context

Ver `proposal.md` (Why). Estado actual:
- `casasPage.openForm(id)` (`web/js/casas.js`) reinicia siempre `f`, `values` y `coordsText`. Cada vez que el router vuelve a `#/casas/nueva` se pierde lo escrito.
- El servidor escucha en un puerto distinto en cada ejecución, así que `localStorage` no sirve para una persistencia de 24 h.
- Las fotos solo se pueden subir con la casa guardada (`id != null`), por lo que no entran en el borrador.
- El router por hash toma todo lo que sigue a la sección como `sub`, así que un parámetro en el hash se mezclaría con la ruta.
- Las migraciones están en `src/db/migrations.cpp` (la última es la 5) y las rutas de casas en `src/http/routes_houses.cpp`.

## Goals / Non-Goals

**Goals**
- Que ninguna salida del formulario pierda datos, y que la caducidad funcione entre ejecuciones.
- Un botón claro para volver desde características.

**Non-Goals**
- Borradores de documentos, ajustes o fotos.
- Varios borradores simultáneos por casa, o una lista de borradores.
- Avisos al cerrar la ventana o confirmaciones al salir.

## Decisions

### D1. Borrador en el servidor, en SQLite
Tabla `casa_borrador (clave TEXT PRIMARY KEY, datos TEXT NOT NULL, modificado TEXT NOT NULL)` en una migración nueva (6). La clave es `nueva` o `casa:<id>`; `datos` es el JSON del formulario; `modificado` es UTC ISO-8601.
- *Alternativa descartada: `localStorage`/`sessionStorage`.* El origen cambia con el puerto, así que no sobrevive entre ejecuciones y la caducidad no tendría sentido.
- *Alternativa descartada: una casa real con estado "borrador".* Contaminaría la lista, los documentos y los filtros, y exigiría un título que el usuario aún no ha escrito.
- Sin clave foránea a `casa`: al borrar una casa se elimina su borrador desde el servicio, y la caducidad cubre cualquier resto.

### D2. API
- `GET /api/casas/borrador/{clave}` → `{datos, modificado}` o 404 si no existe o caducó (y lo elimina).
- `PUT /api/casas/borrador/{clave}` con `{datos}` → guarda y renueva `modificado`.
- `DELETE /api/casas/borrador/{clave}` → lo elimina (idempotente).
- Se registran antes de las rutas `/api/casas/(\d+)` para no chocar. `clave` solo admite `nueva` o `casa:<entero>`; otra cosa es 400.
- Un servicio `HouseDraftService` valida que `datos` sea un objeto y limita su tamaño (64 KB). Recibe un reloj inyectable para probar la caducidad.
- `POST /api/casas` y `PUT /api/casas/{id}` eliminan el borrador correspondiente en la misma transacción que el guardado. `DELETE /api/casas/{id}` elimina el de `casa:<id>`.

### D2b. Lista de borradores
`GET /api/casas/borradores` devuelve `[{clave, titulo, modificado}]` de los vigentes (más reciente primero). La lista de casas los muestra en una sección aparte sobre la tabla (oculta si hay búsqueda o filtro), con "Eliminar borrador". No son casas: `GET /api/casas` no cambia.

### D3. Caducidad perezosa más limpieza al arrancar
El plazo es el ajuste `general.borradorHoras` (entero 1–8760, por defecto 24). Un borrador está caducado si `now - modificado > plazo`; el cambio del ajuste se aplica a los borradores existentes en la siguiente lectura. Se comprueba al leer (`GET` lo elimina y responde 404) y se borran todos los vencidos al arrancar y en cada `PUT`. No hay temporizador: una aplicación cerrada no necesita limpiar nada hasta que se abra.

### D4. Guardado automático en el cliente
- `casasPage` mantiene `dirty`. Los cambios en `f`, `coordsText` y `values` lo activan (`x-effect` o `$watch`) y programan un `PUT` con retraso de 600 ms, igual que `refreshBadges`.
- Un formulario recién abierto o recién restaurado no es `dirty`, de modo que abrirlo y salir sin tocar nada no crea borrador.
- Antes de salir se vacía el retraso pendiente: los enlaces que dejan el formulario ejecutan `flushDraft()` antes de navegar, y `hashchange` lo hace como respaldo (con `fetch` `keepalive`).
- Se guarda `{f, coordsText, values}` con los valores por id de característica.
- `save()` con éxito y `discardDraft()` borran el borrador y anulan cualquier guardado pendiente para que no lo resucite.

### D5. Restauración
`openForm` carga primero la casa (o el formulario vacío) y después consulta el borrador; si existe y es vigente, lo superpone y muestra la franja "Borrador recuperado · Descartar borrador". Los ids de característica que ya no estén en el catálogo activo se ignoran. Tras restaurar, `refreshBadges()` recalcula los badges con los valores restaurados.

### D6. Botón volver, por parámetro en el hash
Los enlaces del formulario van a `#/ajustes/caracteristicas?volver=casas/nueva` (o `casas/<id>`). `router.parse` separa la parte tras `?` del `sub` y la expone como `Alpine.store('router').volver`. La vista de características muestra "Volver a la casa" cuando `volver` está presente y navega a esa ruta. Al ir en el hash, sobrevive a una recarga.
- *Alternativa descartada: estado en memoria.* Se pierde al recargar.
- *Alternativa descartada: `history.back()`.* No es fiable si el usuario recargó o entró por otro camino, y no garantiza el orden de guardado.
- `volver` solo admite rutas que empiecen por `casas/` (se valida) para no navegar a rutas arbitrarias.

## Risks / Trade-offs

- [Un `PUT` pendiente se pierde si el usuario cierra la ventana de golpe] → pérdida acotada a unos 600 ms de edición; `keepalive` en `hashchange` y `beforeunload` lo reduce.
- [Un borrador viejo pisa los datos más recientes de una casa editada desde otro sitio] → solo hay una instancia de la aplicación y la franja avisa; "Descartar borrador" restablece los datos guardados.
- [Borrador con características que cambiaron de tipo] → se valida el formato de cada valor al restaurar y se ignora el que no encaja.
- [JSON arbitrario en `datos`] → `datos` solo se devuelve al cliente como JSON; nunca se interpreta en el servidor ni se inserta como HTML.

## Migration Plan

La migración 6 solo crea una tabla; el mecanismo de migraciones ya hace copia de seguridad previa. Para revertir basta con no usar la tabla, ya que ninguna otra tabla depende de ella.
