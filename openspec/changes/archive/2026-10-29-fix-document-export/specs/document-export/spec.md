# Spec Delta

## MODIFIED Requirements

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

### Requirement: Resultado y apertura de archivos
Al terminar una exportación, el sistema SHALL mostrar el resultado de cada formato (HTML generado, y PDF generado o fallido con su motivo). SHALL permitir abrir la carpeta de salida, cada HTML y cada PDF con la aplicación predeterminada de Windows. Lo que se abra SHALL mostrarse delante de la ventana de la aplicación.

#### Scenario: Abrir la carpeta
- **WHEN** el usuario pulsa "Abrir carpeta" en el resultado
- **THEN** se abre el Explorador de Windows en la carpeta de esa exportación, delante de la ventana de la aplicación

#### Scenario: Abrir un PDF
- **WHEN** el usuario pulsa "Abrir PDF" en un formato con el PDF generado
- **THEN** el PDF se abre con la aplicación predeterminada, delante de la ventana de la aplicación
