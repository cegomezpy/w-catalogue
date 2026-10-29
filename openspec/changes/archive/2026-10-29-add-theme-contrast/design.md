# Design

## Context

- `build_theme_css` (`src/settings/theme.cpp`) escribe `:root { --color-primario; --color-secundario; --color-terciario; --fuente-* }`. El mismo CSS sirve para `/api/tema.css` (app y vista previa) y va en línea en el HTML exportado.
- `templates/base.css` usa esos colores como fondo de página (terciario), en el bloque neutro de foto (degradado primario → secundario), en las etiquetas (fondo secundario o primario), en los badges y en la barra de exportación. El texto encima es fijo (`#fff` o `#1b1b1f`) o es otro color del tema.
- En la app, `web/css/app.css` (badges `rol-*`) y la vista previa de Ajustes (`web/index.html`) cruzan los colores del tema entre sí, también sin mirar el contraste. Esa vista previa solo cambia al guardar, porque recarga `tema.css`.
- Ya hay tests JS con node (`tests/js/*.test.js`, registrados en CTest).

## Goals / Non-Goals

**Goals:**
- Una sola fórmula, en C++, que decide los colores de texto de los documentos.
- La misma decisión en la vista previa en vivo de Ajustes, sin ir al servidor en cada tecla.
- Que ninguna regla de las plantillas ni de la app escriba texto en un color que ignore su fondo.

**Non-Goals:**
- Rediseñar las plantillas: este change solo cambia colores de texto, bordes e iconos sobre las reglas actuales.
- Contraste de texto sobre fotos: lo resuelve `redesign-document-templates` con velos y degradados.
- Elegir a mano el color de texto: la decisión es automática, como pidió el usuario.

## Decisions

### D1. Variables derivadas en el tema
`build_theme_css` añade al `:root`:
```
--color-sobre-primario      --color-sobre-secundario      --color-sobre-terciario
--color-primario-texto      --color-secundario-texto
```
- Se calculan en C++ a partir de los `#RRGGBB` guardados, que ya están validados.
- Las plantillas solo consumen variables: no se usa `color-contrast()` ni `color-mix()` para decidir, porque Edge aún no tiene `color-contrast()`, y así la decisión queda en un único sitio testeable.
- *Alternativa descartada:* calcular en el contexto del documento y pasar colores a la plantilla. El tema CSS ya es el canal común de la app y los documentos, y Ajustes también necesita estos valores.

### D2. Fórmula
- **Luminancia relativa y contraste** según WCAG 2.x: sRGB linealizado y `(L1 + 0.05) / (L2 + 0.05)`.
- **Color "sobre" X:** se comparan dos candidatos, claro `#FFFFFF` y oscuro `#1B1B1F`, y gana el de mayor contraste con X. Si el ganador no llega a 4.5:1, se usa `#000000`. Con negro puro, el peor caso (luminancia ≈ 0.18) da 4.58:1, así que el mínimo de 4.5:1 queda garantizado.
- **Acento como texto sobre el terciario:**
  - Si el acento llega a 3:1, se usa tal cual.
  - Si no, se pasa a HSL, se conservan H y S y se busca por bisección la L más cercana a la original que llegue a 3:1. Si el terciario es claro, la búsqueda es hacia 0; si es oscuro, hacia 1. Se usan 16 iteraciones y el resultado se redondea a `#RRGGBB` y se recomprueba.
  - Si la búsqueda falla, se usa `--color-sobre-terciario`. En teoría no ocurre, porque los extremos de L son negro y blanco.
- Umbral de 3:1 para acentos: solo se aplican a texto grande (títulos, precio, valores de datos, todos ≥ 24 px en negrita). El texto normal siempre usa un color "sobre", que garantiza 4.5:1.

### D3. Espejo JS para la vista previa en vivo
`web/js/contraste.js` exporta `luminance`, `contrast`, `onColor` y `accentText`, con el mismo patrón UMD que `coords.js` (`module.exports` en node y global en el navegador). Ajustes lo usa para:
- poner las variables en el contenedor de la vista previa (`style="--color-…"`) a partir del formulario sin guardar;
- mostrar el aviso con el contraste redondeado a un decimal y el chip del color ajustado.

**Garantía de igualdad:** un único `tests/fixtures/contraste.json` con casos `{fondo, sobre}` y `{acento, terciario, texto}` lo recorren `tests/test_theme.cpp` y `tests/js/contraste.test.js`. Los casos incluyen el tema del usuario, el tema por defecto, `#777777`, blanco, negro y grises límite.

El tono de un acento ajustado se comprueba con ±1°. En un color casi gris, el redondeo a `#RRGGBB` mueve el tono más que eso (`#2F2B28` → `#655D56`: de 25.7° a 28.0°), así que la tolerancia es el error de ese redondeo, 120°/(máx−mín).

### D4. Uso en las plantillas y la app
| Elemento | Fondo | Texto/borde |
|---|---|---|
| Página (ubicación, descripción, etiquetas de datos, contacto) | terciario | `--color-sobre-terciario` |
| Título, valores de datos, nombre de contacto | terciario | `--color-primario-texto` |
| Precio, enlace del mapa, línea del contacto | terciario | `--color-secundario-texto` |
| Etiqueta de operación | secundario | `--color-sobre-secundario` |
| Etiqueta de estado, badge primario | primario | `--color-sobre-primario` |
| Badge secundario | secundario | `--color-sobre-secundario` |
| Badge terciario | terciario, con borde | `--color-sobre-terciario`, borde `--color-primario-texto` |
| "+N" | transparente sobre terciario | `--color-sobre-terciario`, borde discontinuo |

- La atenuación de las etiquetas de datos deja `opacity: .7` y pasa a un peso o tamaño menor con el mismo color "sobre", porque la opacidad baja el contraste por debajo de 4.5:1.
- Hoy `.badge.secundario` no tiene regla propia y hereda el aspecto del terciario; se añade.
- En la app, los badges `rol-*` de `app.css` y la vista previa de Ajustes usan las mismas variables.

## Risks / Trade-offs

- [El tono ajustado no gusta (se ve "apagado")] → El aviso de Ajustes lo muestra antes de exportar, y el usuario puede elegir otro terciario o acento.
- [Divergencia C++/JS] → Fixture compartido (D3); el servidor manda en los documentos y JS solo en la vista previa.
- [Los valores por defecto de `var(--x, fallback)` en `base.css` quedan incoherentes con las nuevas variables] → Las variables siempre llegan en el tema. Los fallbacks se sustituyen por los valores derivados del tema por defecto, calculados en la tarea 1.2.
