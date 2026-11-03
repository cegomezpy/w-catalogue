# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `design-phase-backlog`. Sin specs, design ni tasks; se completan cuando se decida aplicarlo.

## Why

Renombrar una opción de característica no actualiza las casas que la usan.

## What Changes

- Renombrar una opción y actualizar en bloque las casas que la tienen asignada.

## Impact

- Modifica `house-features` y `house-records`.
- Requiere una migración/actualización transaccional de datos de casas.
