## 1. Base de datos y servicio

- [x] 1.1 Migración: columna `descripcion_modo` (`acortar` | `achicar-foto` | `avisar`, por defecto `acortar`) en `documento_casa`, con prueba en `tests/test_database.cpp`
- [x] 1.2 `DocumentService`: leer, validar y guardar el modo; exponerlo en la API de documentos y rechazar valores inválidos, con pruebas

## 2. Contexto y plantillas

- [x] 2.1 `DocumentContextBuilder`: pasar `descripcion_modo` a las páginas de casa (no a la portada) y probarlo en `tests/test_document_context.cpp`
- [x] 2.2 `_pagina_casa.html` y `base.css`: `data-descripcion-modo` y alto mínimo `--foto-min` de la zona de fotos
- [x] 2.3 `_fin.html`: en "Achicar foto" mostrar la descripción completa dejando ceder la foto hasta el mínimo y, si no basta, volver a acortar
- [x] 2.4 `_fin.html`: marcar `data-descripcion-cortada` cuando la descripción termine acortada, en cualquier modo
- [x] 2.5 Pruebas de render en `tests/test_document_render.cpp` (atributos y marcadores por modo)

## 3. Editor

- [x] 3.1 `web/index.html` y `documentos.js`: selector del modo en flyer y catálogo, guardado y recarga de la vista previa
- [x] 3.2 Alerta de descripción cortada leyendo el iframe tras cargar y reencajar, con la página afectada y la sugerencia; repetirla al exportar sin bloquear
- [x] 3.3 Pruebas JS en `tests/js`

## 4. Verificación

- [ ] 4.1 Revisión visual con descripciones largas en instagram-4x5, landscape-16x9 y movil-9x16 en los tres modos, vista previa y PDF
