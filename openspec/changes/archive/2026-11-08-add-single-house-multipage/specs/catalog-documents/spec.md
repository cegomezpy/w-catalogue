## ADDED Requirements

### Requirement: Catálogo de una sola casa
El sistema SHALL permitir crear un documento de una única casa con varias páginas. El documento SHALL tener una página de portada opcional seguida de una o más páginas de la casa. Cada formato de salida SHALL admitirlo.

#### Scenario: Crear el documento
- **WHEN** el usuario elige una casa con 9 fotos y crea un catálogo de una casa
- **THEN** el documento se crea con las páginas repartidas automáticamente y la vista previa muestra todas

#### Scenario: Casa sin fotos
- **WHEN** el usuario crea un catálogo de una casa que no tiene fotos
- **THEN** el documento tiene una sola página de ficha, sin huecos de foto

### Requirement: Páginas con fotos independientes
Cada página de una casa SHALL tener su propia distribución de fotos y la foto de cada hueco, elegidas con las distribuciones existentes. Una foto SHALL aparecer como máximo una vez en todo el documento. Las páginas SHALL guardarse con el documento, sin cambiar el orden de las fotos de la casa ni afectar a otros documentos.

#### Scenario: Distribuciones distintas por página
- **WHEN** el usuario pone "Principal + 2" en la página 1 y "Mosaico de 4" en la página 2
- **THEN** cada página se dibuja con su distribución y sus propias fotos

#### Scenario: Foto repetida entre páginas
- **WHEN** el usuario pone en la página 2 una foto que ya está en la página 1
- **THEN** el sistema lo rechaza indicando en qué página está ya

### Requirement: Contenido de la primera página y de las siguientes
La primera página SHALL mostrar la ficha completa de la casa (título, precio, datos clave, badges y descripción). Las páginas siguientes SHALL mostrar el título de la casa en un encabezado reducido, sus fotos y la banda de contacto, sin repetir precio, datos ni badges.

#### Scenario: Segunda página
- **WHEN** se ve la página 2 de un documento de una casa
- **THEN** muestra el título reducido, las fotos de la página y el contacto, sin la franja de datos

### Requirement: Añadir, quitar y reordenar páginas
El sistema SHALL permitir añadir una página, quitarla y cambiar su orden. Quitar una página SHALL liberar sus fotos. Siempre SHALL quedar al menos una página. La primera página SHALL ser siempre la de la ficha completa.

#### Scenario: Quitar una página
- **WHEN** el usuario quita la página 2 de un documento de tres páginas
- **THEN** quedan dos páginas y las fotos de la página quitada vuelven a estar disponibles

#### Scenario: Quitar la única página
- **WHEN** el documento tiene una sola página y el usuario intenta quitarla
- **THEN** el sistema no lo permite

#### Scenario: Reordenar
- **WHEN** el usuario mueve la página 3 a la posición 2
- **THEN** la vista previa y la numeración reflejan el nuevo orden y la ficha completa sigue en la primera

### Requirement: Reparto automático en páginas
Mientras el usuario no haya editado las páginas, el sistema SHALL repartir las fotos de la casa por orden en páginas de hasta 4 huecos, eligiendo en cada una la distribución según las fotos que le tocan con la regla de distribución automática. Volver a "Automática" SHALL descartar las páginas editadas a mano.

#### Scenario: Casa con 9 fotos
- **WHEN** se crea el documento de una casa con 9 fotos sin edición
- **THEN** hay tres páginas con 4, 4 y 1 fotos, y la última usa "Una foto"

#### Scenario: Volver a automática
- **WHEN** el usuario había editado las páginas y elige "Automática"
- **THEN** las páginas se repiten con el reparto automático

### Requirement: Fotos eliminadas o añadidas a la casa
Si se elimina una foto usada en una página, el hueco SHALL llenarse con la siguiente foto de la casa que no esté en uso en ningún hueco del documento, como en el resto de documentos. Si ya no quedan fotos libres, la página SHALL usar la distribución con más huecos que pueda llenarse. Una foto añadida a la casa después de crear el documento SHALL no entrar en él, salvo para llenar un hueco libre, hasta que el usuario la ponga o pida "Automática".

#### Scenario: Foto eliminada
- **WHEN** se elimina de la casa una foto que ocupaba un hueco de la página 2 y la casa tiene otra foto sin usar en el documento
- **THEN** ese hueco muestra esa foto y las demás páginas no cambian

#### Scenario: Sin fotos libres
- **WHEN** se elimina una foto de la página 2 y todas las demás fotos de la casa ya están en el documento
- **THEN** la página 2 pasa a la distribución con más huecos que pueda llenarse, sin huecos vacíos

## MODIFIED Requirements

### Requirement: Elección de fotos por casa en cada documento
En cada flyer o catálogo de varias casas, el sistema SHALL permitir elegir para cada casa una distribución y qué foto de esa casa ocupa cada hueco. Una foto SHALL no repetirse en dos huecos de la misma casa. La elección SHALL guardarse con el documento, SHALL no cambiar el orden de las fotos de la casa y SHALL no afectar a otros documentos. Al guardar un catálogo, las casas que siguen en él SHALL conservar su elección. En el catálogo de una casa la elección SHALL hacerse por página, según "Páginas con fotos independientes".

#### Scenario: Elegir fotos para un flyer
- **WHEN** el usuario elige "Principal + 2" en el flyer de una casa con 6 fotos, y pone la foto 4 como principal y las fotos 1 y 6 en los otros huecos
- **THEN** la vista previa del flyer muestra la foto 4 como principal y las fotos 1 y 6 en los otros huecos, y el orden de las fotos de la casa no cambia

#### Scenario: Otro documento de la misma casa
- **WHEN** esa casa forma parte también de un catálogo sin elección propia
- **THEN** el catálogo sigue mostrando la distribución automática de la casa

#### Scenario: Foto repetida
- **WHEN** el usuario intenta poner la misma foto en dos huecos
- **THEN** el sistema lo rechaza indicando que una foto no puede ocupar dos huecos

#### Scenario: Reordenar el catálogo
- **WHEN** el usuario cambia el orden de las casas de un catálogo y guarda
- **THEN** cada casa conserva la distribución y las fotos que tenía elegidas
