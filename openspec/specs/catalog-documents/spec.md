# catalog-documents Specification

## Purpose
Permite componer y guardar los documentos que se exportan, sean flyers de una casa o catálogos de varias casas, elegir sus formatos de salida y verlos en vista previa tal como se exportarán.

## Requirements

### Requirement: Formatos de salida
El sistema SHALL ofrecer estos formatos de salida:
- "Instagram 4:5": 1080×1350 px.
- "Landscape 16:9": 1920×1080 px.
- "Móvil 9:16": 1080×1920 px.

Los formatos SHALL estar definidos como datos, de modo que añadir uno no requiera recompilar la aplicación.

#### Scenario: Formatos disponibles
- **WHEN** el usuario va a exportar un documento
- **THEN** puede elegir entre Instagram 4:5, Landscape 16:9 y Móvil 9:16, con los tres marcados por defecto

### Requirement: Crear flyer
El sistema SHALL permitir crear un flyer asociado a exactamente una casa. Por defecto, el título del flyer SHALL ser el título de la casa y su descripción la de la casa, y ambos SHALL poder cambiarse solo para el flyer.

#### Scenario: Flyer desde una casa
- **WHEN** el usuario pulsa "Crear flyer" en la casa "Casa en Miramar"
- **THEN** se crea un flyer con el título "Casa en Miramar" y se abre su vista previa

#### Scenario: Título propio del flyer
- **WHEN** el usuario cambia el título del flyer a "¡Oportunidad en Miramar!"
- **THEN** el flyer usa ese título y la casa conserva el suyo

### Requirement: Crear catálogo
El sistema SHALL permitir crear un catálogo con un título obligatorio, una descripción opcional y una lista ordenada de una o más casas. Cada casa del catálogo SHALL tener una descripción corta. Si el usuario no la escribe, se usa la descripción de la casa recortada a 180 caracteres sin cortar palabras y terminada en "…".

#### Scenario: Catálogo con tres casas
- **WHEN** el usuario crea el catálogo "Casas en La Habana" con tres casas en un orden concreto
- **THEN** el catálogo guarda esas casas en ese orden

#### Scenario: Catálogo sin casas
- **WHEN** el usuario intenta guardar un catálogo sin ninguna casa
- **THEN** el sistema rechaza el guardado indicando que hace falta al menos una casa

#### Scenario: Descripción corta automática
- **WHEN** una casa del catálogo tiene una descripción de 400 caracteres y no tiene descripción corta propia
- **THEN** el catálogo muestra los primeros 180 caracteres aproximadamente, terminando en una palabra completa y "…"

### Requirement: Portada del catálogo
El sistema SHALL permitir dar a un catálogo una imagen de portada opcional. Puede subirse (JPEG o PNG, con la misma validación y optimización que las fotos de casas) o elegirse entre las fotos de las casas incluidas.

#### Scenario: Portada subida
- **WHEN** el usuario sube una imagen como portada del catálogo
- **THEN** la portada se guarda corregida y optimizada y aparece en la vista previa

#### Scenario: Portada desde una casa
- **WHEN** el usuario elige como portada una foto de una de las casas incluidas
- **THEN** el catálogo usa esa foto en su portada

### Requirement: Gestión de documentos
El sistema SHALL listar los documentos guardados (tipo, título y fecha de modificación) y SHALL permitir abrirlos, editarlos y eliminarlos previa confirmación. Los documentos SHALL mostrar siempre los datos vigentes de sus casas.

#### Scenario: Cambio en una casa
- **WHEN** el usuario cambia el precio de una casa incluida en un catálogo
- **THEN** la vista previa del catálogo muestra el precio nuevo

### Requirement: Eliminación de casas usadas en documentos
Al eliminar una casa, el sistema SHALL avisar qué documentos la usan. Al confirmar, SHALL quitarla de los catálogos y eliminar los flyers de esa casa. Un catálogo que quede sin casas SHALL conservarse, pero no podrá exportarse hasta que tenga al menos una.

