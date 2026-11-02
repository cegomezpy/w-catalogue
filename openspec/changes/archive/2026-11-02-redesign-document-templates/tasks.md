# Tasks

## 1. Diagnóstico y maquetas

- [x] 1.1 Reproducir los badges ausentes en el catálogo. Con una copia de `build/data` en el scratchpad, crear un catálogo con la casa del usuario, exportarlo y revisar el PDF y el HTML. Anotar aquí la causa confirmada: recorte por `overflow` u otra.
  - **Causa confirmada: no es el recorte.** Con la casa del usuario (14 badges), la página de la casa del catálogo muestra los badges en el HTML y en el PDF de los tres formatos (8 + "+6" en 4:5, 10 + "+4" en 16:9 y 9:16). Lo que falla es la **vista previa de la app**: el iframe mide una página y `:root:has(body.modo-preview)` tiene `overflow: hidden`, así que de un catálogo solo se ve la portada; las páginas de las casas, con sus badges, no se pueden ver.
  - **Otro fallo encontrado:** en Instagram 4:5 la descripción corta desaparece. `.descripcion` tiene `overflow: hidden`, así que su altura mínima en el flex es 0 y se encoge hasta 0 cuando el contenido no cabe; el contacto queda justo al borde.
  - Nota: con un perfil de Edge nuevo, los dos primeros PDF agotaron los 34 s; con el perfil ya creado, los tres salen en 4 s.
- [x] 1.2 Hacer las maquetas estáticas de D1 (flyer en los 3 formatos y portada de catálogo en 4:5) con los datos y el tema del usuario, y capturarlas a PNG con Edge headless. Verificar presentándolas al usuario; no seguir sin su aprobación y anotar aquí los cambios que pida.
  - **Aprobadas sin cambios** (2026-10-30). Se hicieron también la portada en 16:9 y 9:16, la portada sin imagen, la página de casa del catálogo con "2 / 4" y el flyer 4:5 con el tema por defecto. Las maquetas ya llevaban el CSS y el script de encaje candidatos.
  - Decisiones aceptadas al revisarlas:
    - el contacto muestra solo el valor, sin "Tel." ni "WhatsApp": el icono indica el tipo;
    - Facebook usa `thumbs-up`, porque Lucide 1.65.0 ya no tiene iconos de marcas;
    - el encaje sigue el orden de la spec y se corrige D3;
    - se añade la tarea 3.4: navegación por páginas en la vista previa.

## 2. Contexto e iconos

- [x] 2.1 Vendorizar los iconos de D4 (`layers`, `land-plot`, `phone`, `message-circle`, `mail`, `globe`, `at-sign`, `droplet`, `building` y, si existe, `facebook`) de la misma versión de Lucide. Verificar con un test que cada nombre de la lista `ICONS` de `caracteristicas.js` tiene su archivo en `web/vendor/icons/`.
  - Lucide 1.65.0, sacados de `icons/` del repositorio, con el mismo formato que los existentes. `facebook` no existe en esa versión: se usa `thumbs-up`. El `LICENSE` ya tenía el texto completo de esa versión y no cambia. El test está en `tests/test_icons.cpp`.
- [x] 2.2 Implementar `IconLibrary` (carga, caché, limpieza del SVG y nombre inválido o inexistente → vacío). Verificar con tests: SVG sin prólogo, con `class="icono"`, sin `width`, y `../x` → vacío.
  - `src/documents/icon_library.*`.
    - Usa el mismo validador de nombres que las características: `icon_name_ok`, que pasa de `feature_service.cpp` a `feature.hpp`.
    - Solo quita `width` y `height` de la raíz; los `<rect>` internos los conservan.
    - La caché recuerda también los nombres que no existen.
  - En `main.cpp` se crea sobre `resolve_web_dir(...)/vendor/icons`.
- [x] 2.3 Hacer que `TemplateEngine` no escape las claves `*_svg` a ninguna profundidad. Verificar con un test que un texto de usuario con `<script>` sigue escapado y un `icono_svg` anidado no.
  - Un `*_svg` vacío pasa a null, igual que el resto de textos. El test está en `test_documents.cpp`.
- [x] 2.4 Ampliar el contexto según D5: `icono_svg` en datos, badges y contacto; `contacto.items`; `casa.pagina`; `documento.total_casas`; `badges_total`. Verificar con tests de contexto, incluido un badge sin icono (`icono_svg` null), y actualizando los tests existentes de contacto.
  - Se añade también `casa.ubicacion.icono_svg` (`map-pin`), que aparece en las maquetas aprobadas.
  - `contacto.nombre` es null si está vacío, y `contacto` es null si no hay ni nombre ni ningún dato.

## 3. Plantillas

