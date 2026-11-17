## Why

Hoy los badges de una casa se recortan solos: cada formato tiene un tope fijo (8–10) y el ajuste de página oculta más, resumiéndolos como "+N", aunque en el documento sobre espacio. El usuario no decide nada: ni puede mostrar todos los badges, ni usar las páginas de fotos de un catálogo de una casa para colocar los que no caben en la portada.

## What Changes

- Cada documento con casas tiene un **modo de badges** que el usuario elige:
  - **Todos** (por defecto): la página de la casa muestra todos sus badges, sin tope por formato ni "+N".
  - **Recortar**: el comportamiento actual (tope del formato y "+N"). Solo en flyer y catálogo de varias casas.
  - **Repartir** (solo catálogo de una casa): el usuario asigna badges a cada página de fotos; la portada (primera página) muestra los que no se asignaron.
- Un badge **nunca se repite**: está en una sola página del documento.
- En "Todos" y "Repartir" el ajuste de página no oculta badges: libera espacio acortando la descripción y, si aun así no cabe, reduciendo el tamaño de los badges.
- Las páginas de fotos de un catálogo de una casa pasan a poder mostrar los badges que se les asignan (hoy nunca los muestran).
- "Automática" y quitar páginas conservan o devuelven las asignaciones sin repetir badges.
- Los documentos existentes pasan al modo "Todos".

## Capabilities

### New Capabilities

(ninguna)

### Modified Capabilities

- `catalog-documents`: composición de la página de una casa, contenido de la primera página y de las siguientes, reparto automático y eliminación de páginas; nueva elección del modo de badges y asignación por página.
- `document-export`: el recorte con "+N" y el tope del formato pasan a ser solo el modo "Recortar"; en los otros modos nunca se ocultan badges.

## Impact

- Base de datos: migración nueva con una columna de modo de badges en `documento_casa` y badges por página dentro del JSON `paginas`.
- Backend: `src/documents/document_context.cpp` (`for_format` y contexto por página), `document_service.cpp` (validación y guardado), rutas de documentos en `src/http`.
- Plantillas: `_badges.html`, `_pagina_fotos.html`, `_fin.html` (ajuste) y `base.css`.
- Frontend: `web/js/documentos.js` y `paginas-casa.js` (selector de modo y asignación por página).
- Pruebas: `tests/test_document_context.cpp`, `test_document_render.cpp`, `test_documents.cpp`, `test_database.cpp`.