#### Scenario: Casa usada en un flyer y un catálogo
- **WHEN** el usuario elimina una casa que tiene un flyer y forma parte de un catálogo
- **THEN** el sistema lista ambos documentos en la confirmación y, al confirmar, elimina el flyer y quita la casa del catálogo

### Requirement: Vista previa por formato
El sistema SHALL mostrar la vista previa de un documento en cada formato con el mismo resultado visual que la exportación. SHALL usar los datos, el tema y la tipografía vigentes. Si el documento tiene más de una página, la vista previa SHALL permitir pasar de una página a otra y SHALL indicar qué página se ve: la portada o la casa por su número sobre el total de casas, igual que la cabecera de la página.

#### Scenario: Cambiar de formato en la vista previa
- **WHEN** el usuario cambia la vista previa de Instagram 4:5 a Móvil 9:16
- **THEN** la vista previa muestra el documento con las proporciones y la composición del formato móvil

#### Scenario: Cambio de tema
- **WHEN** el usuario cambia el color primario en Ajustes y vuelve a la vista previa
- **THEN** la vista previa refleja el nuevo color

#### Scenario: Páginas de un catálogo
- **WHEN** el usuario ve la vista previa de un catálogo de 4 casas y pasa a la página siguiente
- **THEN** la vista previa muestra la página de la primera casa e indica "Casa 1 / 4"

#### Scenario: Flyer de una página
- **WHEN** el usuario ve la vista previa de un flyer
- **THEN** no aparece el selector de páginas

### Requirement: Texto legible sobre los colores del tema
En la vista previa y en la exportación, todo texto, icono o borde informativo que se dibuje sobre un color del tema SHALL usar el color de texto derivado de ese color (ver `catalog-settings`). Ningún texto de los documentos SHALL tener un color fijo que ignore el fondo. Los textos secundarios, como las etiquetas de los datos, SHALL mantener al menos 4.5:1 de contraste con su fondo, sin atenuarse con transparencia.

#### Scenario: Fondo de página oscuro
- **WHEN** el terciario es `#010042` y el usuario abre la vista previa de un flyer
- **THEN** la ubicación, la descripción, las etiquetas de los datos y el contacto se muestran en un color claro legible

#### Scenario: Badge primario claro
- **WHEN** el primario es `#D6E7FF` y una casa tiene un badge de rol primario
- **THEN** el badge muestra su texto en un color oscuro legible sobre `#D6E7FF`

#### Scenario: Cambio de colores
- **WHEN** el usuario cambia el terciario de un color claro a uno oscuro y vuelve a la vista previa
- **THEN** todos los textos que estaban oscuros sobre el fondo de página pasan a ser claros

### Requirement: Composición de la página de una casa
La página de una casa, sea un flyer o una página de catálogo, SHALL mostrar en todos los formatos:
- una zona de fotos;
- las etiquetas de operación y de estado sobre la foto;
- el precio destacado;
- el título y la ubicación;
- una franja de datos clave con un icono por dato;
- los badges;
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
- **THEN** la página de esa casa en el catálogo muestra sus badges en todos los formatos

### Requirement: Iconos en datos, badges y contacto
Cada dato clave SHALL mostrarse con un icono propio: cuartos, baños, comedores, niveles, área construida y terreno. Cada badge cuya característica tenga un icono SHALL mostrarlo delante del texto; un badge sin icono SHALL mostrar solo el texto. Cada dato de contacto SHALL mostrarse con un icono de su tipo: teléfono, WhatsApp, email, web, Instagram y Facebook. Los iconos SHALL verse sin conexión a internet y tomar el color del texto al que acompañan.

#### Scenario: Badge con icono
- **WHEN** una casa tiene el badge "Piscina" de una característica con el icono `waves-ladder`
- **THEN** el badge muestra ese icono seguido de "Piscina", en el color de texto del badge

