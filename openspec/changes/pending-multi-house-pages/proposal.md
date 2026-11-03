# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `add-document-designs`. Orden de aplicación: 4 de 7. Sin specs ni tasks; se escriben al aplicarlo.

## Why

Los catálogos tienen una casa por página. Para comparar, o para catálogos con muchas casas, hace falta una página con varias fichas.

## What Changes

- `casas_por_pagina` mayor que 1 en un diseño de catálogo: la ficha de casa se repite en una rejilla (2 o 4).
- Diseño predefinido **Ficha compacta**, solo para catálogo.
- Paginación y numeración ajustadas al número de casas por página.

## Impact

- Modifica `catalog-documents` (paginación) y `document-export`.
- Depende de `pending-design-model-render`.
- Resuelve la opción pospuesta en `redesign-document-templates`.
