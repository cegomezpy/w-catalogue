# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `add-document-designs`. Orden de aplicación: 3 de 7. Sin specs ni tasks; se escriben al aplicarlo.

## Why

Hace falta más de un diseño para que el selector tenga sentido, y no se necesita un editor para ofrecerlos: son datos.

## What Changes

- Diseños predefinidos escritos a mano como JSON en `templates/disenos/`, de solo lectura:
  - **Clásico:** marco, serif y foto con margen.
  - **Minimal:** mucho blanco, foto grande y datos en línea.
- Cada uno cubre todos los formatos y la portada del catálogo.

## Impact

- Solo datos y CSS; sin código nuevo de C++.
- Depende de `pending-design-model-render`.
- Se valida con el mismo encaje que garantiza que no hay desbordes.
