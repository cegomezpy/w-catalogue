# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `add-document-designs`. Orden de aplicación: 5 de 7. Sin specs ni tasks; se escriben al aplicarlo.

## Why

El usuario quiere partir de un diseño existente para hacer el suyo, pero un predefinido es de solo lectura.

## What Changes

- Duplicar un diseño predefinido o custom, creando un custom editable.
- Renombrar y borrar diseños custom.
- Pantalla "Diseños" con la lista; la edición es solo del JSON hasta que exista el editor visual.

## Impact

- Amplía la capacidad `document-designs` (ciclo de vida del custom).
- Interfaz: sección nueva "Diseños".
- Depende de `pending-design-model-render` y `pending-design-picker`.
