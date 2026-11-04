## Context

Hoy no hay ningún almacenamiento de imágenes de negocio. Las fotos pasan por `process_photo`, que compone el alfa sobre blanco y devuelve JPEG, así que no sirve tal cual para un logo con transparencia. Los ajustes son clave-valor (`settings_service`, tabla de definiciones) y las portadas subidas viven en `data/documentos/<id>`. El contacto se arma en `document_context.cpp` y se pinta en `_contacto.html` (`.pie`), incluido desde `flyer.html`, `_pagina_casa.html` y `_portada.html`. La exportación copia los archivos de `snap.assets` a `assets/`.

## Goals / Non-Goals

**Goals:** subir y quitar un logo en Ajustes; verlo en portada y pie, con transparencia, en vista previa y exportación.

**Non-Goals:** SVG, varios logos, recorte o edición de la imagen, elegir la posición. Si luego existe el lienzo de diseños, el logo pasará a ser un elemento más (otro change).

## Decisions

1. **Almacenamiento:** un único archivo `data/logo/logo.png`; un JPEG subido se convierte a PNG al guardarlo. Sin columna nueva en la base: la presencia se deduce del archivo. Descartado: blob en la BD, que obliga a una migración y no aporta nada.
2. **Procesado:** función nueva `process_logo` en `imaging/`, reutilizando `stb_image` y `stb_image_write`, ya compilados. Decodifica, valida tipo, tamaño y píxeles, reduce a ≤ 800 px de lado mayor sin ampliar y re-codifica conservando el alfa (PNG). No reutiliza `process_photo` porque este aplana el alfa.
3. **API:** `POST /api/ajustes/logo` (multipart, campo `archivo`), `DELETE /api/ajustes/logo`, `GET /api/ajustes/logo` → `{existe, ancho, alto, version}` y `GET /media/logo` con `Cache-Control: no-cache`, como la portada. El logo no pasa por `PUT /api/ajustes`.
4. **Contexto de plantillas:** `document_context` añade `logo: {src, ancho, alto}` o `null`. En vista previa `src` es `/media/logo?v=<version>`; en exportación es `assets/logo.<ext>` y se añade a `snap.assets`.
5. **Plantillas:** nuevo parcial `_logo.html`. En `_contacto.html` el logo va al inicio del `.pie`, y el bloque se renderiza si hay contacto **o** logo. En `_portada.html` va en el `.panel`, sobre el título. CSS: `max-height` proporcional a `--alto-pie` y `object-fit: contain`, para no alterar el alto del pie ni el ajuste de contenido existente.

## Risks / Trade-offs

- Un logo oscuro puede perderse sobre un color primario oscuro (el pie usa el primario). Se acepta en esta versión; Ajustes lo advierte con un texto de ayuda.
- Un logo con fondo blanco opaco se verá como un recuadro sobre el pie. Mitigación: ayuda en Ajustes que recomienda fondo transparente.
- El ajuste de contenido mide alturas; el logo con altura acotada no debe cambiarlas. Se verifica con los tests de render de formatos.
- Reemplazar el logo conserva el nombre de archivo: `?v=` y `no-cache` evitan una caché obsoleta.
