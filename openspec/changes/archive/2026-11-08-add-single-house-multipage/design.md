# Design

## Context

Hoy `documento_casa` guarda por casa una `distribucion` y una lista `fotos` (migración 3), resueltas por `resolve_photo_slots`. Un catálogo da una página por casa y un flyer una sola. Ver proposal.md - Why.

`pending-design-model-render` define el diseño como `paginas.casa.<formato>` con una lista de elementos en cajas. Este change se aplica **después** de ese y lo amplía.

## Goals / Non-Goals

**Goals:**
- Un documento de una casa con N páginas, cada una con sus fotos.
- Reutilizar distribuciones, resolución de huecos y encaje existentes.

**Non-Goals:**
- Varias casas por página (`pending-multi-house-pages`).
- Páginas con texto libre o secciones por estancia: solo fotos y ficha.
- Colocación libre de elementos (`pending-design-editor-basic`).

## Decisions

### D1. Tipo de documento nuevo, `catalogo_casa`
Se añade a `tipo` (hoy flyer y catálogo). Siempre tiene una casa. Se descartó modelarlo como catálogo con la misma casa repetida: no impide repetir fotos ni da numeración propia.

### D2. Páginas como lista dentro del documento
`documento_casa.distribucion/fotos` se sustituye por una columna `paginas` (JSON): `[{distribucion, fotos:[id|null,…]}, …]`. Migración: lo existente pasa a una lista de una página, así que flyers y catálogos no cambian. La primera página es la ficha completa; el resto, páginas de fotos.
- *Alternativa descartada:* tabla `documento_pagina`. Más normalizada, pero las páginas nunca se consultan por separado.

### D3. Dos tipos de página en el diseño
El diseño añade `paginas.casa_fotos` (página de fotos con encabezado reducido y contacto) junto a `paginas.casa` (ficha). El render recorre `paginas` del documento y elige la plantilla de cada una. Mientras `pending-design-model-render` no exista, ese trabajo no puede empezar.

### D4. Unicidad de fotos en el documento
`resolve_photo_slots` recibe las fotos reservadas (las elegidas por otras páginas y las ya resueltas en páginas anteriores) y no las usa para llenar huecos. El guardado rechaza fotos repetidas. Con una foto eliminada rige la regla existente: el hueco toma la siguiente foto libre o, si no hay, la página usa una distribución menor. Así no hay huecos vacíos ni se desplaza el resto.

### D5. Reparto automático
Trozos de hasta 4 fotos en orden; cada trozo usa la regla de distribución automática existente. Con 0 fotos, una página de ficha sin huecos. "Automática" regenera la lista.

### D6. Numeración
La portada no cuenta. Las páginas de la casa se numeran "X de N" con el contexto existente de portada y páginas.

## Risks / Trade-offs

- [Depende de un change aún no aplicado] → Se aplica después; si cambia su modelo, se ajusta D3.
- [Migración de `documento_casa`] → Prueba con datos reales antes y después; las columnas antiguas se conservan una versión.
- [Muchas fotos, muchas páginas] → Sin límite fijo; la vista previa carga las páginas bajo demanda.
- [Páginas de solo fotos pobres] → Lo mejora el editor de diseños.

## Migration Plan

Migración que añade `paginas` y la rellena desde `distribucion` y `fotos`. Reversible dejando las columnas antiguas sin tocar.

## Open Questions

- ¿Tope máximo de páginas? No cambia specs ni tareas; se decide al probar con casas grandes.
