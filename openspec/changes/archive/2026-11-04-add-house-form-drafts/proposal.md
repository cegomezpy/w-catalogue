# Proposal

## Why

Al crear una casa, si el usuario pulsa "Administrar características" (o cualquier enlace que sale del formulario), `casasPage.openForm` reinicia el formulario al volver y todo lo escrito se pierde. Tampoco hay forma explícita de volver al formulario desde la vista de características. El formulario no tiene estado de borrador.

La persistencia no puede ser `localStorage`: el servidor local arranca en un puerto distinto en cada ejecución (`server.start()`), y por tanto el origen del navegador cambia y el almacenamiento no sobrevive entre sesiones.

## What Changes

- **Borrador del formulario de casa, guardado en el servidor.** Mientras el usuario edita el formulario (casa nueva o existente), los datos se guardan automáticamente como borrador, con un pequeño retraso tras cada cambio y siempre antes de salir hacia otra vista.
- **Recuperación al volver.** Al abrir el formulario de la casa (nueva o la misma casa editada) con un borrador vigente, se rellena con sus datos y se avisa con "Borrador recuperado" y un botón "Descartar borrador".
- **Botón "Volver al formulario".** Al ir a las características desde el formulario, la vista de características muestra un botón que lleva de nuevo al formulario con los datos ya escritos. Las características recién creadas o activadas aparecen en el formulario.
- **Caducidad de 24 h.** Un borrador no guardado se elimina cuando pasan 24 h desde su última modificación. Al guardar la casa o descartar el borrador, se elimina de inmediato.
- **Alcance de los datos.** El borrador guarda los campos del formulario, las coordenadas y los valores de características. Las fotos no forman parte del borrador: ya exigen que la casa exista para subirse y esto no cambia.
- El borrador **no aparece** en la lista de casas, ni en documentos, ni en exportaciones.

## Capabilities

### New Capabilities
- `house-drafts`: borrador del formulario de casa (nueva o existente), su guardado automático, recuperación, descarte y caducidad a las 24 h.

### Modified Capabilities
- `house-records`: la creación y edición de casas pasan a conservar el borrador y a eliminarlo al guardar.
- `house-features`: la vista de administración de características ofrece volver al formulario de origen.

## Impact

- **Base de datos:** migración nueva con la tabla `casa_borrador` (clave `nueva` o id de casa, JSON de datos, fecha de modificación).
- **Backend:** repositorio de borradores y rutas `GET/PUT/DELETE /api/casas/borrador/{clave}`. Limpieza de los vencidos al arrancar y al consultar.
- **Frontend:** `web/js/casas.js` (guardado automático, restauración, descarte), `web/js/router.js` (parámetro de retorno en la ruta) y la vista de características (botón volver), con sus estilos en `web/css/app.css`.
- **Pruebas:** tests de C++ del repositorio y las rutas (caducidad incluida) y test de JS de la lógica de borrador.
- **Fuera de alcance:** borradores de documentos y de ajustes, y fotos en borrador.
