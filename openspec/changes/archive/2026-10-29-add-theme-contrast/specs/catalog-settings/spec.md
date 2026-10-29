# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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
