# Design

## Context

- **Plantillas:** `flyer.html`, que repite `_casa.html` por casa, y `catalogo.html`, que añade la portada y luego `_casa.html` por casa. Comparten `base.css`, con reglas sueltas por formato (`.formato-X .casa .titulo { font-size }`).
- **Contexto:** lo arma `DocumentContextBuilder`:
  - `casa.datos` es una lista `{etiqueta, valor}`;
  - `casa.badges` es una lista `{texto, rol, icono}`, recortada a `max_badges` en `for_format`;
  - `contacto` es un objeto plano.
- **Escape:** `TemplateEngine` escapa todo el texto salvo las claves `*_css` de primer nivel.
- **Iconos:** las características guardan un nombre de icono validado (`[a-z0-9-]`, ≤ 40). Los SVG de Lucide están en `web/vendor/icons/` y se encuentran con `resolve_web_dir`. La lista de la UI nombra `droplet` y `building`, que no existen en esa carpeta.
- **Requisitos previos:**
  - Tras `fix-document-export`, el HTML exportado aplica las reglas de formato (`modo-export`).
  - Tras `add-theme-contrast`, existen `--color-sobre-*` y `--color-*-texto`.

## Goals / Non-Goals

**Goals:**
- Una composición clara y publicable en los tres formatos, con jerarquía: foto, precio y título, datos, badges, descripción y contacto.
- Que nunca se corte lo esencial y que el ajuste sea idéntico en la vista previa, el HTML y el PDF.
- Dejar la zona de fotos y la escala tipográfica listas para varias fotos y para diseños alternativos.

**Non-Goals:**
- Varias fotos por página: es cosa de `add-document-photo-layouts`.
- Varios diseños elegibles y diseñador libre: es cosa de `add-document-designs`.
- Varias casas por página, QR, logo, formato de números y PNG para Instagram.

## Decisions

### D1. Maquetas antes de plantillas
Antes de tocar `templates/`, se hacen maquetas HTML estáticas de un flyer y de una portada en los tres formatos, con los datos reales de la casa del usuario y su tema. Se capturan a PNG con `msedge --headless --screenshot --window-size=W,H` y el usuario las aprueba.
- *Por qué:* el rediseño es subjetivo y rehacer plantillas Inja con su contexto es más caro que iterar sobre HTML estático.

### D2. Rejilla por zonas y escala por variables
Cada página es una rejilla con áreas nombradas: `fotos`, `cabecera`, `datos`, `badges`, `texto` y `pie`.
- **Formatos.** Cada formato define `grid-template-areas`, filas y columnas, y una escala en variables (`--t-titulo`, `--t-precio`, `--t-dato`, `--t-texto`, `--t-badge`, `--esp`) sobre `.formato-<id>`. Las reglas de los elementos solo usan variables.
  - *Por qué:* hoy cada tamaño se repite por formato; con variables, un formato nuevo en `formatos.json` solo necesita un bloque de variables y su rejilla. Además, `add-document-designs` podrá redefinirlas.
- **Instagram 4:5.** Fotos 50 %, con el contenido debajo y `pie` como banda inferior de altura fija.
- **Móvil 9:16.** Fotos 44 %, con el contenido debajo y más aire.
- **Landscape 16:9.** Fotos en una columna del 55 % a toda altura, con el contenido en la otra columna y el `pie` al final de esa columna.
- **Sobre la foto:**
  - un velo en degradado inferior de `rgba(0,0,0,.55)` a transparente;
  - las etiquetas de operación y estado arriba a la izquierda;
  - el precio como "etiqueta" abajo a la izquierda, con fondo secundario y `--color-sobre-secundario`.
  - Así, su contraste no depende de la foto.

