# Proposal

## Why

Hoy cada casa ocupa una sola página: el flyer es una página y el catálogo da una página por casa, con una zona de fotos de 1 a 4 huecos. Para presentar una casa con mucho que enseñar (muchas fotos, varias estancias) hace falta un documento de varias páginas de una sola casa, con fotos independientes en cada página.

## What Changes

- Nuevo documento **catálogo de una casa**: portada opcional más N páginas de la misma casa.
- Cada página tiene su propia distribución de fotos y sus propios huecos, elegidos con las distribuciones existentes.
- El usuario añade, quita y reordena páginas. Una foto se usa como máximo una vez en el documento.
- La primera página lleva la ficha completa (título, precio, datos, badges); las siguientes son páginas de fotos con un encabezado reducido y el contacto en el pie.
- Reparto automático: con "Automática" las fotos de la casa se reparten en páginas por orden.
- Numeración "página X de N" y exportación HTML y PDF con todas las páginas.
- Un diseño pasa a poder declarar una lista de páginas de casa en lugar de una sola.

## Capabilities

### New Capabilities
(ninguna)

### Modified Capabilities
- `catalog-documents`: documento de una casa, páginas con fotos propias, reparto automático y edición de páginas.
- `document-export`: estructura de páginas y numeración para el documento de una casa.

## Impact

- Datos: la elección de fotos pasa de una por casa a una por página (`documento_casa.distribucion` y `fotos` se amplían a una lista de páginas, con migración que conserva lo existente).
- Backend: `DocumentService`, `resolve_photo_slots` y el contexto de render.
- Frontend: creación de documentos y elección de fotos.
- Depende de `pending-design-model-render` (modelo de diseño con lista de páginas): se aplica después de él.
- No toca `pending-multi-house-pages`, que es el caso contrario (varias casas por página).
