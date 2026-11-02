# Tasks

## 1. Almacenamiento y servicio del borrador

- [ ] 1.1 Añadir la migración 6 con la tabla `casa_borrador` (D1). Verificar con un test de migraciones que la base queda en la versión 6 y que una base de la versión 5 migra sin perder datos.
- [ ] 1.2 Implementar `HouseDraftService` con reloj inyectable: `get`, `put`, `remove`, `purge_expired`, validación de clave (`nueva` o `casa:<entero>`), objeto JSON y límite de 64 KB (D2, D3). Verificar con tests: guardar y leer, `get` de uno de más de 24 h devuelve vacío y lo elimina, `put` renueva el plazo (23 h + modificación → vigente), clave inválida y tamaño excedido rechazados, `purge_expired` borra solo los vencidos.
- [ ] 1.3 Hacer que `HouseService` elimine el borrador al crear, actualizar y eliminar una casa (D2), y que el servicio purgue los vencidos al arrancar (`main.cpp`). Verificar con tests: crear con borrador `nueva` lo borra, actualizar la casa 7 borra `casa:7` pero no `nueva`, un guardado rechazado por título vacío conserva el borrador.

## 2. API

- [ ] 2.1 Registrar `GET/PUT/DELETE /api/casas/borrador/{clave}` antes de las rutas numéricas (D2) y actualizar el comentario de `routes_houses.hpp`. Verificar con tests de rutas: 404 sin borrador o caducado, 400 con clave inválida, 200 al guardar y leer, DELETE idempotente, y que `GET /api/casas` no lista nada por un borrador.

## 3. Interfaz del formulario

- [ ] 3.1 Extraer la lógica pura del borrador a `web/js/borrador.js` (serializar `{f, coordsText, values}`, aplicar un borrador ignorando ids de característica desconocidos o con formato inválido, y decidir si el formulario está sucio) con `tests/js/borrador.test.js` registrado en CTest. Verificar que el test pasa e incluye una característica eliminada y un valor de tipo equivocado.
- [ ] 3.2 Integrar en `casas.js` el guardado automático con retraso de 600 ms, el `flushDraft()` antes de salir y la restauración en `openForm` con la franja "Borrador recuperado · Descartar borrador" (D4, D5); `save()` y `discardDraft()` borran el borrador y anulan el guardado pendiente. Añadir la franja a `web/index.html` y sus estilos a `web/css/app.css`. Verificar con los tests de JS de 3.1 y con una revisión de código de que abrir y salir sin tocar nada no hace ningún `PUT`.

## 4. Volver desde características

- [ ] 4.1 Hacer que `router.js` separe `?volver=` del `sub` y lo exponga en el store, validando que empiece por `casas/` (D6). Verificar con un test de JS de la función de parseo: ruta sin parámetro, con parámetro válido, con parámetro externo (`http://...`) ignorado y con `sub` conservado.
- [ ] 4.2 Cambiar los enlaces a características del formulario para que incluyan `?volver=casas/nueva` o `?volver=casas/<id>` y ejecuten `flushDraft()` al pulsarlos. Añadir el botón "Volver a la casa" a la vista de características, visible solo con `volver` presente. Verificar con el test de JS de 4.1 y revisando que el enlace de Ajustes (`#/ajustes/caracteristicas` sin parámetro) no muestra el botón.

## 5. Verificación integrada

- [ ] 5.1 Compilar y ejecutar la suite completa (CTest) y verificar que pasa sin regresiones. Pedir al usuario que pruebe en la app: rellenar una casa nueva, ir a características, crear una, pulsar "Volver a la casa" y comprobar que los datos siguen y la nueva característica aparece; cerrar y reabrir la app y comprobar que el borrador sigue; descartar el borrador; guardar la casa y comprobar que no queda borrador.