#### Scenario: HTML exportado sin red
- **WHEN** el usuario abre sin conexión el HTML exportado de un flyer
- **THEN** se ven todos los iconos de datos, badges y contacto

### Requirement: Portada y páginas del catálogo
La portada del catálogo SHALL mostrar su imagen a sangre, o el bloque neutro con los colores del tema si no tiene imagen, junto con el título, la descripción si la hay, el número de propiedades y la banda de contacto. Cada página de casa del catálogo SHALL llevar una cabecera con el título del catálogo y su número de página sobre el total de casas.

#### Scenario: Numeración
- **WHEN** el usuario ve la vista previa de un catálogo de 4 casas
- **THEN** la página de la segunda casa muestra el título del catálogo y "2 / 4"

#### Scenario: Portada sin imagen
- **WHEN** el catálogo no tiene portada
- **THEN** la portada muestra el bloque neutro con los colores del tema detrás del título, sin huecos

### Requirement: Distribuciones de fotos
El sistema SHALL ofrecer estas distribuciones de fotos para la zona de fotos de la página de una casa:
- "Una foto": 1 hueco.
- "Principal + 1": 2 huecos.
- "Principal + 2": 3 huecos.
- "Principal + 3 en tira": 4 huecos.
- "Mosaico de 4": 4 huecos.

Cada distribución SHALL dibujarse en todos los formatos de salida, con el hueco principal como el de mayor tamaño (salvo en el mosaico, cuyos huecos son iguales). Las distribuciones SHALL estar definidas como datos, de modo que añadir una no requiera recompilar la aplicación.

#### Scenario: Distribuciones disponibles
- **WHEN** el usuario abre la elección de fotos de una casa en un documento
- **THEN** puede elegir "Automática" o cualquiera de las cinco distribuciones, cada una con un esquema de sus huecos

#### Scenario: Misma distribución en otro formato
- **WHEN** el usuario elige "Principal + 2" y cambia la vista previa de Instagram 4:5 a Landscape 16:9
- **THEN** la vista previa muestra las mismas tres fotos, con la principal como la de mayor tamaño, dispuestas para el formato Landscape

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

### Requirement: Distribución automática
Mientras el usuario no elija una distribución para una casa, el sistema SHALL elegirla según su número de fotos: 0 o 1 → "Una foto", 2 → "Principal + 1", 3 → "Principal + 2", 4 o más → "Principal + 3 en tira". Los huecos SHALL llenarse con las primeras fotos de la casa en su orden. Volver a "Automática" SHALL descartar las fotos elegidas a mano.

#### Scenario: Casa con 5 fotos sin elección
- **WHEN** se ve la vista previa del flyer de una casa con 5 fotos sin elección propia
- **THEN** el flyer usa "Principal + 3 en tira" con las cuatro primeras fotos de la casa en su orden

#### Scenario: Volver a automática
- **WHEN** el usuario tenía "Mosaico de 4" con fotos elegidas y elige "Automática"
- **THEN** la casa vuelve a la distribución y las fotos automáticas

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

### Requirement: Fotos eliminadas o añadidas a la casa
Si se elimina una foto usada en una página, el hueco SHALL llenarse con la siguiente foto de la casa que no esté en uso en ningún hueco del documento, como en el resto de documentos. Si ya no quedan fotos libres, la página SHALL usar la distribución con más huecos que pueda llenarse. Una foto añadida a la casa después de crear el documento SHALL no entrar en él, salvo para llenar un hueco libre, hasta que el usuario la ponga o pida "Automática".

#### Scenario: Foto eliminada
- **WHEN** se elimina de la casa una foto que ocupaba un hueco de la página 2 y la casa tiene otra foto sin usar en el documento
- **THEN** ese hueco muestra esa foto y las demás páginas no cambian

#### Scenario: Sin fotos libres
- **WHEN** se elimina una foto de la página 2 y todas las demás fotos de la casa ya están en el documento
- **THEN** la página 2 pasa a la distribución con más huecos que pueda llenarse, sin huecos vacíos
