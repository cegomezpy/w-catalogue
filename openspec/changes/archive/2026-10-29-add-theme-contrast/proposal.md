# Proposal

## Why

Los documentos ponen el texto en colores fijos (`#1b1b1f` o `#fff`) o en otro color del tema, sin mirar el fondo que tienen debajo. Con el tema actual del usuario (primario `#D6E7FF`, secundario `#2F2B28`, terciario `#010042`), el fondo de página es azul casi negro. Sobre él, la ubicación, la descripción, las etiquetas de los datos y el contacto salen en casi negro y no se leen. Los badges de rol primario llevan texto blanco sobre azul muy claro y tampoco se leen. Cada vez que el usuario cambie un color de fondo, el texto tiene que pasar al color opuesto para mantenerse legible.

## What Changes

- **Color de texto automático por fondo.** El tema publica, para cada color (primario, secundario y terciario), un color de texto "sobre" ese color: claro u oscuro, el que dé más contraste según WCAG, con un mínimo de 4.5:1.
- **Colores de acento legibles.** Cuando un color del tema se usa como texto grande sobre el fondo de página (títulos en primario, precio en secundario), el tema publica una versión "texto" de ese color:
  - es el propio color si alcanza 3:1 sobre el terciario;
  - si no, es el mismo tono, oscurecido o aclarado lo justo para llegar a 3:1. Así se conserva la identidad de marca: con el tema por defecto, el naranja del precio (2.6:1 sobre crema) pasa a un naranja más oscuro.
- **Plantillas y app sin colores fijos de texto:**
  - `base.css` usa estas variables en etiquetas, badges de los tres roles, datos, ubicación, contacto y bloque neutro de foto. Desaparecen `#fff`, `#1b1b1f` y la atenuación con `opacity`, que rompe el contraste.
  - La vista previa de Ajustes y los badges de la ficha de casa usan las mismas variables.
- **Vista previa en vivo y aviso en Ajustes.** Al cambiar un color, la vista previa se recalcula sin guardar. Si un acento no alcanza 3:1 sobre el terciario, un aviso muestra su contraste y el tono ajustado que se usará en los documentos. El aviso no bloquea el guardado.

## Capabilities

### New Capabilities
<!-- Ninguna. -->

### Modified Capabilities
- `catalog-settings`:
  - El tema publicado define también los colores de texto derivados.
  - La vista previa de Ajustes se actualiza en vivo y avisa de los pares con poco contraste.
- `catalog-documents`: los documentos garantizan texto legible sobre cualquier color del tema.

## Impact

- **Código:**
  - `src/settings/theme.cpp`: cálculo de luminancia y contraste, y nuevas variables CSS.
  - `templates/base.css`.
  - `web/css/app.css` y `web/index.html`: vista previa de Ajustes y badges.
  - `web/js/ajustes.js`.
  - Módulo nuevo `web/js/contraste.js`, espejo del cálculo para la vista previa en vivo.
- **Tests:** C++ (`tests/test_theme.cpp`) y JS (`tests/js/contraste.test.js`) sobre un mismo archivo de casos.
- Sin cambios de base de datos ni de API: `/api/tema.css` solo gana variables.
- **Depende de:** `fix-document-export`, para poder validar el resultado exportado.
- Sustituye el punto "Revisión de contraste" de `design-phase-backlog`.
