# Spec Delta

## ADDED Requirements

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
En cada documento, el sistema SHALL permitir elegir para cada casa una distribución y qué foto de esa casa ocupa cada hueco. Una foto SHALL no repetirse en dos huecos de la misma casa. La elección SHALL guardarse con el documento, SHALL no cambiar el orden de las fotos de la casa y SHALL no afectar a otros documentos. Al guardar un catálogo, las casas que siguen en él SHALL conservar su elección.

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
