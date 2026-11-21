## Context

El ajuste de página vive en `templates/parciales/_fin.html` y se ejecuta en el navegador (vista previa y Edge para el PDF). Hoy la descripción usa `-webkit-line-clamp: var(--lineas)` y el script baja `--lineas` hasta 2 antes de tocar los badges. La zona de fotos es una fila `minmax(0, 1fr)` del grid de la página, así que cede alto cuando el resto de filas crece. La vista previa es un iframe en `documentos.js`.

## Goals / Non-Goals

**Goals:**
- Dos modos de descripción larga: Acortar y Achicar foto, con alerta en el editor cuando se corta.
- Vista previa y PDF idénticos.
- Alerta en el editor cuando se corta texto.

**Non-Goals:**
- Cambiar la portada del catálogo.
- Impedir la exportación con descripción cortada.
- Reducir el tamaño de letra de la descripción.

## Decisions

1. **Un modo por documento, guardado en `documento_casa`** (migración con valor por defecto `acortar`), expuesto en el contexto como `descripcion_modo` y en la página como `data-descripcion-modo`. Alternativa descartada: ajuste global, porque el usuario quiere decidir por documento.
2. **Achicar foto con alto mínimo, no con escala de imagen.** La zona de fotos ya es `1fr`; basta con quitar el tope `--lineas` y dejar crecer la descripción, con `min-height` en la zona (35 % del alto de página, variable `--foto-min`). El script sube `--lineas` hasta ver el texto completo y comprueba `desborda`; si la zona llega a su mínimo y sigue desbordando, vuelve al bucle actual de acortar. Mantiene una sola lógica de medida.
3. **La alerta es independiente del modo.** No hay un modo "Avisar" (sería idéntico a Acortar): el script marca `data-descripcion-cortada="1"` en la página cuando la descripción queda con menos líneas que su texto completo, en cualquier modo. Así la alerta también sirve tras agotar "Achicar foto".
4. **La alerta se lee del iframe.** Tras `onPreviewLoad` y cada reencaje, `documentos.js` consulta `[data-descripcion-cortada]` del iframe (mismo origen) y pinta un aviso con las páginas afectadas. Alternativa descartada: calcular en C++ por caracteres, porque no conoce las fuentes ni el ancho real.
5. **Orden con badges.** La descripción se resuelve antes que los badges, como ahora; en "Achicar foto" se respeta el mínimo de foto antes de ocultar la descripción o recortar badges.
6. **Dependencia.** Se escribe sobre el texto de `add-badge-placement`; debe archivarse después de ella.

## Risks / Trade-offs

- [Foto demasiado baja en formatos apaisados] → mínimo del 35 % y prueba visual en los tres formatos.
- [El marcador depende de medir en el navegador] → se recalcula en `load`, `loadingdone` y `resize`, igual que el resto del ajuste.
- [Aviso que pasa desapercibido al exportar] → se repite al exportar, sin bloquear.
