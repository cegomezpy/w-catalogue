# Proposal

## Why

Cada casa puede tener muchas fotos, pero el flyer y el catálogo solo muestran una: la primera en el orden de la casa. El usuario no puede enseñar más de una estancia ni decidir qué foto va en cada sitio sin reordenar las fotos de la casa, y eso afecta a todos sus documentos a la vez. Hace falta elegir, en cada documento, cómo se reparten las fotos y cuál va en cada hueco.

## What Changes

- **Distribuciones de fotos definidas como datos** (`templates/distribuciones.json`), igual que los formatos:
  - "Una foto" (1 hueco);
  - "Principal + 1" (2);
  - "Principal + 2" (3);
  - "Principal + 3 en tira" (4);
  - "Mosaico de 4" (4).
  Cada una se dibuja en la zona de fotos de cada formato, la que prepara `redesign-document-templates`.
- **Elección por documento y por casa.** En el editor del documento, cada casa (la del flyer o cada casa del catálogo) tiene:
  - **distribución:** "Automática" o una concreta;
  - **foto de cada hueco:** se elige entre las fotos de esa casa.
  La elección no cambia el orden de las fotos de la casa ni afecta a otros documentos.
- **Automática por defecto:**
  - la distribución se elige según cuántas fotos tiene la casa: 1 → una, 2 → principal + 1, 3 → principal + 2, 4 o más → principal + 3;
  - los huecos se llenan con las primeras fotos en el orden de la casa.
- **Sin huecos vacíos:**
  - si una foto elegida se elimina, su hueco toma la siguiente foto no usada de la casa;
  - si la casa no tiene fotos suficientes, se usa la distribución con menos huecos que sí puede llenarse;
  - sin fotos, se muestra el bloque neutro.
- **La exportación copia solo las fotos usadas.** Desaparecen los topes fijos de 5 fotos por casa en flyers y 3 en catálogos; manda el número de huecos.

## Capabilities

### New Capabilities
<!-- Ninguna. -->

### Modified Capabilities
- `catalog-documents`: nueva elección de distribución y fotos por casa en cada documento.
- `document-export`: la regla de fotos de "Contenido opcional sin huecos" cubre las distribuciones que no pueden llenarse.

## Impact

- **Base de datos:** migración 6, con `documento_casa.distribucion` (texto, nulo = automática) y `documento_casa.fotos` (JSON con ids de foto por hueco). Al guardar un catálogo se conservan las elecciones de las casas que siguen en él.
- **API:**
  - Nuevo `PUT /api/documentos/{id}/casas/{casa_id}/fotos` con `{distribucion, fotos}`.
  - `GET /api/documentos/{id}` devuelve la elección y la distribución efectiva de cada casa.
  - Nuevo `GET /api/distribuciones`.
- **Código:**
  - `src/documents/document_service.cpp`;
  - `document_context.cpp` (resolución de huecos);
  - un catálogo de distribuciones parecido a `formats.cpp`;
  - `templates/parciales/_fotos.html` y `templates/base.css`.
- **Interfaz:** editor de documentos (`web/js/documentos.js` y `web/index.html`), con un selector de distribución con esquemas y la elección de foto por hueco.
- **Depende de:** `redesign-document-templates`, por la zona de fotos con `data-distribucion`.
- **Fuera de alcance:**
  - colocación libre de fotos, que queda para `add-document-designs`;
  - el encuadre o punto focal de cada foto;
  - los pies de foto en el documento.
