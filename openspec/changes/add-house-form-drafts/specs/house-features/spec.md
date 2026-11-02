# Spec Delta

## ADDED Requirements

### Requirement: Volver al formulario de casa
Cuando el usuario llega a la administración de características desde el formulario de una casa, la vista SHALL mostrar un botón "Volver a la casa" que regresa a ese formulario (nuevo o de la casa que se editaba). El botón SHALL permanecer tras recargar la página. Si se llega a la vista desde Ajustes, el botón SHALL NOT aparecer. Al volver, el formulario SHALL ofrecer las características creadas, activadas o desactivadas en la vista, sin perder los datos escritos.

#### Scenario: Volver a una casa nueva
- **WHEN** el usuario entra desde el formulario de una casa nueva, crea una característica y pulsa "Volver a la casa"
- **THEN** el formulario se muestra con los datos que había escrito y la nueva característica disponible

#### Scenario: Entrada desde Ajustes
- **WHEN** el usuario abre las características desde Ajustes
- **THEN** no se muestra el botón "Volver a la casa"
