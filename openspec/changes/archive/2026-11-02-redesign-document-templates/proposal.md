# Proposal

## Why

Las plantillas de `add-document-export` se hicieron neutras a propósito, y en la práctica el flyer y el catálogo no sirven para publicarse:
- no tienen jerarquía visual;
- los datos clave son números sueltos;
- los badges son píldoras sin iconos que compiten con el resto;
- el contacto es una línea de texto;
- el contenido se recorta sin control cuando no cabe (`overflow: hidden`).

El usuario informa además de que en el catálogo no se ven los badges. La causa más probable es ese recorte: los badges van después de la descripción y de los datos, y salen del área visible. Hay que confirmarlo en la tarea 1.1. Toca el diseño visual definitivo que quedó pospuesto en `design-phase-backlog`.

## What Changes

- **Dirección visual "moderna"** para flyer y catálogo, en los tres formatos:
  - foto a sangre con un velo en degradado, y sobre ella las etiquetas de operación y estado y el precio destacado;
  - título y ubicación;
  - franja de datos clave con iconos (cuartos, baños, comedores, niveles, área construida, terreno);
  - badges con el icono de su característica;
  - descripción;
  - banda de contacto al pie con iconos.
- **Composición por formato con zonas fijas.** Cada formato define su rejilla: foto arriba en 4:5 y 9:16, foto a la izquierda en 16:9. La escala tipográfica va en variables CSS por formato, no en reglas sueltas.
- **Encaje sin recortes de lo esencial:**
  - El título, el precio, los datos clave y el contacto se ven siempre completos.
  - Si falta espacio, primero se acortan las líneas de la descripción y después se reducen los badges, resumidos en "+N".
  - El ajuste lo hace un script síncrono incrustado en la página, que también corre en el PDF. Sin JavaScript queda un recorte por CSS.
- **Catálogo:**
  - **Portada:** foto a sangre, título grande, descripción, número de propiedades y contacto.
  - **Página de cada casa:** misma composición que el flyer, con la descripción corta, una cabecera con el título del catálogo y el número de página ("2 / 4").
- **Iconos incrustados como SVG en línea**, del subconjunto de Lucide que ya se distribuye. Se añaden los que faltan para datos y contacto (teléfono, mensaje, correo, web, arroba, capas, terreno) y los dos que la lista de la app nombra pero no existen (`droplet`, `building`).
- **Zona de fotos preparada para varias fotos.** En este change muestra la foto principal. `add-document-photo-layouts` la subdivide sin rehacer la composición.

## Capabilities

### New Capabilities
<!-- Ninguna. -->

### Modified Capabilities
- `catalog-documents`: composición de la página de casa (flyer y catálogo) y de la portada, iconos en datos, badges y contacto, y cabecera con número de página en el catálogo.
- `document-export`: la "Estructura de páginas" define la prioridad de encaje. Lo esencial nunca se recorta; la descripción se acorta antes de que desaparezcan los badges.

## Impact

- **Plantillas:** `templates/base.css` se reescribe y se reorganizan `templates/parciales/`. `templates/formatos.json` no cambia: la escala de cada formato son variables CSS.
- **Código:**
  - `src/documents/document_context.cpp`: iconos de datos y contacto, SVG en línea y número de página.
  - `src/documents/template_engine.cpp`: claves `*_svg` sin escapar, igual que `*_css`.
  - `web/js/documentos.js`: navegación por páginas en la vista previa. Sin ella, de un catálogo solo se ve la portada; es la causa real de que "no se vean los badges", según la tarea 1.1.
- **Recursos:** `web/vendor/icons/` gana unos 9 iconos de Lucide (licencia ISC, ya registrada).
- **Tests:** render (estructura y presencia de badges en el catálogo) y comprobación visual de PDF por formato.
- **Depende de:** `fix-document-export` (la exportación tiene que maquetar bien) y `add-theme-contrast` (variables de color de texto).
- Sustituye el punto "Diseño visual definitivo de las plantillas" de `design-phase-backlog`. Siguen fuera de este change:
  - varias casas por página, que pasa a los diseños predefinidos;
  - el formato de los números;
  - el QR;
  - el logo.
