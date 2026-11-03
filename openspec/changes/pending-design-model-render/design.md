# Design

> **Alto nivel.** Fija el modelo y el render, que son la base de los demás changes de diseños. El catálogo exacto de elementos se cierra al escribir las specs.

## Context

Lo que dejaron los changes anteriores:
- **Render:** Inja → HTML → Edge headless PDF, con el contexto JSON de `DocumentContextBuilder`.
- **Composición y encaje:** rejilla por áreas con escala en variables CSS por formato, iconos SVG en línea (`*_svg`) y un script de encaje síncrono en `load` que acorta textos y reduce badges.
- **Fotos:** `resolve_photo_slots` resuelve los huecos de foto de cada casa, por documento.
- **Color:** el tema publica colores derivados con contraste automático (`--color-sobre-*`, `--color-*-texto`).

## Goals / Non-Goals

**Goals:**
- Un solo modelo para los diseños predefinidos y los custom.
- Un render único: la vista previa, el HTML y el PDF salen del mismo.
- Que un diseño no pueda producir texto ilegible ni contenido desbordado.
- Que el modelo y el render no dependan de ningún editor.

**Non-Goals:**
- El editor visual (`pending-design-editor-basic`).
- Selector, duplicado y predefinidos nuevos (changes propios).
- Fuentes fuera de la biblioteca o colores fuera del tema más blanco y negro.

## Decisions

### D1. Diseño = lienzo por formato con elementos en cajas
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
- **Posición:** en % del formato, para que escale si cambia el tamaño.
- **`tipo`:** `texto`, `variable`, `datos`, `badges`, `contacto`, `foto`, `portada`, `bloque` o `icono`.
- **`contenido`:** según el tipo (texto con variables `{titulo}`, nombre de variable o índice del hueco de foto).
- **`estilo`:** fuente por rol, tamaño, peso, alineación, color y fondo por rol del tema.
- **`ajuste`:** `acortar`, `reducir` o `resumir`.

Dentro de cada caja el contenido fluye (la franja de datos se reparte, los badges se envuelven, el texto salta de línea). El script de encaje se generaliza para trabajar por caja.
- *Por qué cajas con flujo interno y no solo posición absoluta:* da libertad de colocación sin perder las garantías del rediseño.
- *Alternativa descartada:* un editor sobre la rejilla CSS por áreas. Es más fácil de garantizar pero no permite colocar elementos libremente.

### D2. Los predefinidos son lienzos de solo lectura
Se distribuyen como JSON en `templates/disenos/*.json` y se renderizan con el mismo render genérico (D3).
- "Moderno" se reexpresa como lienzo y debe quedar visualmente equivalente. Se valida comparando PDF.
- *Riesgo aceptado:* si la equivalencia sale demasiado cara, "Moderno" puede quedarse como plantilla Inja en el mismo catálogo, aunque no podría duplicarse. Se decide al escribir las tareas, tras medir el coste.

### D3. Un render genérico de lienzo
Una plantilla Inja (`disenos/lienzo.html`) recorre los elementos y dibuja cada caja con `position: absolute` en %:
- el contenido se resuelve con el mismo contexto JSON;
- las variables de texto libre se sustituyen en C++ y se escapan; nunca se evalúa una plantilla escrita por el usuario;
- con `casas_por_pagina > 1` se repite la ficha en una rejilla (aplicado en `pending-multi-house-pages`).

### D4. Almacenamiento
- Tabla `diseno (id, nombre, tipo, json, creado, actualizado)`.
- `documento.diseno_id` nulo = "Moderno"; los predefinidos se identifican por un id de texto (`predefinido:moderno`).
- Al borrar un diseño custom en uso, los documentos vuelven a "Moderno", con aviso previo.

## Risks / Trade-offs

- [La equivalencia de "Moderno" como lienzo puede ser cara] → Se mide primero; ver D2.
- [Contenido que nunca cabe] → El encaje por caja garantiza que no hay desbordes.
- [Un formato nuevo en `formatos.json` deja un diseño sin lienzo] → Se usa el lienzo del formato de proporción más parecida, escalado, y se marca "sin diseñar".

## Open Questions

- ¿"Moderno" queda como lienzo o como plantilla (D2)?
- ¿Cada diseño lleva tema propio o se usa el global? Ver `pending-named-themes`.
