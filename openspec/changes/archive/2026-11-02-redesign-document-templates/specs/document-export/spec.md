# Spec Delta

## MODIFIED Requirements

### Requirement: Estructura de páginas
Un flyer SHALL ocupar exactamente una página en cada formato. Un catálogo SHALL tener una página de portada (título, descripción, portada y contacto) seguida de una página por casa. Ningún contenido SHALL desbordarse a otra página.

El título, el precio, la franja de datos clave y la banda de contacto SHALL verse siempre completos. Si el contenido de una página no cabe, el sistema SHALL liberar espacio en este orden:
1. acortar la descripción por líneas completas, terminando en "…";
2. reducir los badges visibles, resumiendo los sobrantes como "+N".

El número de badges SHALL limitarse además al máximo del formato.

#### Scenario: Flyer con muchos badges
- **WHEN** una casa tiene 14 badges y el formato admite 8
- **THEN** el flyer muestra como mucho 8 badges y un indicador "+N" con los restantes, en una sola página

#### Scenario: Descripción larga con badges
- **WHEN** una casa tiene una descripción de 1500 caracteres y 6 badges, y se ve en Instagram 4:5
- **THEN** la descripción se acorta con "…" y los 6 badges, el precio, los datos y el contacto se ven completos

#### Scenario: Casa con todo al máximo
- **WHEN** una casa tiene título largo, todos los datos clave, 14 badges largos y una descripción de 1500 caracteres
- **THEN** la página muestra completos el título, el precio, los datos y el contacto, la descripción acortada y los badges que quepan seguidos de "+N", sin que nada quede cortado a media línea

#### Scenario: Igual en PDF
- **WHEN** el usuario exporta esa misma casa a PDF
- **THEN** el PDF muestra el mismo reparto de descripción y badges que la vista previa