### D3. Encaje con un script síncrono al cargar
CSS no puede acortar un texto con "…" hasta el espacio que quede, ni decidir cuántos badges caben. Se añade en `_fin.html` un script en línea, sin dependencias, que corre al leerse, en `load` y otra vez en `document.fonts` `loadingdone`, `resize` y `beforeprint`. Por cada `.pagina`:
1. **Título completo.** Si el título no cabe en sus líneas (`--titulo-lineas`: 2 en la casa, 3 en la portada), baja `--titulo-escala` de 5 en 5 % hasta el 60 %. Si aun así no cabe, sube `--titulo-lineas`. Así un título de 200 caracteres (el máximo) se ve entero.
2. Si la página, el área `texto` o el área `badges` desborda, baja `--lineas` de uno en uno hasta un mínimo de 2.
3. Si aún desborda, oculta badges desde el final y actualiza "+N" con `data-total`.
4. Solo si sigue desbordando sin badges, oculta la descripción y vuelve a mostrar los badges que quepan.
5. Si ocultar badges dejó sitio, vuelve a subir `--lineas` mientras quepa.
6. No toca el precio, los datos ni el pie.

- **Fuentes.** En Edge headless la primera maquetación ocurre en `load`. Si el script esperase a `load`, las fuentes se pedirían después y `load` no las esperaría (`document.fonts.status` seguía en `"loading"`). Por eso el script mide nada más leerse: eso obliga a maquetar y las fuentes se piden antes de `load`. Además, se vuelve a encajar en `loadingdone`. La tarea 3.3 verificó en los 3 formatos que el PDF y la vista previa tienen el mismo reparto.
- **Selectores.** El script solo busca hijos directos de la página (`:scope > .texto`, `:scope > .badges`). La primera versión encontraba con `.texto` la dirección de la ubicación, que también usaba esa clase; ahora esa clase es `direccion`.

- **Orden:** el de la spec "Estructura de páginas": primero se acorta la descripción y después se reducen los badges. La primera versión de este diseño ocultaba la descripción antes de quitar badges, y eso contradecía el escenario "Casa con todo al máximo" ("descripción acortada" y "+N"). Se corrigió al revisar las maquetas.
- **Escala:** mide con `--escala` a 1, que es el tamaño del PDF, porque el HTML exportado se ve en pantalla con `zoom`.
- **Badges:** con el script activo (clase `encajado` en `<html>`), desaparece su tope de respaldo y ocupan el sitio que quede.

- **Por qué `load`:** las fuentes `@font-face` usadas empiezan a cargarse antes del `load`, y Chromium retrasa ese evento hasta que llegan. Los manejadores de `load` terminan antes de que Edge headless imprima. Así, el PDF recibe el ajuste ya hecho con las métricas reales.
- **Sin JavaScript** (por ejemplo, al abrir el HTML con los scripts bloqueados): quedan `-webkit-line-clamp: var(--lineas)` con el máximo del formato y un `max-height` en el área de badges. Se recorta, pero no se desborda.
- *Alternativa descartada:* calcular el encaje en C++. No conoce las métricas de las fuentes elegidas por el usuario.
- *Alternativa descartada:* `--virtual-time-budget` en Edge. No hace falta si el ajuste corre en `load`.

### D4. Iconos SVG en línea
Hay una nueva `IconLibrary`, que carga bajo demanda y guarda en memoria, sobre `web/vendor/icons/`.
- **Limpieza.** Por cada nombre válido devuelve el SVG sin prólogo XML ni comentarios, con `class="icono" aria-hidden="true"` y sin `width`/`height`. El tamaño lo pone el CSS (`1em`) y el color llega por `stroke="currentColor"`.
- **Contexto.** El constructor de contexto añade `icono_svg` a badges, datos y elementos de contacto.
- **Escape.** `TemplateEngine` deja de escapar cualquier clave que termine en `_svg`, a cualquier profundidad. Es seguro porque el contenido solo puede venir de archivos de `web/vendor/icons/` elegidos por un nombre validado: el texto del usuario nunca llega a una clave `_svg`.
- *Alternativa descartada:* `<img src="assets/iconos/x.svg">` no hereda `currentColor`.
- *Alternativa descartada:* `mask-image` necesita copiar los archivos y su impresión es menos predecible.
- **Iconos nuevos** de Lucide:

| Uso | Iconos |
|---|---|
| Datos | `layers` (niveles), `land-plot` (terreno) |
| Contacto | `phone`, `message-circle`, `mail`, `globe`, `at-sign`, `thumbs-up` (Facebook) |
| Corrección de la lista | `droplet`, `building` |

