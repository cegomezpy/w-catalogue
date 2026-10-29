# Spec Delta

## ADDED Requirements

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
