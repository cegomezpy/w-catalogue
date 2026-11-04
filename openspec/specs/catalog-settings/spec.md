# catalog-settings Specification

## Purpose

Permite al usuario definir la identidad visual (tres colores y fuentes) y los datos de contacto que llevarán todos sus flyers y catálogos, y la publica como un tema CSS reutilizable.

## Requirements

### Requirement: Colores del tema
El sistema SHALL guardar tres colores del tema: primario, secundario y terciario. Cada uno SHALL ser un color hexadecimal `#RRGGBB`. En una instalación nueva, los colores SHALL tener valores por defecto.

#### Scenario: Cambiar un color
- **WHEN** el usuario elige un nuevo color primario y guarda
- **THEN** el color queda guardado y la vista previa de Ajustes lo muestra

#### Scenario: Color inválido
- **WHEN** el usuario guarda un color con formato distinto de `#RRGGBB` (por ejemplo `azul` o `#12`)
- **THEN** el sistema rechaza el cambio con un mensaje que indica el formato esperado y conserva el valor anterior

#### Scenario: Valores por defecto
- **WHEN** la aplicación arranca por primera vez
- **THEN** los tres colores tienen valores por defecto válidos

### Requirement: Fuentes de títulos y de texto
El sistema SHALL permitir elegir una familia de fuente para títulos y otra para texto entre las fuentes disponibles en la biblioteca. Si la fuente elegida deja de existir, SHALL usar la fuente por defecto correspondiente.

#### Scenario: Elegir fuentes
- **WHEN** el usuario elige "Playfair Display" para títulos e "Inter" para texto y guarda
- **THEN** las elecciones quedan guardadas y la vista previa muestra los títulos y el texto con esas fuentes

#### Scenario: Fuente elegida eliminada
- **WHEN** la fuente de títulos elegida es una fuente importada y el usuario la elimina
- **THEN** la fuente de títulos vuelve a la fuente por defecto y el usuario recibe un aviso

### Requirement: Datos de contacto
El sistema SHALL guardar datos de contacto opcionales: nombre del negocio o agente, teléfono, WhatsApp, email, sitio web, Instagram y Facebook. Un email informado SHALL tener formato válido.

#### Scenario: Contacto parcial
- **WHEN** el usuario guarda solo el nombre y el WhatsApp
- **THEN** esos datos quedan guardados y el resto queda vacío sin error

#### Scenario: Email inválido
- **WHEN** el usuario guarda un email sin `@`
- **THEN** el sistema rechaza el cambio con un mensaje de validación

### Requirement: Moneda por defecto
El sistema SHALL guardar una moneda por defecto (código de texto corto, por ejemplo `USD`) que se propone al registrar precios. En una instalación nueva, su valor SHALL ser `USD`.

#### Scenario: Cambiar moneda por defecto
- **WHEN** el usuario cambia la moneda por defecto a `EUR`
- **THEN** los nuevos registros de precio proponen `EUR`

### Requirement: Tema publicado como CSS
El sistema SHALL publicar la configuración vigente como una hoja de estilos que define las variables `--color-primario`, `--color-secundario`, `--color-terciario`, `--fuente-titulos` y `--fuente-texto`. La hoja SHALL incluir las reglas `@font-face` de las fuentes elegidas. Además, SHALL definir los colores de texto derivados de los colores del tema:
- `--color-sobre-primario`, `--color-sobre-secundario` y `--color-sobre-terciario`: el color de texto legible sobre cada color del tema.
- `--color-primario-texto` y `--color-secundario-texto`: el color con el que se escribe cada acento sobre el fondo terciario.

#### Scenario: Tema actualizado
- **WHEN** el usuario cambia un color o una fuente y guarda
- **THEN** la siguiente solicitud de la hoja de estilos del tema refleja el nuevo valor y los colores de texto derivados recalculados

#### Scenario: Fuentes incluidas en el tema
- **WHEN** la fuente de títulos es una fuente importada
- **THEN** la hoja de estilos del tema contiene su `@font-face` con todos los pesos y estilos importados de esa familia

### Requirement: Color de texto automático por fondo
Para cada color del tema, el sistema SHALL elegir como color de texto "sobre" ese color el claro o el oscuro, el que dé mayor contraste según la fórmula de WCAG 2.x. El contraste resultante SHALL ser de al menos 4.5:1.

#### Scenario: Fondo oscuro
- **WHEN** el color terciario es `#010042`
- **THEN** `--color-sobre-terciario` es un color claro con contraste de al menos 4.5:1 sobre `#010042`

#### Scenario: Fondo claro
- **WHEN** el color primario es `#D6E7FF`
- **THEN** `--color-sobre-primario` es un color oscuro con contraste de al menos 4.5:1 sobre `#D6E7FF`

#### Scenario: Fondo de luminancia media
- **WHEN** un color del tema es `#777777`
- **THEN** su color de texto "sobre" tiene un contraste de al menos 4.5:1 con él

### Requirement: Acentos legibles sobre el fondo de página
Cuando el primario o el secundario se usan como color de texto grande (títulos, precio, valores de los datos) sobre el terciario, el sistema SHALL usar el propio color si su contraste con el terciario es de al menos 3:1. Si no, SHALL usar el mismo tono con la luminosidad ajustada lo mínimo necesario para llegar a 3:1: más oscuro sobre un terciario claro, más claro sobre uno oscuro. Si ningún ajuste del tono llega a 3:1, SHALL usar `--color-sobre-terciario`.

#### Scenario: Acento con contraste suficiente
- **WHEN** el primario es `#D6E7FF` y el terciario `#010042`
- **THEN** `--color-primario-texto` es `#D6E7FF`

#### Scenario: Acento oscuro sobre fondo oscuro
- **WHEN** el secundario es `#2F2B28` y el terciario `#010042`
- **THEN** `--color-secundario-texto` es una versión más clara del mismo tono, con contraste de al menos 3:1 sobre `#010042`

#### Scenario: Tema por defecto
- **WHEN** el secundario es `#E07A3F` y el terciario `#F4EFE6` (contraste 2.6:1)
- **THEN** `--color-secundario-texto` es una versión más oscura del mismo naranja, con contraste de al menos 3:1 sobre `#F4EFE6`

### Requirement: Vista previa del tema en vivo con aviso de contraste
La vista previa de Ajustes SHALL reflejar los colores y los textos derivados mientras el usuario los cambia, sin necesidad de guardar. Si el primario o el secundario no alcanzan 3:1 sobre el terciario, SHALL mostrar un aviso que nombre el par afectado, indique su contraste y muestre el color ajustado que usarán los documentos. El aviso SHALL no impedir guardar.

#### Scenario: Cambiar el terciario a oscuro
- **WHEN** el usuario cambia el terciario de `#F4EFE6` a `#010042` sin guardar
- **THEN** el fondo de la vista previa pasa a `#010042` y su texto pasa a un color claro

#### Scenario: Aviso de acento ilegible
- **WHEN** el secundario es `#2F2B28` y el terciario `#010042`
- **THEN** Ajustes muestra un aviso sobre el secundario sobre el terciario, y el botón Guardar sigue disponible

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
