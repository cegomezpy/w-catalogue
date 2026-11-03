# Design

> **Alto nivel.** Solo cubre el editor básico. Hereda el modelo y el render de `pending-design-model-render`.

## Decisions

### D1. El editor solo produce JSON
Edita el JSON del modelo y no tiene lógica de render propia. Así puede cambiarse o rehacerse sin tocar diseños ni exportación.

### D2. Pantalla y vista en vivo
- `#/disenos/{id}` con el lienzo escalado del formato elegido, un panel de elementos para añadir, otro de propiedades del seleccionado y un selector de casa de ejemplo.
- El lienzo es un iframe con `/render` en modo `diseno`, que añade los marcos de selección. Lo que se edita es el render real.

### D3. Interacción básica
Mover y redimensionar con ratón y teclado, orden z, deshacer y rehacer. Guías, alinear y distribuir van en `pending-design-editor-advanced`.

### D4. Biblioteca
Se decide entre interact.js (MIT) y pointer events propios. La elección no cambia el modelo.

## Risks / Trade-offs

- [El editor puede crecer sin límite] → Catálogo cerrado de elementos y propiedades; lo demás va al change avanzado.
- [Cajas cuyo contenido nunca cabe] → El editor marca las cajas que se acortan con la casa de ejemplo.
