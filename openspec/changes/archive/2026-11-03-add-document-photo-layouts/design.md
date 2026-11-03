# Design

## Context

- `documento_casa (documento_id, casa_id, orden, descripcion_corta)` guarda la relación entre un documento y sus casas; un flyer tiene una sola fila.
- `DocumentService::write_houses` reescribe todas las filas del catálogo (DELETE + INSERT) al guardar.
- `DocumentContextBuilder::snapshot` toma las primeras `kFlyerPhotosPerHouse` (5) o `kCatalogPhotosPerHouse` (3) fotos y copia todas a `assets/` al exportar, aunque la plantilla solo usa la primera.
- Tras `redesign-document-templates`, `_fotos.html` dibuja `.zona-fotos[data-distribucion]` con un `.hueco` por foto y la rejilla interna sale de CSS.
- El editor de documentos (`web/js/documentos.js`) ya carga las fotos de las casas incluidas (`housePhotos`, para la portada) con miniaturas `url_min`.

## Goals / Non-Goals

**Goals:**
- Que la elección sea por documento y por casa, sin tocar la casa.
- Que añadir una distribución sea editar JSON y CSS, sin recompilar.
- Que el documento nunca muestre huecos vacíos, por mucho que cambien las fotos de la casa.

**Non-Goals:**
- Colocación libre de fotos en la página: es cosa de `add-document-designs`.
- Encuadre o punto focal, pies de foto y fotos de otras casas en un hueco.

## Decisions

### D1. `templates/distribuciones.json`
```json
[{"id": "una", "nombre": "Una foto", "huecos": 1},
 {"id": "principal-1", "nombre": "Principal + 1", "huecos": 2},
 {"id": "principal-2", "nombre": "Principal + 2", "huecos": 3},
 {"id": "principal-3", "nombre": "Principal + 3 en tira", "huecos": 4},
 {"id": "mosaico-4", "nombre": "Mosaico de 4", "huecos": 4}]
```
- La carga y la validación siguen el patrón de `formats.cpp`. Hay un `DistributionCatalog` y `GET /api/distribuciones`.
- **Distribución reducida:** la de más huecos con `huecos ≤ fotos disponibles`; si empatan, la primera del archivo.
- **Automática:** la de mayor número de huecos que no supere `min(fotos, 4)`, con preferencia por `principal-*` sobre `mosaico-4`. Es una regla fija en código, porque es la especificada.
- **Dibujo:** cada distribución tiene en `base.css` una rejilla por formato. Ejemplos: `principal-2` es principal 2/3 más dos apilados en 4:5 y 9:16, y principal arriba más dos abajo en la columna alta de 16:9; `principal-3` lleva la principal y una tira de 3. El hueco principal es siempre el primero del DOM.

### D2. Almacenamiento en `documento_casa`
Migración 6:
```sql
ALTER TABLE documento_casa ADD COLUMN distribucion TEXT;               -- NULL = automática
ALTER TABLE documento_casa ADD COLUMN fotos TEXT NOT NULL DEFAULT '[]'; -- [id_foto, ...] por hueco
```
- Se usa JSON y no una tabla `documento_casa_foto` porque la lista es corta (≤ 4), se lee y escribe entera y no se consulta por foto.
- Las fotos eliminadas no se limpian con una clave foránea: se ignoran al resolver (D4).
- Una distribución desconocida en la base, por ejemplo porque se quitó del JSON, se trata como automática.
- `write_houses` pasa a ser un upsert:
  - `INSERT ... ON CONFLICT (documento_id, casa_id) DO UPDATE SET orden, descripcion_corta`;
  - luego `DELETE` de las casas que ya no están.
  - Así, las columnas de fotos de las casas que siguen se conservan.

### D3. API
`PUT /api/documentos/{id}/casas/{casa_id}/fotos` con `{"distribucion": "principal-2" | null, "fotos": [12, 7, 30]}`.
- **Validación:**
  - la casa pertenece al documento;
  - la distribución existe o es `null`;
  - las fotos son ids de esa casa y no se repiten;
  - `fotos.length ≤ huecos`;
  - con `null`, `fotos` se vacía.
- **Huecos parciales:** se admite `fotos` más corta que `huecos`; los huecos sin foto se llenan como en D4.
- **Respuesta:** el documento completo, como el resto de endpoints. Cada casa de `GET /api/documentos/{id}` incluye `fotos_eleccion` `{distribucion, fotos}` y `fotos_efectivas` `{distribucion, fotos: [{id, url_min}]}`, para que el editor pinte lo que saldrá.
- Es un endpoint aparte del `PUT` del documento porque el flyer no envía `casas` al editarse y porque la elección se guarda al instante, como la portada.

### D4. Resolución de huecos (función pura)
`resolve_photo_slots(distribution|null, chosen_ids, house_photos_in_order, catalog) → {distribution, photos}`:
1. Si la distribución es `null`, se toma la automática por número de fotos (D1).
2. Se quitan de la elección las fotos que ya no existen y las repetidas.
3. Si `fotos de la casa < huecos`, se toma la distribución reducida.
4. Se llenan los huecos en orden: primero la foto elegida para ese hueco, si sigue existiendo; si no, la siguiente foto de la casa en su orden que no esté usada.

`DocumentContextBuilder` la llama por casa. Sustituye a los topes `kFlyerPhotosPerHouse` y `kCatalogPhotosPerHouse`, que se eliminan, y solo añade a `snap.assets` las fotos resueltas. El contexto queda así: `casa.fotos = [...]` (en el orden de los huecos), `casa.distribucion = "<id>"` y `casa.foto_principal = fotos[0]`, que se mantiene por compatibilidad con la portada.

### D5. Interfaz
En el editor, cada casa (el bloque único del flyer o cada fila del catálogo) tiene una sección "Fotos":
- **Esquemas:** fila de botones con un esquema CSS de cada distribución más "Automática".
- **Huecos:** debajo, el esquema elegido a tamaño mayor, con la miniatura de cada hueco. Al pulsar un hueco se despliega la tira de fotos de la casa; la foto elegida se marca y las usadas en otros huecos se ven atenuadas y no se pueden elegir.
- **Guardado:** cada cambio llama al endpoint de D3 y refresca la vista previa, igual que la portada.

## Risks / Trade-offs

- [Con 4 fotos en 4:5, los huecos de la tira son pequeños] → La tira de `principal-3` tiene una altura mínima por formato y la tarea 3.2 lo revisa en PDF. Si no convence, la automática se limita a `principal-2`, ajustando la regla y su escenario.
- [El upsert cambia un código ya probado] → Los tests actuales de catálogo (orden, descripción corta, eliminación de casa) deben seguir pasando, más el de conservar la elección.
- [Una foto vertical en un hueco apaisado se recorta mucho] → Se acepta con `object-fit: cover`. El encuadre queda fuera de alcance y anotado para `add-document-designs`.
