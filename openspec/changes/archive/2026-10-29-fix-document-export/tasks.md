# Tasks

## 1. PDF desde la app

- [x] 1.1 Añadir el log por intento (D4: formato, ms, código de salida, total de procesos del job) y reproducir el fallo exportando un flyer desde `build/WCatalog.exe` abierto normalmente. Confirmar en `data/logs/app.log` si `procesos` > 1, que indicaría relanzamiento. Anotar en este archivo la causa confirmada y, si la ventana `--app` relanzada lleva `--edge-skip-compat-layer-relaunch`, el nombre exacto del flag. Pedir al usuario que haga la exportación si hace falta.
  - **Causa confirmada (2026-10-29):** se abrió `build/WCatalog.exe` desde el Explorador y se exportó el flyer 1 por la API. La app hereda `__COMPAT_LAYER=DetectorsAppHealth`, y los tres formatos dan `fallo_edge en ~40 ms, salida=0, procesos=3`: Edge se relanza y el proceso que imprime muere al cerrarse el job. La ventana `--app` relanzada termina con `--edge-skip-compat-layer-relaunch`, que es el nombre exacto del flag.
- [x] 1.2 Implementar la espera por job vacío con puerto de finalización, asociado antes de `ResumeThread`, y `TerminateJobObject` al agotarse el tiempo (D1). Verificar con un test que lanza `cmd /c start /b <proceso que tarda>`, sale enseguida y comprueba que `generate` espera al nieto, y con el test de tiempo agotado actualizado: no deben quedar procesos del job.
- [x] 1.3 Lanzar Edge con un bloque de entorno sin `__COMPAT_LAYER` (D2) y, si 1.1 lo confirmó, con el flag anti-relanzamiento. Verificar con un test que lanza un proceso hijo con `__COMPAT_LAYER=RunAsInvoker` en el entorno del padre y comprueba que el hijo no recibe la variable, por ejemplo con un `cmd /c set` redirigido a archivo.
- [x] 1.4 Decidir el resultado por el archivo y mapear el código 21 a `perfil_en_uso` con su mensaje (D3). Verificar con tests: un proceso falso que sale con 21 da `perfil_en_uso`, y uno que sale con 1 pero deja un `%PDF` válido da `ok`.
- [x] 1.5 Añadir un test de integración con Edge real que lance `EdgePdfGenerator` con `__COMPAT_LAYER=RunAsInvoker` puesto en el proceso de test (condición de relanzamiento) y compruebe que se genera el PDF de 1080×1350. Se omite si no hay Edge, como el test existente.

## 2. HTML exportado con su composición

- [x] 2.1 Cambiar `_inicio.html` a `class="formato-{{ formato.id }} modo-{{ modo }}"`, sustituir `.con-barra` por `.modo-export` en `base.css` y limitar el bloqueo de scroll a `.modo-preview` (D5). Verificar con un test de render que el HTML exportado contiene `class="formato-instagram-4x5 modo-export"` y la vista previa `modo-preview`.
- [x] 2.2 Revisar las plantillas de `templates/` en busca de texto significativo (dentro de atributos o entre palabras) justo después de `%}`, corregir los casos encontrados y añadir el comentario `{# #}` sobre la regla de Inja en `_inicio.html`. Verificar con la suite de render completa, que debe pasar.

- [x] 2.3 Ceder el primer plano antes de abrir una ruta (D6) en `src/runtime/shell_open.cpp`. Verificar con la suite completa y pedir al usuario que compruebe que "Abrir carpeta" y "Abrir PDF" quedan delante de la app.

## 3. Verificación integrada

- [x] 3.1 Pedir al usuario que, con la app abierta normalmente, exporte un flyer y un catálogo de al menos 2 casas en los tres formatos. Comprobar en la carpeta de salida 3 HTML y 3 PDF por documento, con el tamaño de página de cada formato (Read del PDF o `media_box`), y que el HTML del catálogo se recorre con scroll y tiene márgenes interiores y tamaños de título iguales a la vista previa.
