---
description: "Hace commit de los cambios pendientes y muestra lo que se commiteó"
allowed-tools: Bash(git status:*), Bash(git diff:*), Bash(git log:*), Bash(git add:*), Bash(git commit:*), Bash(git show:*)
---

Haz commit de los cambios pendientes del repositorio y muéstrame qué se commiteó.

1. Ejecuta `git status --short`, `git diff HEAD --stat` y `git log -5 --format=%s` para ver los cambios y el estilo de los mensajes. Si no hay nada que commitear, dilo y termina.
2. Revisa que no se cuelen archivos que no deban versionarse (secretos, `build/`, datos locales, temporales). Si hay dudas, pregunta antes.
3. Añade los archivos relevantes con `git add` (por nombre o carpeta, evita `-A` a ciegas).
4. Crea un solo commit. El mensaje va en español, con el estilo del historial: una primera línea corta con el tema ("Tema: qué cambia"), y si hace falta una línea en blanco y un párrafo breve con el porqué. Termina el mensaje con la línea de atribución indicada por el sistema.
5. No hagas push, no uses `--amend` ni `--no-verify`. Si un hook falla, corrige la causa y crea un commit nuevo.
6. Muéstrame el resultado: el hash y el mensaje, `git show --stat --format=fuller HEAD`, y un resumen en pocas líneas de qué cambió en cada área (backend, interfaz, specs, pruebas).

Argumentos opcionales (`$ARGUMENTS`): si vienen, úsalos como guía para el tema del mensaje.
