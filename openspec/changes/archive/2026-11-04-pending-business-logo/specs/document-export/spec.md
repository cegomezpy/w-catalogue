# Spec Delta

## ADDED Requirements

### Requirement: Logo en portada y pie de los documentos
Si hay un logo guardado, el sistema SHALL mostrarlo en la portada de los catálogos y en la banda de pie de los flyers y de las páginas de casa de los catálogos. El logo SHALL verse completo, sin deformarse ni recortarse, y SHALL tener una altura acotada que no obligue a crecer a la banda ni cambie el reparto de la página. Si no hay logo, los documentos SHALL verse exactamente como sin esta función. Si hay logo pero no datos de contacto, el pie SHALL mostrar solo el logo. La exportación SHALL copiar el logo a la carpeta `assets/` del documento, de modo que el HTML siga mostrándolo sin la aplicación ni conexión.

#### Scenario: Flyer con logo
- **WHEN** hay un logo guardado y el usuario exporta un flyer
- **THEN** el pie del flyer muestra el logo junto a los datos de contacto en cada formato, y la página sigue siendo una sola

#### Scenario: Portada con logo
- **WHEN** hay un logo guardado y el usuario exporta un catálogo
- **THEN** la portada muestra el logo y las páginas de casas lo muestran en su pie

#### Scenario: Sin logo
- **WHEN** no hay logo guardado
- **THEN** los documentos no muestran ninguna imagen de logo ni dejan un espacio reservado

#### Scenario: Solo logo, sin contacto
- **WHEN** hay logo pero no hay ningún dato de contacto
- **THEN** el pie aparece con el logo solo

#### Scenario: Logo con proporciones extremas
- **WHEN** el logo es una imagen muy ancha de 800 × 100 px
- **THEN** el logo se ve completo dentro del pie sin deformarse ni aumentar su altura

#### Scenario: HTML exportado sin la app
- **WHEN** el usuario abre sin conexión el HTML exportado de un flyer con logo
- **THEN** el logo se ve, porque está copiado en `assets/`
