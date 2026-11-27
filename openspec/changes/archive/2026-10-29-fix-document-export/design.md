# Design

## Context

Lo que se observó el 2026-10-20 con `build/WCatalog.exe` (ver proposal.md, Why):

| Prueba | Resultado |
|---|---|
| Exportación desde la app (`data/logs/app.log`, 13:27 y 13:34) | 3 formatos × "no produjo un PDF válido", ~40 ms cada uno, código de salida 0. El perfil `edge-headless` no se modificó desde las 11:33. |
| `msedge --headless ... --print-to-pdf` lanzado a mano, con el mismo HTML y el mismo perfil `edge-headless` | PDF correcto en ~1 s |
| Test de integración `PDF: Edge genera un PDF de 1080x1350...` (consola) | Pasa en 1,3 s |
| Réplica de `CreateProcessW` con `CREATE_NO_WINDOW \| CREATE_SUSPENDED` y job `KILL_ON_JOB_CLOSE` | Otro proceso de Edge con el mismo perfil vivo → código **21** (`NORMAL_EXIT_PROCESS_NOTIFIED`: pasa el trabajo a la instancia existente y sale) |
| Línea de comandos de la ventana `--app` que lanza la app | Contiene `--edge-skip-comp…` (truncado), y su proceso padre no es WCatalog.exe: Edge **se relanzó a sí mismo** al abrirse desde la app |

**Causa probable del PDF:** al lanzarlo desde WCatalog.exe, `msedge.exe` se relanza a sí mismo; es el mismo mecanismo que se ve en la ventana. El primer proceso sale enseguida con código 0. `EdgePdfGenerator::generate` solo espera a ese proceso, comprueba que no hay PDF y, al salir de ámbito, `JobGuard` cierra el job, y `KILL_ON_JOB_CLOSE` mata al proceso que estaba imprimiendo. Desde una consola no hay relanzamiento, por eso el test pasa.

**Causa del HTML sin maquetar:** el `TemplateEngine` activa `set_trim_blocks(true)`. En Inja, esa opción elimina *todos* los espacios y el primer salto de línea que siguen a `%}`, a diferencia de Jinja. Así, `formato-{{ formato.id }}{% if modo == "export" %} con-barra{% endif %}` produce `formato-instagram-4x5con-barra`. Es el mismo fenómeno que antes dio "3propiedades" y que se esquivó calculando el texto en C++.

## Goals / Non-Goals

**Goals:**
- Que el PDF se genere desde la app sea cual sea el modo en que Edge decida arrancar.
- Que un fallo futuro del PDF se pueda diagnosticar con el log, sin reproducirlo a mano.
- Que el HTML exportado y la vista previa compartan las mismas reglas de formato.

**Non-Goals:**
- Cambiar el aspecto de las plantillas: es cosa de `redesign-document-templates`.
- Cambiar el mecanismo de PDF, por ejemplo a CDP o WebView2.
- Tocar el lanzamiento de la ventana de la app: el relanzamiento no le afecta, porque `Lifecycle` cierra por conexiones y no por el proceso.

## Decisions

### D1. Esperar a que el job quede vacío, no al primer proceso
El generador ya mete a Edge en un job. Ahora esperará hasta que el job no tenga procesos activos:
- Usa un puerto de finalización asociado al job (`JOBOBJECT_ASSOCIATE_COMPLETION_PORT`) y espera el mensaje `JOB_OBJECT_MSG_ACTIVE_PROCESS_ZERO`.
- El tiempo máximo es el mismo de hoy, base más un extra por página, y cuenta para todo el árbol de procesos.
- Si se agota el tiempo, se llama a `TerminateJobObject`: mueren todos los procesos y no quedan perfiles bloqueados.
- Si no se puede crear el job o el puerto, se recurre a la espera actual por proceso y se avisa en el log.
- *Alternativa descartada:* esperar a que el archivo PDF aparezca y deje de crecer. Es frágil (archivo a medio escribir) y no resuelve los procesos huérfanos.
- *Alternativa descartada:* quitar `KILL_ON_JOB_CLOSE`. El PDF saldría, pero se perdería la garantía de no dejar procesos de Edge vivos tras un tiempo agotado.

