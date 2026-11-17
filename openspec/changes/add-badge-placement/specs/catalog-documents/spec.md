## ADDED Requirements

### Requirement: Modo de badges del documento
Todo documento con casas SHALL tener un modo de badges elegido por el usuario. El modo por defecto, también para los documentos ya existentes, SHALL ser "Todos". En el flyer y en el catálogo de varias casas el usuario SHALL poder elegir entre "Todos" y "Recortar"; en el catálogo de una casa, entre "Todos" y "Repartir". En "Todos" la página de la casa SHALL mostrar todos sus badges sin "+N". En "Recortar" SHALL mostrarse el número de badges que quepa y el resto resumido como "+N", como hasta ahora. El modo SHALL guardarse con el documento y aplicarse a todas sus casas.

#### Scenario: Flyer con todos los badges
- **WHEN** una casa tiene 14 badges, el flyer está en modo "Todos" y el formato antes admitía 8
- **THEN** el flyer muestra los 14 badges y ningún "+N"

#### Scenario: Recortar un flyer
- **WHEN** el usuario cambia ese flyer a "Recortar"
- **THEN** el flyer muestra solo los badges que caben y un "+N" con el resto

#### Scenario: Documento existente
- **WHEN** el usuario abre un documento creado antes de este cambio
- **THEN** su modo de badges es "Todos"

### Requirement: Badges por página en el catálogo de una casa
En modo "Repartir", el usuario SHALL poder asignar badges de la casa a cada página de fotos. La primera página (la portada de la casa) SHALL mostrar los badges que no estén asignados a ninguna página de fotos. Un badge SHALL mostrarse en una única página del documento: asignarlo a una página SHALL quitarlo de la portada y de cualquier otra página, y el sistema SHALL rechazar guardar el mismo badge en dos páginas. En modo "Todos" las páginas de fotos SHALL ignorar las asignaciones y no mostrar badges. Los badges asignados SHALL verse en la página de fotos sobre el pie de texto y la banda de contacto, completos y sin "+N".

#### Scenario: Repartir dos badges a la página 2
- **WHEN** una casa tiene 10 badges, el documento está en "Repartir" y el usuario asigna "Piscina" y "Jardín" a la página 2
- **THEN** la página 2 muestra "Piscina" y "Jardín", y la portada muestra los otros 8

#### Scenario: Badge ya asignado a otra página
- **WHEN** "Piscina" está asignado a la página 2 y el usuario lo asigna a la página 3
- **THEN** pasa a la página 3 y deja de verse en la página 2

#### Scenario: Mismo badge en dos páginas al guardar
- **WHEN** una petición intenta guardar "Piscina" en las páginas 2 y 3
- **THEN** el sistema la rechaza indicando el badge repetido

#### Scenario: Volver a "Todos"
- **WHEN** el usuario pasa un documento de "Repartir" a "Todos"
- **THEN** la portada muestra todos los badges y las páginas de fotos no muestran ninguno, y las asignaciones se conservan si vuelve a "Repartir"

## MODIFIED Requirements

### Requirement: Composición de la página de una casa
La página de una casa, sea un flyer o una página de catálogo, SHALL mostrar en todos los formatos:
- una zona de fotos;
- las etiquetas de operación y de estado sobre la foto;
- el precio destacado;
- el título y la ubicación;
- una franja de datos clave con un icono por dato;
- los badges, según el modo de badges del documento;
- la descripción: la completa en el flyer y la corta en el catálogo;
- una banda de contacto al pie.

Cada formato SHALL tener su propia disposición: la foto ocupa la parte superior en Instagram 4:5 y Móvil 9:16, y la mitad izquierda en Landscape 16:9. Los bloques sin datos SHALL omitirse sin dejar huecos, según "Contenido opcional sin huecos".

