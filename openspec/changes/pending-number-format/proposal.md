# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `design-phase-backlog`. Sin specs, design ni tasks; se completan cuando se decida aplicarlo.

## Why

Los precios y números salen con un formato fijo; falta decidir `85,000` frente a `85.000` y la posición del símbolo de moneda. Es la única pregunta abierta de los designs de exportación.

## What Changes

- Opción en Ajustes para el separador de miles/decimales y la posición del símbolo.
- Se aplica en el filtro de plantilla de precio (`add-document-export`, design D3).

## Impact

- Modifica `catalog-settings` y el filtro de precio de las plantillas.
- Cambio pequeño; no necesita datos nuevos de casa.
