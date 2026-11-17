## Why

Cuando la descripción de una casa no cabe en la página, el ajuste la corta por líneas y termina en "…". El usuario no se entera de que se pierde texto y no puede elegir otra salida: ni que se le avise para editarlo, ni que la foto se achique para que el texto entre completo.

## What Changes

- Cada documento con casas tiene un **modo de descripción larga** que el usuario elige:
  - **Acortar** (por defecto): el comportamiento actual, cortar con "…".
  - **Achicar foto**: la descripción se muestra completa y la zona de fotos cede alto, hasta un mínimo. Si aun así no cabe, se acorta con "…" y se avisa.
  - **Avisar**: se mantiene el corte con "…", pero el editor muestra una alerta visible mientras la descripción no quepa.
- El aviso aparece en la vista previa y al exportar si alguna página corta su descripción, en cualquier modo.
- Los documentos existentes pasan a "Acortar", sin cambio visible.
- La portada del catálogo queda fuera: su descripción tiene su propio panel.

## Capabilities

### New Capabilities

(ninguna)

### Modified Capabilities

- `document-export`: el orden para liberar espacio incluye reducir la zona de fotos según el modo; el corte de la descripción se señala para poder avisar.
- `catalog-documents`: elección del modo de descripción larga en el editor y alerta de descripción cortada.

## Impact

- Toca el mismo requisito "Estructura de páginas" que `add-badge-placement` (aún sin archivar): su delta se escribe sobre el texto de aquella, así que debe archivarse después.
- Base de datos: migración con una columna de modo en `documento_casa`.
- Backend: `document_service.cpp` (validación y guardado), `document_context.cpp` (modo en el contexto de página), rutas de documentos.
- Plantillas: `_fin.html` (ajuste y marcador `data-descripcion-cortada`), `base.css` (alto mínimo de la zona de fotos), `_pagina_casa.html`.
- Frontend: `web/js/documentos.js` y `web/index.html` (selector y alerta), leyendo el marcador del iframe de la vista previa.
- Pruebas: `test_document_context.cpp`, `test_document_render.cpp`, `test_database.cpp`, `tests/js`.
