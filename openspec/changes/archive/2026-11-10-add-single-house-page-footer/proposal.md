## Why

El catálogo de una casa ya admite varias páginas de fotos, pero no se podía crearlo desde el formulario de la casa, no había forma de poner un texto propio al pie de las páginas de fotos y repartir una foto por página obligaba a añadirlas una a una.

## What Changes

- Botón "Crear catálogo de la casa" en el formulario de la casa, junto a "Crear flyer".
- Pie de texto libre opcional (hasta 200 caracteres) en cada página de fotos, sobre la banda de contacto.
- Botón para añadir una página "Una foto" por cada foto que aún no está en ninguna página.
- "Automática" conserva los pies ya escritos, por número de página.

## Capabilities

### Modified Capabilities
- `catalog-documents`: pie de página por página, añadir páginas por foto libre y conservación de pies al repartir automáticamente.

## Impact

`DocumentService` (páginas con `pie`), contexto de render y plantilla `_pagina_fotos.html`, editor de páginas y formulario de casa en la interfaz.
