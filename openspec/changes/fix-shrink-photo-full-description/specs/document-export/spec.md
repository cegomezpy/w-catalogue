## MODIFIED Requirements

### Requirement: Estructura de páginas
Un flyer SHALL ocupar exactamente una página en cada formato. Un catálogo de varias casas SHALL tener una página de portada (título, descripción, portada y contacto) seguida de una página por casa. Un catálogo de una casa SHALL tener la portada opcional seguida de las páginas definidas por el usuario, cada una en una página de salida, numeradas "X de N" contando solo las páginas de la casa. Ningún contenido SHALL desbordarse a otra página.

El título, el precio, la franja de datos clave y la banda de contacto SHALL verse siempre completos. Si el contenido de una página no cabe, el sistema SHALL liberar espacio según el modo de descripción larga del documento:
- "Acortar": acortar la descripción por líneas completas, terminando en "…".
- "Achicar foto": reducir la zona de fotos (su alto en páginas verticales y su ancho en las apaisadas) todo lo necesario, con un mínimo residual del 5 % de la página, para mostrar la descripción completa, sin límite de líneas y sin "…", por larga que sea.

Después, con el modo de badges "Recortar", SHALL reducir los badges visibles, resumiendo los sobrantes como "+N"; con "Todos" o "Repartir", ocultar la descripción y, si aun así no cabe, reducir el tamaño de los badges (hasta el 70 %) sin ocultar ninguno.

El tope de badges por formato SHALL aplicarse solo en el modo "Recortar". Cuando una página termine con la descripción acortada, el sistema SHALL marcarla como tal en el HTML para que el editor pueda avisar.

#### Scenario: Flyer con muchos badges
- **WHEN** una casa tiene 14 badges, el modo es "Recortar" y el formato admite 8
- **THEN** el flyer muestra como mucho 8 badges y un indicador "+N" con los restantes, en una sola página

#### Scenario: Descripción larga con badges
- **WHEN** una casa tiene una descripción de 1500 caracteres y 6 badges, el modo de descripción es "Acortar" y se ve en Instagram 4:5
- **THEN** la descripción se acorta con "…", la zona de fotos mantiene su tamaño y los 6 badges, el precio, los datos y el contacto se ven completos

#### Scenario: Descripción larga en modo Achicar foto
- **WHEN** una casa tiene una descripción de 700 caracteres y el modo de descripción es "Achicar foto"
- **THEN** la descripción se ve completa, sin "…", y la zona de fotos es más baja que en modo "Acortar"

#### Scenario: Descripción muy larga en modo Achicar foto
- **WHEN** una casa tiene una descripción de 2500 caracteres y el modo de descripción es "Achicar foto"
- **THEN** la descripción se ve completa, sin "…" ni más de 40 líneas de tope, la zona de fotos se reduce hasta lo necesario sin bajar del 5 % de la página y la página no queda marcada como descripción cortada

#### Scenario: Casa con todo al máximo
- **WHEN** una casa tiene título largo, todos los datos clave, 14 badges largos y una descripción de 1500 caracteres, y el modo de badges es "Recortar"
- **THEN** la página muestra completos el título, el precio, los datos y el contacto, la descripción acortada y los badges que quepan seguidos de "+N", sin que nada quede cortado a media línea

#### Scenario: Igual en PDF
- **WHEN** el usuario exporta esa misma casa a PDF
- **THEN** el PDF muestra el mismo reparto de descripción, foto y badges que la vista previa

#### Scenario: Catálogo de una casa con tres páginas
- **WHEN** se exporta el catálogo de una casa con portada y tres páginas
- **THEN** el HTML y el PDF tienen cuatro páginas y las de la casa se numeran "1 de 3", "2 de 3" y "3 de 3"