#### Scenario: Flyer completo en Instagram 4:5
- **WHEN** el usuario ve en Instagram 4:5 el flyer de una casa con foto, operación, precio, ubicación, cuartos, baños, área, badges, descripción y contacto
- **THEN** la foto ocupa la parte superior con la operación y el precio sobre ella, y debajo aparecen el título, la ubicación, la franja de datos con iconos, los badges, la descripción y la banda de contacto

#### Scenario: Landscape 16:9
- **WHEN** el usuario cambia la vista previa de ese flyer a Landscape 16:9
- **THEN** la foto ocupa la mitad izquierda de la página a toda altura y el contenido la mitad derecha

#### Scenario: Página de catálogo con badges
- **WHEN** un catálogo incluye una casa que tiene badges
- **THEN** la página de esa casa en el catálogo muestra sus badges en todos los formatos, según el modo de badges del documento

### Requirement: Contenido de la primera página y de las siguientes
La primera página SHALL mostrar la ficha completa de la casa (título, precio, datos clave, badges y descripción). Las páginas siguientes SHALL mostrar el título de la casa en un encabezado reducido, sus fotos y la banda de contacto, sin repetir precio ni datos, y SHALL mostrar únicamente los badges que el usuario les haya asignado en modo "Repartir", sin repetir ninguno de los que muestra otra página.

#### Scenario: Segunda página
- **WHEN** se ve la página 2 de un documento de una casa en modo "Todos"
- **THEN** muestra el título reducido, las fotos de la página y el contacto, sin la franja de datos ni badges

### Requirement: Añadir, quitar y reordenar páginas
El sistema SHALL permitir añadir una página, quitarla y cambiar su orden. Quitar una página SHALL liberar sus fotos y devolver sus badges a la portada. Siempre SHALL quedar al menos una página. La primera página SHALL ser siempre la de la ficha completa.

#### Scenario: Quitar una página
- **WHEN** el usuario quita la página 2 de un documento de tres páginas
- **THEN** quedan dos páginas y las fotos de la página quitada vuelven a estar disponibles

#### Scenario: Quitar una página con badges
- **WHEN** el usuario quita una página que tenía asignados dos badges
- **THEN** esos dos badges se muestran en la portada

#### Scenario: Quitar la única página
- **WHEN** el documento tiene una sola página y el usuario intenta quitarla
- **THEN** el sistema no lo permite

#### Scenario: Reordenar
- **WHEN** el usuario mueve la página 3 a la posición 2
- **THEN** la vista previa y la numeración reflejan el nuevo orden y la ficha completa sigue en la primera

### Requirement: Reparto automático en páginas
Mientras el usuario no haya editado las páginas, el sistema SHALL repartir las fotos de la casa por orden en páginas de hasta 4 huecos, eligiendo en cada una la distribución según las fotos que le tocan con la regla de distribución automática. Volver a "Automática" SHALL descartar las fotos y distribuciones editadas a mano, pero SHALL conservar el pie y los badges asignados de cada página en la página del mismo número. Los badges asignados a un número de página que ya no exista SHALL volver a la portada.

#### Scenario: Casa con 9 fotos
- **WHEN** se crea el documento de una casa con 9 fotos sin edición
- **THEN** hay tres páginas con 4, 4 y 1 fotos, y la última usa "Una foto"

#### Scenario: Volver a automática
- **WHEN** el usuario había editado las páginas y elige "Automática"
- **THEN** las páginas se repiten con el reparto automático

#### Scenario: Automática conserva los pies
- **WHEN** la página 2 tiene el pie "Vistas al mar" y el usuario elige "Automática"
- **THEN** la página 2 del nuevo reparto conserva ese pie

#### Scenario: Automática conserva los badges
- **WHEN** la página 2 tiene asignado el badge "Piscina" y el usuario elige "Automática"
- **THEN** la página 2 del nuevo reparto sigue mostrando "Piscina"

#### Scenario: Automática con menos páginas
- **WHEN** la página 4 tiene asignado "Jardín" y el reparto automático deja solo 3 páginas
- **THEN** "Jardín" se muestra en la portada
