# Proposal

> **Estado: BORRADOR.** Por decisión del usuario, este change solo tiene proposal y design de alto nivel. Las specs y las tasks se escriben cuando estén aplicados `redesign-document-templates` y `add-document-photo-layouts`, porque dependen de lo que salga de ellos. Será uno de los últimos changes.

## Why

Tras el rediseño, todos los flyers y catálogos tendrán una única composición, "Moderno". El usuario quiere dos cosas:
- elegir entre **varios diseños predefinidos**;
- **diseñar el suyo propio**: decidir dónde van los textos, los datos de la casa (variables) y las fotos en cada formato, sin depender de que alguien edite las plantillas.

## What Changes

- **Diseños como entidad propia.** Un documento (flyer o catálogo) elige un diseño. Si no elige ninguno, usa el predefinido "Moderno". Un diseño de catálogo define la portada y la página de casa.
- **Diseños predefinidos** que se distribuyen con la app y no se pueden editar. Propuesta inicial, a confirmar:
  - **"Moderno":** el de `redesign-document-templates`.
  - **"Clásico":** marco, tipografía serif y foto con margen.
  - **"Minimal":** mucho blanco, foto grande y datos en línea.
  - **"Ficha compacta":** solo catálogo, con 2 o 4 casas por página. Aquí entra la opción de varias casas por página, pospuesta en el rediseño.
- **Diseñador custom.** Un editor visual por formato, sobre un lienzo del tamaño real de la página escalado a pantalla, donde el usuario coloca y dimensiona elementos:
  - **textos libres**, con variables incrustadas (por ejemplo, "¡{titulo} por {precio}!");
  - **variables de la casa y del documento:** título, precio, operación, estado, ubicación, cada dato clave o la franja completa, badges, descripción, contacto (completo o por campo), número de página y título del catálogo;
  - **huecos de foto** (foto n de la casa, o portada) y bloques de color del tema;
  - **estilo de cada elemento:** fuente (títulos o texto), tamaño, peso, alineación, color del tema con contraste automático, y qué hacer si el contenido no cabe (acortar con "…", reducir el tamaño o resumir con "+N").
- **Duplicar y editar.** Un diseño custom puede empezar como copia de un predefinido o de otro custom.
- **Igual resultado en todas partes.** La vista previa, el HTML y el PDF salen del mismo render. Un diseño custom sigue garantizando legibilidad (colores con contraste automático) y que no hay desbordes (encaje por elemento).

## Capabilities

<!-- Se concretan al completar el change. Previsiblemente: -->

### New Capabilities
- `document-designs`: catálogo de diseños predefinidos y custom, su modelo (elementos sobre un lienzo por formato), creación, duplicado, edición y eliminación.
- `design-editor`: editor visual del lienzo (colocar, mover, redimensionar, alinear, estilos y deshacer) con datos reales de una casa.

### Modified Capabilities
- `catalog-documents`: un documento elige su diseño; el catálogo admite varias casas por página según el diseño.
- `document-export`: el render y el encaje se aplican a diseños de lienzo.

## Impact

- **Base de datos:** tabla `diseno`, y `documento.diseno_id` (nulo = "Moderno").
- **Plantillas:** `templates/disenos/` con los predefinidos y un render genérico de lienzo.
- **Interfaz:** sección nueva "Diseños" y selector de diseño en el editor de documentos. Es la pieza de UI más grande de la app.
- **Posible dependencia nueva:** una biblioteca pequeña de arrastrar y redimensionar, por ejemplo interact.js (MIT), o una implementación propia con pointer events. Se decide en el design.
- **Depende de:**
  - `redesign-document-templates`: variables de escala, iconos SVG y script de encaje.
  - `add-document-photo-layouts`: resolución de huecos de foto.
  - `add-theme-contrast`: colores derivados.
- **Relación con `design-phase-backlog`:**
  - "Varios temas con nombre" podría resolverse dentro de este change, como un tema opcional por diseño, o quedarse aparte.
  - "Logo del negocio" y "QR" serían elementos del lienzo cuando existan.
