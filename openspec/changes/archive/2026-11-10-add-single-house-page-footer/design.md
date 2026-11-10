## Decisiones

- El pie es un campo `pie` (texto) dentro de cada página guardada en `documento_casa.paginas`; sin migración, las páginas antiguas valen `""`.
- El servidor recorta espacios y rechaza más de 200 caracteres; la plantilla escapa el HTML.
- La ficha (página 1) ignora el pie.
- "Automática" copia el pie de la página antigua con el mismo número a la nueva; los pies de páginas que ya no existen se pierden.
- "Una página por foto libre" se calcula en el cliente (`addPhotoPages`) y se guarda con el mismo `PUT /documentos/{id}/paginas`.
