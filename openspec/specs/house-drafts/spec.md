# house-drafts Specification

## Purpose

Conserva lo que el usuario ha escrito en el formulario de una casa cuando sale de él sin guardar, de modo que pueda volver y continuar, y descarta los borradores abandonados pasadas 24 horas.

## Requirements

### Requirement: Guardado automático del borrador
El sistema SHALL guardar como borrador los datos del formulario de casa (campos de texto, estado, precio y moneda, coordenadas y valores de características) mientras el usuario los edita, tanto en una casa nueva como al editar una existente. Cada casa existente SHALL tener su propio borrador, y la casa nueva SHALL tener uno. El borrador SHALL guardarse también justo antes de que el usuario salga del formulario hacia otra vista. Un formulario sin ningún dato escrito ni cambio respecto a lo guardado SHALL NOT generar borrador.

#### Scenario: Borrador de una casa nueva
- **WHEN** el usuario escribe el título "Casa en Miramar" en una casa nueva y espera unos instantes
- **THEN** el sistema conserva un borrador de la casa nueva con ese título

#### Scenario: Salir del formulario
- **WHEN** el usuario escribe un dato y pulsa de inmediato "Administrar características"
- **THEN** el dato queda guardado en el borrador antes de abrir esa vista

#### Scenario: Formulario sin cambios
- **WHEN** el usuario abre el formulario de una casa nueva y sale sin escribir nada
- **THEN** no se crea ningún borrador

### Requirement: Recuperación del borrador
Al abrir el formulario de una casa (nueva o existente) que tiene un borrador vigente, el sistema SHALL rellenarlo con los datos del borrador en lugar de los guardados y SHALL indicar que se ha recuperado un borrador. El usuario SHALL poder descartarlo y volver a los datos guardados de la casa, o a un formulario vacío si es nueva. Si una característica del borrador ya no existe o está desactivada, el sistema SHALL ignorar su valor sin error.

#### Scenario: Volver desde características
- **WHEN** el usuario escribe datos en una casa nueva, va a administrar características y vuelve al formulario
- **THEN** el formulario muestra los datos escritos y el aviso "Borrador recuperado"

#### Scenario: Descartar el borrador
- **WHEN** el usuario pulsa "Descartar borrador" en un formulario de casa nueva
- **THEN** el formulario queda vacío y el borrador se elimina

#### Scenario: Característica eliminada mientras tanto
- **WHEN** el borrador contiene un valor de una característica que el usuario eliminó después
- **THEN** el formulario se abre sin ese valor y sin mostrar error

### Requirement: El borrador no es una casa
Un borrador SHALL NOT contarse como casa: no aparece entre las casas de la lista, ni puede añadirse a documentos, ni incluirse en exportaciones. Las fotos SHALL NOT formar parte del borrador.

#### Scenario: Lista de casas con borrador
- **WHEN** existe un borrador de casa nueva y el usuario abre la lista de casas
- **THEN** la tabla de casas no incluye ninguna casa nueva

### Requirement: Lista de borradores
La lista de casas SHALL mostrar, en una sección aparte "Borradores sin guardar", los borradores vigentes (título o "Sin título", y fecha de modificación). Pulsar uno SHALL abrir el formulario con sus datos. El usuario SHALL poder eliminar un borrador desde esa sección. Un borrador SHALL conservarse al cambiar a cualquier otra vista de la aplicación y SHALL eliminarse únicamente al guardar la casa, al descartarlo o eliminarlo manualmente, o al caducar.

#### Scenario: Salir a Documentos y volver
- **WHEN** el usuario escribe datos en una casa nueva, abre Documentos y vuelve a Casas
- **THEN** la lista muestra el borrador "Borradores sin guardar" y al abrirlo el formulario recupera los datos

#### Scenario: Eliminar el borrador manualmente
- **WHEN** el usuario pulsa "Eliminar borrador" en la sección de borradores
- **THEN** el borrador desaparece de la lista y deja de existir

### Requirement: Eliminación al guardar
Al guardar la casa con éxito, el sistema SHALL eliminar el borrador correspondiente. Si el guardado falla por datos inválidos, el borrador SHALL conservarse.

#### Scenario: Guardar la casa
- **WHEN** el usuario guarda una casa nueva con borrador
- **THEN** la casa se crea y el borrador de casa nueva deja de existir

#### Scenario: Guardado rechazado
- **WHEN** el usuario intenta guardar con el título vacío
- **THEN** se muestra el error y el borrador sigue disponible

### Requirement: Caducidad configurable
Un borrador SHALL eliminarse cuando haya pasado el plazo de conservación desde su última modificación sin que se haya guardado la casa. El plazo SHALL ser 24 horas por defecto y el usuario SHALL poder cambiarlo en Ajustes (número entero de horas entre 1 y 8760). Un borrador caducado SHALL NOT recuperarse al abrir el formulario, aunque la aplicación haya estado cerrada.

#### Scenario: Borrador caducado
- **WHEN** han pasado más de 24 horas desde la última modificación de un borrador y el usuario abre el formulario
- **THEN** el formulario se muestra sin borrador y este se elimina

#### Scenario: Borrador vigente tras reiniciar
- **WHEN** el usuario cierra la aplicación con un borrador de hace 2 horas y la vuelve a abrir
- **THEN** el formulario recupera el borrador

#### Scenario: Plazo cambiado en Ajustes
- **WHEN** el usuario fija el plazo en 48 horas y un borrador tiene 30 horas desde su última modificación
- **THEN** el borrador sigue vigente

#### Scenario: Cada cambio renueva el plazo
- **WHEN** el usuario modifica un borrador de hace 23 horas
- **THEN** el borrador vuelve a durar 24 horas desde esa modificación
