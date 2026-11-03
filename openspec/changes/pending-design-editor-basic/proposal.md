# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `add-document-designs`. Orden de aplicación: 6 de 7. Sin specs ni tasks; se escriben al aplicarlo.

## Why

El usuario quiere colocar textos, datos de la casa y fotos donde quiera, sin editar JSON. Es la pieza de interfaz más grande de la app y se limita deliberadamente a lo básico.

## What Changes

- Editor visual en `#/disenos/{id}` sobre el lienzo real escalado del formato elegido.
- Catálogo cerrado de elementos (texto, variable, datos, badges, contacto, foto, bloque).
- Mover y redimensionar con ratón y teclado, orden z, estilo básico (fuente, tamaño, color del tema, alineación), deshacer y rehacer.
- Selector de casa de ejemplo con datos reales.
- Vista en vivo: el lienzo es un iframe con el render real.

## Impact

- Nueva capacidad `design-editor`.
- Solo produce el JSON del modelo; no cambia el render.
- Depende de `pending-design-model-render` y `pending-design-duplicate`.
- Decide entre interact.js (MIT) y pointer events propios.
