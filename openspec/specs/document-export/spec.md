# document-export Specification

## Purpose
Convierte flyers y catálogos en archivos entregables. Garantiza siempre un HTML+CSS autocontenido e intenta además un PDF por formato, de modo que un fallo del PDF nunca deje al usuario sin resultado.

## Requirements

### Requirement: HTML+CSS siempre disponible
Al exportar un documento, el sistema SHALL generar siempre, por cada formato elegido, un archivo HTML con su CSS. Ese HTML SHALL mostrar el documento correctamente al abrirse desde el disco, sin la aplicación en ejecución y sin conexión a internet. Las fotos y fuentes que use SHALL copiarse a la carpeta de salida. Cada página del HTML exportado SHALL tener la misma composición que la vista previa de su formato (proporciones, márgenes interiores y tamaños de letra), y al abrirlo en el navegador SHALL poder recorrerse con scroll hasta la última página.

#### Scenario: Abrir el HTML sin la app
- **WHEN** el usuario exporta un flyer, cierra la aplicación y abre el HTML exportado con doble clic sin conexión a internet
- **THEN** el documento se ve con sus fotos, colores y fuentes

#### Scenario: Carpeta de salida movida
- **WHEN** el usuario copia la carpeta de una exportación a otra máquina
- **THEN** el HTML se sigue viendo correctamente

#### Scenario: Composición igual a la vista previa
- **WHEN** el usuario exporta un flyer en Instagram 4:5 y abre el HTML exportado
- **THEN** la página tiene los mismos márgenes interiores, tamaños de título y precio y proporción de la foto que la vista previa en Instagram 4:5

#### Scenario: Catálogo con varias páginas
- **WHEN** el usuario abre el HTML exportado de un catálogo de 3 casas
- **THEN** puede desplazarse por la portada y las 3 páginas de casas

### Requirement: PDF como intento con respaldo
Después de generar los HTML, el sistema SHALL intentar crear un PDF por cada formato elegido, con el tamaño de página exacto del formato, el texto seleccionable y las fuentes incrustadas. El intento SHALL darse por terminado solo cuando hayan finalizado todos los procesos de Edge que inició, y SHALL considerarse correcto solo si existe un PDF válido. Si el PDF de un formato no puede generarse, el sistema SHALL conservar los HTML, continuar con los demás formatos e informar el motivo por formato. Por cada intento, el log de la aplicación SHALL registrar el formato, la duración, el código de salida de Edge y el motivo del fallo, si lo hay.

#### Scenario: Exportación completa
- **WHEN** el usuario exporta un flyer en los tres formatos y Edge funciona
- **THEN** la carpeta de salida contiene tres HTML y tres PDF, y cada PDF tiene el tamaño de página de su formato

#### Scenario: Exportación desde la aplicación abierta
- **WHEN** el usuario abre WCatalog de forma normal y exporta un catálogo de 3 casas con Edge instalado
- **THEN** la carpeta de salida contiene un PDF por formato con la portada y las 3 páginas de casas

#### Scenario: Edge no disponible
- **WHEN** el usuario exporta y Edge no se encuentra o falla
- **THEN** la carpeta de salida contiene los HTML, el resultado indica "PDF no generado" con el motivo, e invita a abrir el HTML y usar "Guardar como PDF"

#### Scenario: Perfil de Edge ocupado
- **WHEN** el perfil de Edge que usa la exportación está ocupado por otro proceso de Edge
- **THEN** el resultado del formato indica que el PDF no se generó porque Edge ya estaba en uso, y el HTML se conserva

#### Scenario: Tiempo agotado
- **WHEN** la generación del PDF de un formato supera su tiempo máximo
- **THEN** el sistema detiene ese intento y todos los procesos de Edge que inició, lo informa como fallido por tiempo y conserva el HTML

### Requirement: HTML preparado para guardar como PDF manualmente
El HTML exportado SHALL incluir un botón "Guardar como PDF" que abre el diálogo de impresión del navegador, junto con una indicación breve de cómo usarlo. El botón y la indicación SHALL no aparecer en lo impreso. Al imprimir, el HTML SHALL producir páginas con el tamaño del formato, sin márgenes y con los colores y fondos tal como se ven en pantalla.

#### Scenario: Guardar como PDF desde el navegador
- **WHEN** el usuario abre el HTML en Edge o Chrome, pulsa "Guardar como PDF" y elige "Guardar como PDF" en el diálogo
- **THEN** obtiene un PDF con el tamaño de página del formato, con fondos y colores, y sin el botón

