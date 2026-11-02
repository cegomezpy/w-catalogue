# Design

> **Alto nivel.** Fija la arquitectura para que los changes anteriores no la bloqueen. El detalle (catálogo exacto de elementos, UI del editor y validaciones) se cierra al escribir las specs.

## Context

Lo que dejarán los changes anteriores:
- **Render:** Inja → HTML → Edge headless PDF, con el contexto JSON de `DocumentContextBuilder`.
- **Composición y encaje:**
  - una rejilla por áreas con escala en variables CSS por formato;
  - iconos SVG en línea (`*_svg`);
  - un script de encaje síncrono en `load` que acorta textos y reduce badges.
- **Fotos:** `resolve_photo_slots` resuelve los huecos de foto de cada casa, por documento.
- **Color:** el tema publica colores derivados con contraste automático (`--color-sobre-*`, `--color-*-texto`).

## Goals / Non-Goals

**Goals:**
- Un solo modelo para los diseños predefinidos y los custom, para que cualquier predefinido pueda duplicarse y editarse.
- Que un diseño custom no pueda producir texto ilegible ni contenido desbordado.
- Que la vista previa, el HTML y el PDF sigan saliendo del mismo render.

**Non-Goals:**
- Un editor gráfico general:
  - nada de dibujo libre, rotación ni edición de fotos (recorte, filtros);
  - nada de fuentes fuera de la biblioteca;
  - nada de colores fuera del tema más blanco y negro.
- Animaciones o salida de vídeo.
- Compartir diseños entre equipos. Si hiciera falta, bastaría con exportar e importar JSON.

## Decisions

### D1. Diseño = lienzo por formato con elementos en cajas
Un diseño es un JSON:
```json
{
  "id": "…", "nombre": "Mi diseño", "tipo": "flyer | catalogo",
  "paginas": {
    "casa":    { "<formato>": { "elementos": [ … ] } },
    "portada": { "<formato>": { "elementos": [ … ] } }
  },
  "casas_por_pagina": 1
}
```
Cada elemento es una caja `{tipo, x, y, ancho, alto, z, estilo, contenido, ajuste}`:
- **Posición:** en % del formato, para que escale si cambia el tamaño de un formato.
- **`tipo`:** `texto`, `variable`, `datos`, `badges`, `contacto`, `foto`, `portada`, `bloque` o `icono`.
- **`contenido`:** según el tipo. Puede ser el texto con variables `{titulo}`, el nombre de la variable o el índice del hueco de foto.
- **`estilo`:** fuente por rol, tamaño, peso, alineación, color por rol del tema y fondo por rol del tema.
- **`ajuste`:** `acortar`, `reducir` o `resumir`.

Dentro de cada caja el contenido fluye: la franja de datos se reparte, los badges se envuelven y el texto hace saltos de línea. El script de encaje de `redesign-document-templates` se generaliza para trabajar por caja, no por página.
- *Por qué cajas con flujo interno y no solo posición absoluta:* da la libertad de "colocar donde quiera" sin perder lo que ya garantiza el rediseño (nada se corta a media línea, "+N").
- *Alternativa descartada:* un editor sobre la rejilla CSS por áreas. Es más fácil de garantizar, pero no permite "poner los textos, variables y fotos donde quiera él", que es el requisito del usuario.

### D2. Los predefinidos son lienzos de solo lectura
Los predefinidos se distribuyen como JSON en `templates/disenos/*.json` y se renderizan con el mismo render genérico que los custom (D3).
- "Moderno" se reexpresa como lienzo y debe quedar visualmente equivalente al de `redesign-document-templates`. Se valida comparando PDF.
- *Riesgo aceptado:* si la equivalencia sale demasiado cara, "Moderno" puede quedarse como plantilla Inja de tipo `plantilla` en el mismo catálogo de diseños, pero no podría duplicarse. Se decide al escribir las tareas.

### D3. Un render genérico de lienzo
Una plantilla Inja (`disenos/lienzo.html`) recorre los elementos y dibuja cada caja con `position: absolute` en %:
- el contenido se resuelve con el mismo contexto JSON;
- las variables de texto libre se sustituyen en C++ y se escapan; nunca se evalúa una plantilla escrita por el usuario;
- la página de catálogo con `casas_por_pagina > 1` repite la "ficha" (el lienzo de casa) en una rejilla.

### D4. Almacenamiento
- Tabla `diseno (id, nombre, tipo, json, creado, actualizado)`.
- `documento.diseno_id` nulo = "Moderno"; los predefinidos se identifican por un id de texto (`predefinido:moderno`).
- Al borrar un diseño custom en uso, los documentos que lo usan vuelven a "Moderno", con un aviso previo, igual que al eliminar casas.

### D5. Editor
- **Pantalla:** `#/disenos/{id}` con el lienzo escalado del formato elegido, un panel de elementos para añadir, otro de propiedades del elemento seleccionado y un selector de casa de ejemplo con datos reales.
- **Interacción:** mover y redimensionar con ratón y teclado, guías y ajuste a rejilla, alinear y distribuir, orden z, deshacer y rehacer, y "copiar disposición desde otro formato", reescalando.
- **Vista en vivo:** el lienzo del editor es un iframe con `/render` en modo `diseno`, que añade los marcos de selección. Así lo que se edita es el render real.
- **Biblioteca:** se decide entre interact.js (MIT) y pointer events propios. La elección no cambia el modelo.

## Risks / Trade-offs

- [Es el change más grande; el editor puede crecer sin límite] → Las specs fijan un catálogo cerrado de elementos y propiedades. Lo demás va a un backlog.
- [El usuario hace diseños donde el contenido nunca cabe] → El encaje por caja garantiza que no hay desbordes, y el editor marca las cajas cuyo contenido se acorta con la casa de ejemplo.
- [Los cambios de formato (`formatos.json`) dejan diseños sin lienzo para un formato nuevo] → Un formato sin lienzo usa el del formato con proporción más parecida, escalado, y el editor lo marca como "sin diseñar".

## Open Questions

- ¿"Moderno" se reexpresa como lienzo o se queda como plantilla (D2)? Se decide al escribir las tareas, tras medir el coste de la equivalencia.
- ¿Cada diseño lleva un tema propio (colores y fuentes) o se usa siempre el tema global? Pendiente del punto "varios temas con nombre" de `design-phase-backlog`.
