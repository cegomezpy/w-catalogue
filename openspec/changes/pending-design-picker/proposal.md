# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `add-document-designs`. Orden de aplicación: 2 de 7. Sin specs ni tasks; se escriben al aplicarlo.

## Why

Con un modelo de diseño y más de un diseño disponible, el usuario necesita elegir cuál usa cada documento.

## What Changes

- Selector de diseño en el editor del documento.
- Vista previa, HTML y PDF según el diseño elegido.
- Si el diseño elegido se borra, el documento vuelve a "Moderno" con aviso previo.

## Impact

- Modifica `catalog-documents` y la interfaz del editor de documentos.
- Depende de `pending-design-model-render`.
- Tiene poco valor sin al menos un segundo diseño; conviene aplicarlo junto a `pending-design-presets`.