- [x] 3.1 Reescribir `base.css` con la rejilla por áreas y las variables de escala por formato (D2), los colores de `add-theme-contrast` y el velo y las etiquetas sobre la foto. Reorganizar los parciales según D7 y crear `_fotos.html` con `data-distribucion="una"` (D6). Verificar con los tests de render: sin secciones vacías en la casa mínima, una sola `.pagina` por flyer, y portada más N páginas en el catálogo.
  - `base.css` es el de las maquetas aprobadas.
    - Las áreas usan margen en vez de `row-gap`, así un área sin datos no deja hueco.
    - Sobre la foto todo lleva fondo del tema.
  - Se quitan `_casa.html`, `_foto.html` y `_ubicacion.html`; la ubicación pasa a `_cabecera.html`. `_barra_pdf.html` se mantiene.
  - `formatos.json` no necesita campos nuevos: la escala de cada formato son variables CSS, como dice D2.
- [x] 3.2 Implementar la portada y la cabecera del catálogo con "n / total". Verificar con un test de render de un catálogo de 4 casas que la segunda página contiene "2 / 4" y el título del catálogo, y con otro test que un catálogo con una casa con badges contiene `class="badges"` en su página.
  - Los dos tests recorren los 3 formatos. La portada es un panel del tema sobre la imagen a sangre (o el bloque neutro), con la banda de contacto al pie.
- [x] 3.3 Implementar el script de encaje de D3 y el recorte por CSS de respaldo. Verificar exportando a PDF la casa extrema del escenario "Casa con todo al máximo" en los 3 formatos: con Read del PDF, comprobar que el título, el precio, los datos y el contacto están completos y que "+N" coincide con lo que se ve en la vista previa del mismo formato.
  - Casa extrema: título de 72 caracteres, 6 datos, 14 badges largos, 1500 caracteres de descripción y los 6 datos de contacto. Resultado, idéntico en el PDF y en la vista previa:
    - 4:5: 6 badges + "+8" y descripción a 2 líneas;
    - 16:9: 10 + "+4" y 3 líneas;
    - 9:16: 10 + "+4" y 2 líneas.
  - El título, el precio, los datos y el contacto (3 líneas) salen completos. Con un título de 200 caracteres (el máximo), en 16:9 sale entero en 5 líneas.
  - Corregido en el camino (ver D3):
    - la clase `texto` de la dirección hacía que el script midiera el elemento equivocado;
    - las fuentes no estaban cargadas en `load`;
    - el título se cortaba con "…", contra la spec ("siempre completo");
    - en 9:16 la escala de datos baja de 34 a 32 px, porque "450.5 m²" y "1200 m²" casi se tocaban.
  - Test de render: hay un solo `class="texto"` por página y el script y el respaldo por CSS están en el HTML.

- [x] 3.4 Navegación por páginas en la vista previa (D8): en un documento de más de una página, un selector "Portada" / "Casa n / N" con anterior y siguiente que lleva el iframe a esa página. Se conserva al refrescar y al cambiar de formato, y no aparece en un flyer. Verificar con un test de JS de la función que calcula la página y su posición, y pedir al usuario que lo pruebe en la app (4.1).
  - Código: `web/js/paginas.js` (`previewPage`, pura) y `tests/js/paginas.test.js`, registrado en CTest como `web_paginas`. En `documentos.js`, `onPreviewLoad` (en el `@load` del iframe) y `showPreviewPage`; la página vuelve a la portada al abrir otro documento.
  - El texto es "Portada" o "Casa n / N", con la misma numeración que la cabecera de la página (spec y D8 ajustados).
  - Verificado además con un arnés en Edge headless: el catálogo servido por HTTP en un iframe de una página, como en la app. El desplazamiento por script funciona con `overflow: hidden`, la página visible coincide con el texto ("Casa 1 / 2" muestra la cabecera "1 / 2") y una página fuera de rango se ajusta a la última.
  - Al revisarlo apareció un fallo del encaje del título y se corrigió (ver D3): los rasgos de Playfair Display contaban como título cortado y uno corto se reducía. Ahora solo cuenta si falta al menos media línea.
  - Falta la prueba del usuario en la app (4.1).

## 4. Verificación integrada

- [x] 4.1 Exportar el flyer y un catálogo de al menos 2 casas del usuario en los 3 formatos, con su tema y con el tema por defecto. Revisar los PDF frente a las maquetas aprobadas y pedir al usuario la validación final de la vista previa en la app.
  - Hecho (2026-10-30), salvo la validación del usuario:
    - 12 PDF generados: el flyer y el catálogo, en los 3 formatos y con los 2 temas. El usuario solo tiene una casa, así que el catálogo usa la suya más la casa extrema, creada en la copia de los datos.
    - Diagnóstico tras cargar las fuentes: ninguna página desborda. El título de la casa del usuario va a tamaño completo y sus badges son 8 + "+6" en 4:5 y 10 + "+4" en 16:9 y 9:16.
    - Los PDF coinciden con las maquetas aprobadas.
    - `dist/WCatalog` actualizado con `cmake --install`.
  - Validado por el usuario en la app (2026-11-02): vista previa del flyer y del catálogo con el selector de páginas.
