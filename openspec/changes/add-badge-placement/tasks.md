# Tasks

## 1. Base de datos y modelo

- [x] 1.1 Migración nueva con `documento_casa.badges_modo` (`'todos'` por defecto) y prueba en `tests/test_database.cpp` de que una base anterior queda en `todos` y conserva sus datos
- [x] 1.2 Leer y exponer `badges_modo` en `DocumentService::get` y validar su valor según el tipo de documento (flyer/multicasa: `todos|recortar`; una casa: `todos|repartir`); prueba en `tests/test_documents.cpp` con valores válidos y rechazados
- [x] 1.3 Servicio y ruta `PUT /api/documentos/:id/badges` con `{modo}` aplicada a todas las casas del documento; prueba de la ruta con éxito y con modo no permitido para el tipo

## 2. Badges por página (catálogo de una casa)

- [x] 2.1 Aceptar `badges` (lista de ids enteros) en cada página dentro de `set_pages`, rechazar un id repetido en dos páginas (los ids que ya no son badges de la casa se ignoran al dibujar); pruebas en `tests/test_badge_placement.cpp` (válido, repetido, no entero)
- [x] 2.2 "Automática" conserva los `badges` por número de página y descarta los de páginas inexistentes; quitar página los devuelve a la portada; pruebas en `tests/test_documents.cpp` (conserva, menos páginas, quitar página)

## 3. Contexto de plantilla

- [x] 3.1 `for_format` aplica `max_badges` solo en modo `recortar`; en el resto `badges_restantes = 0`; pruebas en `tests/test_document_context.cpp` con 14 badges en los tres formatos y en los tres modos
- [x] 3.2 En modo `repartir`, la portada recibe los badges no asignados y cada página de fotos los suyos, sin repetir ninguno; en `todos` las páginas de fotos reciben lista vacía; pruebas en `tests/test_document_context.cpp` (reparto, sin repeticiones, id obsoleto ignorado)

## 4. Plantillas y ajuste de página

- [x] 4.1 `_pagina_fotos.html` incluye `_badges.html` y `.badges` lleva `data-modo`; prueba en `tests/test_document_render.cpp` de que la página 2 muestra sus badges asignados y ninguno de la portada
- [x] 4.2 `_fin.html` y `base.css`: fuera de `recortar` el ajuste no oculta badges (acorta descripción, la oculta y reduce `--badge-escala` hasta 0,7); `recortar` queda como hoy; prueba en `tests/test_document_render.cpp` de que no hay "+N" en `todos` y sí en `recortar`, y comprobación visual con 14 badges largos en los tres formatos

## 5. Interfaz

- [x] 5.1 Selector de modo de badges en el editor del documento (opciones según tipo) en `web/js/documentos.js`, con la vista previa actualizada al cambiar; prueba JS del cambio de modo y de las opciones por tipo
- [x] 5.2 En modo "Repartir", asignación de badges por página en `web/js/paginas-casa.js` (chips por página, los no asignados marcados "En portada", asignar quita de la otra página); pruebas JS de que un badge no queda en dos páginas

## 6. Integración y especificación

- [ ] 6.1 Ejecutar toda la suite (C++ y JS) y revisar a mano la vista previa y el PDF de un flyer y de un catálogo de una casa con 14 badges en los tres formatos; confirmar que `openspec validate add-badge-placement` pasa