### D2. Evitar el relanzamiento desde el entorno
Además de D1, el proceso hijo se lanza sin la variable `__COMPAT_LAYER`, que es la que hace que Edge se relance para quitarse la capa de compatibilidad. Para eso se pasa a `CreateProcessW` un bloque de entorno propio: una copia del actual sin esa variable.

Si la tarea 1.1 confirma que la ventana relanzada lleva `--edge-skip-compat-layer-relaunch`, también se añade ese flag a la línea de comandos del PDF.

D1 por sí solo ya corrige el fallo; D2 ahorra el proceso extra y hace más predecibles los tiempos.

### D3. El resultado lo decide el archivo
Con D1, `ok` = el job terminó dentro del tiempo y existe un PDF que empieza por `%PDF`. El código de salida se interpreta así:
- **21:** motivo nuevo `perfil_en_uso`, "Edge ya está en uso con el perfil de exportación; cierre otras exportaciones o reinicie la aplicación".
- **Cualquier otro valor distinto de 0, sin PDF:** `fallo_edge`, como hoy.
- **Distinto de 0 pero con PDF válido:** `ok`, con un aviso en el log.

### D4. Log por intento
Una línea `INFO` o `WARN` por formato: `PDF <formato>: <ok|motivo> en <ms> ms, salida=<código>, procesos=<total del job>, html=<ruta>`. El total de procesos se obtiene de `JobObjectBasicAccountingInformation.TotalProcesses` y deja ver en el log si Edge se relanzó.

### D5. Clase de modo sin condicionales
`_inicio.html` pasa a `<body class="formato-{{ formato.id }} modo-{{ modo }}">`, y `base.css` cambia `.con-barra` por `.modo-export`.
- La regla que bloquea el scroll se limita a `.modo-preview`.
- Así no hay texto significativo junto a un `{% %}`.
- Se añade un comentario `{# #}` al principio de `_inicio.html` sobre la regla de Inja: "no dejar espacios significativos justo después de `%}`".
- *Alternativa descartada:* desactivar `trim_blocks`. Cambiaría el espaciado de todas las plantillas y de sus tests de "sin secciones vacías".

### D6. Lo que se abre pasa delante de la ventana de la app
"Abrir carpeta", "Abrir HTML" y "Abrir PDF" funcionan, pero lo abierto queda detrás de la ventana de la app (comprobado por el usuario el 2026-10-29). Windows solo deja tomar el primer plano a quien lo tiene o recibió la última entrada, y ese es Edge, no `WCatalog.exe`, que es quien llama a `ShellExecuteW`.
- Antes de `ShellExecuteW`, la app envía una entrada de ratón nula con `SendInput` (sin movimiento ni clic) y llama a `AllowSetForegroundWindow(ASFW_ANY)`. Solo puede ceder el primer plano el proceso que dio la última entrada, y la entrada nula convierte a `WCatalog.exe` en ese proceso. Así el Explorador o el visor de PDF pueden ponerse delante al abrirse. El log registra si la cesión se concedió.
- *Alternativa descartada:* unirse con `AttachThreadInput` a la cola de la ventana en primer plano. Permite llamar a `SetForegroundWindow` directamente, pero `AllowSetForegroundWindow` se decide por proceso y no por cola; probado el 2026-10-29, lo abierto seguía quedando detrás.
- No se conoce de antemano qué proceso abrirá la ruta (Explorador, Chrome, Edge…), por eso se cede a cualquiera. El permiso dura hasta la siguiente entrada del usuario.
- *Alternativa descartada:* buscar la ventana nueva y traerla al frente. Para un PDF que se abre como pestaña de un navegador ya abierto no hay forma fiable de encontrarla.

## Risks / Trade-offs

- [El relanzamiento no es la causa real] → D1 y D4 también cubren otras causas (procesos hijos, salidas tempranas), y la tarea 1.1 confirma la causa con el log antes de dar el fallo por cerrado.
- [El puerto de finalización pierde mensajes si el job se queda sin procesos antes de asociarlo] → El puerto se asocia antes de `ResumeThread`, porque el proceso se crea suspendido.
- [Quitar `__COMPAT_LAYER` cambia el comportamiento de Edge en equipos con políticas de compatibilidad] → Solo afecta al Edge headless de exportación, no a la ventana ni al Edge del usuario.
- [Otra plantilla depende de un espacio tras `%}`] → La tarea 2.2 revisa las plantillas y el test de clases protege el caso conocido.