Todos son de Lucide 1.65.0. Los 40 iconos ya vendorizados son idénticos byte a byte a los de esa versión, que ya no incluye `facebook` (eliminó los iconos de marcas).

### D5. Cambios de contexto
- `casa.datos[]` gana `icono_svg`. La correspondencia es cuartos → `bed-double`, baños → `bath`, comedores → `utensils`, niveles → `layers`, área construida → `ruler` y terreno → `land-plot`.
- `casa.badges[]` gana `icono_svg`, o `null` si la característica no tiene icono.
- `contacto` pasa a `{nombre, items: [{tipo, texto, icono_svg}]}`, manteniendo el orden actual. Se quitan las claves planas, porque solo las usa `_contacto.html`. `texto` es solo el valor, sin prefijos como "Tel." o "WhatsApp": el tipo lo indica el icono.
- `casa.pagina` (empieza en 1) y `documento.total_casas` sirven para la cabecera del catálogo.
- `casa.badges_total` (antes del recorte) acompaña a `badges_restantes`, para que el script de D3 pueda recalcular "+N".

### D6. Zona de fotos como componente
`_fotos.html` dibuja `<div class="zona-fotos" data-distribucion="una">` con un hueco `.hueco` por foto. Hoy solo hay uno, con la foto principal o el bloque neutro. La rejilla interna depende de `data-distribucion`, y `add-document-photo-layouts` solo añade distribuciones.

### D7. Parciales
```
parciales/
  _inicio.html  _fin.html (+ script de encaje)
  _pagina_casa.html   (sustituye a _casa.html: rejilla y áreas)
  _fotos.html  _etiquetas.html  _precio.html  _cabecera.html  _datos.html
  _badges.html  _descripcion.html  _contacto.html  _cabecera_catalogo.html
  _portada.html
```

### D8. Navegación por páginas en la vista previa
La tarea 1.1 mostró que la vista previa de un catálogo solo enseña la portada. El iframe mide una página y la raíz tiene `overflow: hidden`, así que las páginas de las casas no se pueden ver.
- **Selector.** En Documentos, bajo la vista previa, un selector "‹ Portada ›" o "‹ Casa n / N ›". Usa la misma numeración que la cabecera de la página ("2 / 4"), no la de las páginas con la portada, para que no haya dos números distintos para la misma página.
  - Las páginas se cuentan en el propio iframe, con las `.pagina` que tiene al cargar. La función pura `previewPage` (`web/js/paginas.js`, probada con Node) decide la página, su texto y su posición.
  - Para mostrar la página n, el iframe se desplaza por script hasta su `offsetTop`. El `overflow: hidden` impide el scroll del usuario, pero no el desplazamiento por script.
  - El iframe es del mismo origen (`/render/...`), así que la página padre puede leerlo.
- **Estado.** La página elegida se conserva al refrescar la vista previa y al cambiar de formato, ajustada a N. Con una sola página, el selector no aparece.
- *Alternativa descartada:* renderizar en el servidor solo la página pedida. Duplicaría la plantilla y el encaje, y la vista previa dejaría de ser el mismo HTML que se exporta.

## Risks / Trade-offs

- [El script de encaje no corre antes de imprimir en alguna versión de Edge] → La tarea 3.3 lo verifica con el caso extremo comparando vista previa y PDF. Si falla, queda el recorte por CSS de D3, que no desborda.
- [Fuentes con métricas muy distintas (títulos muy anchos) rompen la rejilla] → El script reduce el título hasta el 60 % y, si hace falta, le da más líneas; el resto de la página se adapta (descripción y badges). Sin JavaScript, el título se corta con "…" en sus líneas.
- [`land-plot`, `layers` o `facebook` no existen en la versión de Lucide vendorizada] → Se elige el equivalente más cercano de la misma versión y se anota en las tareas. Los iconos de marca son opcionales.
- [Cambiar `contacto` rompe plantillas editadas a mano por el usuario] → Las plantillas no son todavía editables por el usuario. Se documenta en el CHANGELOG del README.
