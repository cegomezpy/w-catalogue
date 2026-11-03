# Proposal

> **Estado: PENDIENTE (borrador).** Sale de `add-document-designs`. Orden de aplicación: 1 de 7. Sin specs ni tasks; se escriben al aplicarlo.

## Why

Hoy todos los documentos usan una única composición, "Moderno", escrita como plantilla Inja. Para ofrecer varios diseños, y más adelante un diseñador, hace falta un modelo de diseño y un render que no dependan de ninguna pantalla.

## What Changes

- Modelo de diseño en JSON: lienzo por formato con elementos en cajas (ver design.md).
- Render genérico `templates/disenos/lienzo.html` que dibuja cualquier diseño.
- Tabla `diseno` y columna `documento.diseno_id` (nulo = "Moderno").
- Reexpresar "Moderno" como lienzo, con equivalencia visual comprobada comparando PDF. Esto resuelve la pregunta abierta de si Moderno queda como lienzo o como plantilla.
- Encaje de contenido generalizado a trabajar por caja.

## Impact

- Nueva capacidad: `document-designs` (modelo y almacenamiento).
- Modifica `document-export` (render de lienzo y encaje por caja) y `catalog-documents` (`diseno_id`).
- Depende de `redesign-document-templates`, `add-document-photo-layouts` y `add-theme-contrast` (ya aplicados).
- Es la base de los otros seis changes.
