# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `design-phase-backlog`. Sin specs, design ni tasks; se completan cuando se decida aplicarlo.

## Why

El HTML exportado depende de una carpeta de imágenes y fuentes, lo que dificulta compartirlo.

## What Changes

- Opción de exportar el HTML en un solo archivo, con imágenes y fuentes en base64.

## Impact

- Modifica `document-export`.
- Aumenta el tamaño del archivo; hay que fijar un límite o aviso.
