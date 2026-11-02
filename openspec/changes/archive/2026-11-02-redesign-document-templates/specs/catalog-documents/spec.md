# Spec Delta

## ADDED Requirements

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

## MODIFIED Requirements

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
