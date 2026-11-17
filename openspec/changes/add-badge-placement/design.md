# Design

## Context

Hoy el recorte tiene dos capas (ver proposal.md): `DocumentContextBuilder::for_format` corta `casa.badges` a `formato.max_badges` y deja `badges_restantes`, y el script de `_fin.html` oculta más badges si la página desborda, actualizando el "+N". Las páginas de fotos (`_pagina_fotos.html`) no incluyen `_badges.html`. Cada casa del documento es una fila de `documento_casa`; en el catálogo de una casa su columna `paginas` guarda `[{distribucion, fotos, pie}]`. Los badges de una casa vienen de `resolve_badges` y se identifican por `feature_id`.

## Goals / Non-Goals

**Goals:**
- Que el usuario elija entre mostrar todos los badges, recortar (como hoy) o repartirlos por páginas.
- Garantizar por construcción que un badge no se repite en el documento.

**Non-Goals:**
- Repartir badges en flyers o catálogos de varias casas (solo tienen una página por casa).
- Reordenar badges, o elegir cuáles se ocultan en modo "Recortar".
- Un modo distinto por casa dentro de un mismo documento.

## Decisions

**1. El modo vive en `documento_casa.badges_modo`** (`'todos'` por defecto, `'recortar'`, `'repartir'`), aplicado a todas las casas del documento desde un único control. Alternativa: columna en `documento`; se descarta porque `documento_casa` ya es donde viven las opciones por casa y la migración de `paginas` ya lo toca. Migración nueva (versión siguiente a la última) con `ALTER TABLE ... ADD COLUMN badges_modo TEXT NOT NULL DEFAULT 'todos'`, con copia de seguridad como las demás.

**2. La asignación se guarda dentro de cada página**: `paginas[i].badges = [feature_id, ...]` (solo en páginas de fotos; la portada no guarda lista). La portada muestra "todos menos los asignados". Así no hay forma de repetir un badge: lo que no está asignado cae en la portada. Alternativa: lista explícita en la portada; se descarta porque exigiría mantenerla sincronizada al cambiar las características de la casa. Un `feature_id` que ya no es badge de la casa se ignora al dibujar (`DocumentService` no conoce los badges de la casa, así que no se purga al guardar).

**3. Validación en `set_pages`**: `badges` debe ser lista de enteros; un id repetido en dos páginas se rechaza con mensaje por página (como las fotos repetidas). En la UI, asignar un badge a una página lo quita antes de las demás, así el rechazo solo ocurre con peticiones directas.

**4. "Automática" y quitar página**: el reparto automático conserva `pie` (ya implementado) y `badges` por número de página; los de un número inexistente se descartan y por tanto vuelven a la portada. Quitar una página elimina su entrada, con el mismo efecto.

**5. Contexto de plantilla**: `for_format` solo aplica el tope si el modo es `recortar`; si no, `badges_restantes = 0`. Con `repartir`, la entrada de portada recibe sus badges restantes y cada entrada de fotos recibe los suyos (`badges`, `badges_total`), con `badges_modo` expuesto a la plantilla. En `todos`, las entradas de fotos reciben una lista vacía.

**6. Plantillas y ajuste**: `_pagina_fotos.html` incluye `_badges.html` entre el título/zona de fotos y el pie. `.badges` lleva `data-modo`. En `_fin.html`, si el modo no es `recortar`, la escalera de ajuste no oculta badges: acorta la descripción hasta 2 líneas, la oculta y, si sigue desbordando, reduce `--badge-escala` (hasta 0,7) con `base.css` aplicándola al tamaño de fuente y relleno del badge. En `recortar` queda como está. En `todos` y `repartir` desaparece el tope de respaldo de alto máximo de `.badges` solo en la portada; en páginas de fotos el contenedor puede crecer y la zona de fotos cede el espacio.

**7. API y UI**: un endpoint `PUT /api/documentos/:id/badges` con `{modo}` (valida contra el tipo de documento: flyer/multicasa → `todos|recortar`; una casa → `todos|repartir`) y la asignación por página viaja en el `PUT` de páginas que ya existe. La UI añade un selector de modo en el editor del documento y, en modo "Repartir", una lista de chips de badges por página de fotos con los no asignados marcados como "En portada".

## Risks / Trade-offs

- [Muchos badges en una página de fotos reducen el espacio de fotos] → la zona de fotos usa el espacio sobrante tras badges, pie y contacto; el ajuste reduce el tamaño de los badges antes que tocar las fotos. Revisar con 14+ badges largos en los tres formatos.
- [Cambia la salida de los documentos existentes (de recortados a todos)] → es lo que se pide; el usuario puede volver a "Recortar" en flyer y catálogo de varias casas.
- [En modo "Todos" la descripción puede desaparecer en casas con muchísimos badges] → orden fijo: línea a línea hasta 2, luego ocultar, luego reducir badges; descrito en el spec de `document-export`.

## Migration Plan

Aplicar la migración al arrancar (con copia de seguridad previa, ya existente). Las filas existentes quedan en `todos`; los JSON `paginas` sin `badges` se leen como lista vacía. Marcha atrás: restaurar la copia de seguridad.
