## Why

En el modo "Achicar foto", cuando la descripción es muy larga la foto se achica pero la descripción sigue terminando en "…". El modo promete mostrar la descripción completa; hoy falla por dos topes: la descripción se limita a 40 líneas y la foto no baja del 35 % de la página.

## What Changes

- En el modo "Achicar foto" la descripción se ve siempre completa, por larga que sea: se elimina el tope de 40 líneas y el mínimo del 35 % de la foto.
- La foto cede lo necesario; solo conserva un alto/ancho residual mínimo para no desaparecer (5 % de la página).
- El modo "Acortar" no cambia.

## Capabilities

### New Capabilities

Ninguna.

### Modified Capabilities

- `document-export`: el requisito "Estructura de páginas" cambia el comportamiento de "Achicar foto" (sin recorte de la descripción; mínimo de foto 5 %).

## Impact

- `templates/parciales/_fin.html` (función `achicarFoto` y la rama `lineas = max = 40`).
- Dependencia: edita el texto de `add-description-fit-modes`, que debe archivarse antes.
