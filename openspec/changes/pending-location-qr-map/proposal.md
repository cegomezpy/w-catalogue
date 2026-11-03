# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `design-phase-backlog`. Sin specs, design ni tasks; se completan cuando se decida aplicarlo.

## Why

Quien recibe un flyer o catálogo no puede abrir la ubicación de la casa sin escribirla a mano.

## What Changes

- QR offline que apunta a las coordenadas en Google Maps, con la biblioteca C/C++ de Nayuki (MIT).
- Variable de plantilla con el QR como SVG en línea.
- Evaluar un mapa estático como opción: requiere red, así que sería opcional y con respaldo.

## Impact

- Nueva dependencia vendorizada (Nayuki QR).
- Toca el contexto de `DocumentContextBuilder` y las plantillas.
- Si existe el lienzo de diseños, el QR pasa a ser un elemento más.
