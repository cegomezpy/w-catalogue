# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `design-phase-backlog`. Sin specs, design ni tasks; se completan cuando se decida aplicarlo.

## Why

La app se abre con `msedge --app`; una ventana propia daría mejor integración.

## What Changes

- Ventana propia con WebView2 en lugar de `msedge --app`.

## Impact

- Modifica `app-runtime`.
- Requiere compilar con MSVC (hoy no es el caso).
