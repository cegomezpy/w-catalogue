# Tasks

## 1. Datos y resolución

- [x] 1.1 Crear `templates/distribuciones.json`, su carga y validación (`DistributionCatalog`) y `GET /api/distribuciones`. Verificar con tests: carga de las 5 distribuciones, JSON inválido con error claro y respuesta de la API.
- [x] 1.2 Añadir la migración 6 (`distribucion`, `fotos`) y cambiar `write_houses` a upsert más borrado de las casas que salen (D2). Verificar con un test que reordenar un catálogo conserva `distribucion` y `fotos`, y con la suite actual de documentos en verde.
- [x] 1.3 Implementar `resolve_photo_slots` (D4). Verificar con tests de cada escenario: automática con 0, 1, 2, 3 y 5 fotos; foto elegida eliminada; repetidas; "Mosaico de 4" con 3 fotos → "Principal + 2"; distribución desconocida → automática.

## 2. API y contexto

- [x] 2.1 Implementar `PUT /api/documentos/{id}/casas/{casa_id}/fotos` con su validación, y `fotos_eleccion` y `fotos_efectivas` en `GET /api/documentos/{id}` (D3). Verificar con tests HTTP: elección válida, casa ajena al documento (404), foto de otra casa (400), foto repetida (400), demasiadas fotos (400) y `null`, que vacía la elección.
- [x] 2.2 Usar `resolve_photo_slots` en `DocumentContextBuilder`, eliminar `kFlyerPhotosPerHouse` y `kCatalogPhotosPerHouse` y copiar a `assets/` solo las fotos resueltas. Verificar con un test de exportación: "Principal + 2" sobre una casa de 10 fotos deja exactamente 3 fotos en `assets/fotos/`.

## 3. Plantillas

- [x] 3.1 Hacer que `_fotos.html` dibuje un `.hueco` por foto resuelta con `data-distribucion` y añadir a `base.css` las rejillas de las 5 distribuciones en los 3 formatos (D1). Verificar con un test de render que "Principal + 2" produce 3 `.hueco` con la principal primero.
- [x] 3.2 Exportar el flyer del usuario con cada distribución en los 3 formatos y revisar los PDF con Read: la principal es la mayor, no hay huecos vacíos y las fotos de la tira son legibles. Anotar aquí si hace falta ajustar la regla automática (riesgo de D5). _Revisado con capturas de Edge headless (no hay `pdftoppm` para leer los PDF): la tira de `principal-3` mide ~265×215 px en 4:5 y se lee bien; la regla automática no necesita ajuste._

## 4. Interfaz

- [x] 4.1 Añadir al editor la sección "Fotos" por casa, con los esquemas de distribución, los huecos con miniatura, la tira de fotos con las usadas atenuadas y el guardado inmediato con refresco de la vista previa (D5). Verificar con el usuario: elegir "Principal + 2" con fotos concretas en el flyer, comprobar la vista previa, volver a "Automática" y comprobar que en un catálogo con la misma casa no cambia nada.
