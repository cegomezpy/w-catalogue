## ADDED Requirements

### Requirement: Pie de texto en las páginas de fotos
Cada página de un documento de una casa distinta de la primera SHALL admitir un pie de texto libre y opcional de hasta 200 caracteres, mostrado sobre la banda de contacto. La primera página no SHALL mostrar pie.

#### Scenario: Pie en la segunda página
- **WHEN** el usuario escribe un pie en la página 2
- **THEN** la vista previa y la exportación lo muestran en esa página y no en la ficha

#### Scenario: Pie demasiado largo
- **WHEN** se guarda un pie de más de 200 caracteres
- **THEN** el sistema lo rechaza con un error de validación

### Requirement: Una página por foto libre
El sistema SHALL permitir añadir de una vez una página "Una foto" por cada foto de la casa que no esté en ninguna página.

#### Scenario: Fotos libres
- **WHEN** hay 3 fotos sin página y el usuario pulsa el botón
- **THEN** se añaden 3 páginas, cada una con una de esas fotos

#### Scenario: Sin fotos libres
- **WHEN** todas las fotos están en alguna página
- **THEN** el botón está desactivado

### Requirement: Crear el catálogo desde la casa
El formulario de una casa guardada SHALL ofrecer crear su catálogo de una sola casa.

#### Scenario: Crear desde el formulario
- **WHEN** el usuario pulsa "Crear catálogo de la casa"
- **THEN** se crea el documento y se abre su editor

## MODIFIED Requirements

### Requirement: Reparto automático en páginas
Mientras el usuario no haya editado las páginas, el sistema SHALL repartir las fotos de la casa por orden en páginas de hasta 4 huecos, eligiendo en cada una la distribución según las fotos que le tocan con la regla de distribución automática. Volver a "Automática" SHALL descartar las fotos y distribuciones editadas a mano, pero SHALL conservar el pie de cada página en la página del mismo número.

#### Scenario: Casa con 9 fotos
- **WHEN** se crea el documento de una casa con 9 fotos sin edición
- **THEN** hay tres páginas con 4, 4 y 1 fotos, y la última usa "Una foto"

#### Scenario: Volver a automática
- **WHEN** el usuario había editado las páginas y elige "Automática"
- **THEN** las páginas se repiten con el reparto automático

#### Scenario: Automática conserva los pies
- **WHEN** la página 2 tiene el pie "Vistas al mar" y el usuario elige "Automática"
- **THEN** la página 2 del nuevo reparto conserva ese pie
