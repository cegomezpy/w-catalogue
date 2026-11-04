# Spec Delta

## ADDED Requirements

### Requirement: Logo del negocio
El sistema SHALL permitir subir, reemplazar y quitar un único logo del negocio desde Ajustes. Aceptará imágenes PNG y JPEG de hasta 5 MB. El logo SHALL conservar su transparencia si la tiene y SHALL guardarse con el lado mayor limitado a 800 px, sin ampliarlo. Un archivo que no sea PNG o JPEG válido, que supere el tamaño máximo o que esté dañado SHALL rechazarse con un mensaje para el usuario, conservando el logo anterior. Al quitar el logo, el sistema SHALL borrar el archivo guardado.

#### Scenario: Subir un logo
- **WHEN** el usuario sube un PNG con fondo transparente en Ajustes
- **THEN** Ajustes muestra el logo en una vista previa y queda guardado sin perder la transparencia

#### Scenario: Reemplazar el logo
- **WHEN** el usuario sube un segundo logo teniendo ya uno guardado
- **THEN** el nuevo logo sustituye al anterior y el archivo anterior se elimina

#### Scenario: Archivo no válido
- **WHEN** el usuario sube un archivo de texto renombrado como `logo.png`
- **THEN** el sistema lo rechaza con un mensaje que indica que debe ser PNG o JPEG, y el logo anterior se conserva

#### Scenario: Archivo demasiado grande
- **WHEN** el usuario sube una imagen de 8 MB
- **THEN** el sistema la rechaza con un mensaje que indica el tamaño máximo de 5 MB

#### Scenario: Quitar el logo
- **WHEN** el usuario pulsa "Quitar logo"
- **THEN** Ajustes deja de mostrar el logo y los documentos nuevos se exportan sin él

#### Scenario: Logo grande
- **WHEN** el usuario sube un logo de 3000 × 1500 px
- **THEN** el logo guardado mide como máximo 800 px de lado mayor y mantiene su proporción

### Requirement: Logo disponible para las plantillas
El sistema SHALL poner el logo vigente a disposición de las plantillas de documentos como la variable `logo`, con la ruta de su imagen y sus proporciones. Si no hay logo guardado, la variable SHALL estar ausente.

#### Scenario: Con logo
- **WHEN** hay un logo guardado y se genera un documento
- **THEN** las plantillas reciben `logo` con la imagen y sus proporciones

#### Scenario: Sin logo
- **WHEN** no hay logo guardado
- **THEN** las plantillas reciben `logo` vacío y no se muestra ninguna imagen ni hueco
