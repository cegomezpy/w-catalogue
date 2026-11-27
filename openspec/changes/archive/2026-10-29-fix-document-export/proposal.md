# Proposal

## Why

La exportación de documentos tiene dos fallos que la dejan casi inservible. Ambos se reprodujeron con la instalación actual (`build/`, 2026-10-20):

1. **Ningún PDF se genera desde la app.** En el log, cada formato termina con "Edge terminó, pero no produjo un PDF válido" en unos 40 ms. Falla igual en flyers y catálogos. Con los mismos argumentos, Edge sí genera el PDF de ese HTML si se lanza a mano (1–5 s) o desde el test de integración (1,3 s).
2. **El HTML exportado sale sin maquetar.** El `<body>` exportado lleva la clase `formato-instagram-4x5con-barra`, con las dos clases pegadas. Por eso no se aplica ninguna regla de formato: no hay márgenes interiores, los tamaños de letra son los de por defecto y las proporciones de la foto no se respetan. Además, la regla que bloquea el scroll en la vista previa se aplica también al HTML exportado, así que solo se ve la primera página de un catálogo. La vista previa no tiene el fallo porque no lleva la segunda clase.

Hay que corregirlos antes del rediseño, porque todo el trabajo visual se valida exportando.

## What Changes

- **PDF desde la app:** el generador espera a que terminen *todos* los procesos de Edge que lanzó, no solo el primero. Edge puede relanzarse a sí mismo: el primer proceso sale enseguida con código 0 y el que de verdad imprime muere cuando se cierra el job.
  - Se evita además la causa conocida del relanzamiento.
  - El resultado se decide por el archivo PDF, no por el código de salida.
- **Diagnóstico:** el log registra, por formato, el código de salida, la duración y el número de procesos de Edge. Un perfil de Edge ocupado por otro proceso (código 21) se informa con un motivo propio.
- **Clases del `<body>`:** se generan sin depender de espacios junto a bloques `{% %}`, que Inja elimina con `trim_blocks`. El HTML exportado recupera la composición de su formato y el scroll entre páginas.
- **Abrir carpeta y archivos:** lo que se abre desde el resultado de la exportación aparece delante de la ventana de la app, no detrás.
- **Regresión cubierta:** hay tests que comprueban las clases del `<body>` exportado y el PDF generado desde un proceso que imita el lanzamiento de la app.

## Capabilities

### New Capabilities
<!-- Ninguna. -->

### Modified Capabilities
- `document-export`:
  - El HTML exportado debe verse con la misma composición que la vista previa y permitir recorrer todas sus páginas.
  - El intento de PDF debe esperar a que Edge termine por completo y dar motivos de fallo diagnosticables.

## Impact

- **Código:**
  - `src/documents/pdf_generator.cpp`: espera por job, entorno del proceso hijo, log y motivo `perfil_en_uso`.
  - `templates/parciales/_inicio.html` y `templates/base.css`: clase de modo.
  - `src/runtime/shell_open.cpp`: ceder el primer plano al abrir una ruta.
- **Tests:** `tests/test_document_export.cpp` y `tests/test_document_render.cpp`.
- Sin cambios de API, base de datos ni interfaz.
- **Requisito previo** de `add-theme-contrast`, `redesign-document-templates` y `add-document-photo-layouts`.
