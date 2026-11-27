## Context

`achicarFoto` en `templates/parciales/_fin.html` fija `--lineas` en 40 y reduce `--foto-escala` hasta el 35 % de la página. Si el texto necesita más de 40 líneas, o la foto llega al 35 %, el `line-clamp` corta con "…". `encajarContenido` además reutiliza `max = 40` como tope al recuperar líneas.

## Goals / Non-Goals

**Goals:** la descripción completa siempre en "Achicar foto".
**Non-Goals:** cambiar "Acortar", badges, título o la alerta.

## Decisions

1. **Sin tope de líneas en este modo.** En lugar de 40, `--lineas` pasa a un valor que equivale a "sin límite" (p. ej. 1000); el recorte lo decide solo la altura disponible.
2. **Mínimo de foto del 5 %** (antes 35 %) como suelo de seguridad para que la foto no desaparezca ni el bucle de medida no termine nunca. Asunción: el usuario prefiere texto completo a una foto grande; si aun así no cabe (caso extremo), se mantiene el recorte y la alerta existente de "descripción cortada".
3. **Paso adaptativo.** Con un suelo del 5 % el bucle de 0,02 puede hacer ~48 iteraciones con relayout; es aceptable, pero se puede acelerar con un paso mayor primero y afinar después.
4. **Ajuste de la nota del código** y del comentario de cabecera del script (menciona 35 %).

## Risks / Trade-offs

- [Foto muy pequeña con descripciones enormes] → es la consecuencia pedida; la alerta y el modo "Acortar" siguen disponibles.
- [Rendimiento del bucle] → ver decisión 3.