### Requirement: Contenido opcional sin huecos
Los documentos SHALL omitir todo bloque cuyo dato no exista, sin dejar espacios vacíos:
- **Precio:** si la casa no tiene precio, se muestra "Consultar" o nada, según la opción de la casa.
- **Coordenadas:** si no las hay, no se muestran las coordenadas ni el enlace al mapa.
- **Fotos:**
  - Si la casa no tiene fotos, se muestra un bloque neutro con los colores del tema.
  - Si una foto elegida para un hueco ya no existe, el hueco se llena con la siguiente foto de la casa que no esté en uso.
  - Si la casa no tiene fotos suficientes para la distribución elegida, se usa la distribución con más huecos que sí pueda llenarse. Ningún hueco de foto queda vacío.
- **Badges y contacto:** si no los hay, no aparecen sus secciones.

#### Scenario: Casa mínima
- **WHEN** se exporta el flyer de una casa que solo tiene título
- **THEN** el documento muestra el título, el bloque neutro de foto y el precio "Consultar", sin secciones vacías

#### Scenario: Precio oculto
- **WHEN** la casa no tiene precio y su opción es "ocultar"
- **THEN** el documento no muestra ningún texto de precio

#### Scenario: Con coordenadas
- **WHEN** la casa tiene coordenadas
- **THEN** el documento muestra la ubicación con un enlace que abre esas coordenadas en Google Maps

#### Scenario: Foto elegida eliminada
- **WHEN** el flyer tiene la foto 4 en un hueco y el usuario elimina esa foto de la casa
- **THEN** el hueco muestra la siguiente foto de la casa que no esté ya en otro hueco

#### Scenario: Fotos insuficientes
- **WHEN** el flyer tiene "Mosaico de 4" y la casa se queda con 3 fotos
- **THEN** el flyer muestra "Principal + 2" con esas 3 fotos, sin huecos vacíos

#### Scenario: Solo las fotos usadas
- **WHEN** el usuario exporta un flyer con "Principal + 2" de una casa con 10 fotos
- **THEN** la carpeta `assets/` de la exportación contiene solo las 3 fotos mostradas

### Requirement: Estructura de páginas
Un flyer SHALL ocupar exactamente una página en cada formato. Un catálogo de varias casas SHALL tener una página de portada (título, descripción, portada y contacto) seguida de una página por casa. Un catálogo de una casa SHALL tener la portada opcional seguida de las páginas definidas por el usuario, cada una en una página de salida, numeradas "X de N" contando solo las páginas de la casa. Ningún contenido SHALL desbordarse a otra página.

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

#### Scenario: Catálogo de una casa con tres páginas
- **WHEN** se exporta el catálogo de una casa con portada y tres páginas
- **THEN** el HTML y el PDF tienen cuatro páginas y las de la casa se numeran "1 de 3", "2 de 3" y "3 de 3"

### Requirement: Carpeta y nombres de salida
Cada exportación SHALL crear una carpeta nueva dentro de la carpeta de datos, con el nombre `<fecha-hora>_<titulo-sin-tildes>_<flyer|catalogo>`. Dentro, SHALL contener un archivo por formato (`<formato>.html` y, si se generó, `<formato>.pdf`) y una carpeta `assets/`. Una exportación SHALL no sobrescribir nunca otra anterior.

#### Scenario: Dos exportaciones seguidas
- **WHEN** el usuario exporta el mismo documento dos veces en el mismo minuto
- **THEN** existen dos carpetas distintas y la primera no se modifica

### Requirement: Exportación como instantánea
Los archivos exportados SHALL reflejar los datos del momento de la exportación y SHALL no cambiar si después se modifican las casas, las fotos o el tema.

#### Scenario: Editar después de exportar
- **WHEN** el usuario exporta un flyer y luego cambia el precio de la casa
- **THEN** el HTML y el PDF ya exportados conservan el precio anterior

### Requirement: Resultado y apertura de archivos
Al terminar una exportación, el sistema SHALL mostrar el resultado de cada formato (HTML generado, y PDF generado o fallido con su motivo). SHALL permitir abrir la carpeta de salida, cada HTML y cada PDF con la aplicación predeterminada de Windows. Lo que se abra SHALL mostrarse delante de la ventana de la aplicación.

#### Scenario: Abrir la carpeta
- **WHEN** el usuario pulsa "Abrir carpeta" en el resultado
- **THEN** se abre el Explorador de Windows en la carpeta de esa exportación, delante de la ventana de la aplicación

#### Scenario: Abrir un PDF
- **WHEN** el usuario pulsa "Abrir PDF" en un formato con el PDF generado
- **THEN** el PDF se abre con la aplicación predeterminada, delante de la ventana de la aplicación

### Requirement: Una exportación a la vez
El sistema SHALL procesar una sola exportación a la vez. Si se solicita otra mientras una está en curso, SHALL rechazarla con un mensaje que indica que hay una exportación en curso.

#### Scenario: Doble clic en exportar
- **WHEN** el usuario pulsa "Exportar" dos veces seguidas
- **THEN** solo se realiza una exportación y la segunda petición recibe el aviso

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
