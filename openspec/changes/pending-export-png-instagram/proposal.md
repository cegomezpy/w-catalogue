# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `design-phase-backlog`. Sin specs, design ni tasks; se completan cuando se decida aplicarlo.

## Why

Instagram no acepta PDF. Hoy solo se exporta HTML y PDF.

## What Changes

- Generar una imagen PNG por página (1080×1350 y 1080×1920) con captura de Edge headless.
- Mismo respaldo que el PDF: si la captura falla, queda el HTML.
- Se elige como formato de salida en la exportación del documento.

## Impact

- Modifica `document-export` (nuevo formato de salida PNG).
- Reutiliza el render y el encaje existentes; no toca las plantillas.
- Depende de: `document-export` (ya aplicado).
