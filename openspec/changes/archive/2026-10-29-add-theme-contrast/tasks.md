# Tasks

## 1. Cálculo de contraste

- [x] 1.1 Crear `tests/fixtures/contraste.json` con los casos de D3: tema del usuario (`#D6E7FF`, `#2F2B28`, `#010042`), tema por defecto, `#777777`, blanco, negro y grises límite. Cada caso lleva el color esperado ("sobre" o acento). Para los acentos se comprueba además: contraste ≥ 3:1, ajuste en la dirección correcta y mismo tono (H ±1°, o el error de redondear a `#RRGGBB` si el resultado es casi gris: 120°/(máx−mín), con máx y mín en 0–255).
- [x] 1.2 Implementar en C++ luminancia, contraste, color "sobre" y acento ajustado (D2), y añadir las cinco variables a `build_theme_css` (D1). Verificar con `tests/test_theme.cpp` recorriendo el fixture y con un test que comprueba las variables en `/api/tema.css`. Anotar los valores derivados del tema por defecto para los fallbacks de `base.css`.
- [x] 1.3 Implementar `web/js/contraste.js` (UMD, como `coords.js`) y `tests/js/contraste.test.js` sobre el mismo fixture, y registrarlo en CTest. Verificar con `ctest -R web_` en verde.

## 2. Documentos

- [x] 2.1 Sustituir en `templates/base.css` todos los colores de texto fijos y las combinaciones de colores del tema según la tabla de D4, añadir la regla de `.badge.secundario` y quitar la `opacity` de los textos. Verificar con un test de render que el CSS publicado no contiene `color: #fff`, `color: #1b1b1f` ni `opacity:` en reglas de texto (salvo la barra "Guardar como PDF", que solo se ve en pantalla y tiene fondo fijo; su botón sí usa `--color-sobre-secundario`), y que cada `.badge.<rol>` declara `color: var(--color-sobre-…)`.
- [x] 2.2 Exportar un flyer con el tema del usuario y con el tema por defecto y revisar el PDF con Read: la ubicación, la descripción, las etiquetas de los datos, el contacto y los badges de los tres roles se leen. Guardar las dos capturas en el scratchpad para compararlas con el rediseño.

## 3. Ajustes y app

- [x] 3.1 Cambiar la vista previa de Ajustes (`web/index.html`) y los badges `rol-*` de `web/css/app.css` a las variables derivadas. Verificar manualmente (pidiéndoselo al usuario) que con el tema actual los tres badges de la ficha de casa se leen.
- [x] 3.2 Hacer que la vista previa de Ajustes se recalcule en vivo con `contraste.js` al editar un color, sin guardar, y mostrar el aviso no bloqueante con el par, el contraste (un decimal) y el chip del color ajustado. Verificar con el usuario: el terciario a `#010042` pone claro el texto de la vista previa al instante, el secundario `#2F2B28` muestra el aviso y Guardar sigue activo.
