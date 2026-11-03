# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `add-document-designs`. Orden de aplicación: 7 de 7. Sin specs ni tasks; el alcance se redefine al llegar.

## Why

Una vez en uso el editor básico, aparecerán necesidades que no deben bloquearlo. Este change las agrupa para decidirlas con datos de uso.

## What Changes

- Guías y ajuste a rejilla, alinear y distribuir.
- Copiar la disposición desde otro formato, reescalando.
- Texto libre con variables incrustadas (por ejemplo, "¡{titulo} por {precio}!").
- Elementos de logo y QR cuando existan `pending-business-logo` y `pending-location-qr-map`.
- Tema propio por diseño, si se decide en `pending-named-themes`.

## Impact

- Amplía `design-editor`.
- Depende de `pending-design-editor-basic`.
