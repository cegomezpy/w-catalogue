# Spec Delta

## ADDED Requirements

### Requirement: El formulario conserva el trabajo al salir
Salir del formulario de una casa sin guardar SHALL NOT perder los datos escritos. Al volver al formulario de la misma casa (o de la casa nueva), el sistema SHALL mostrarlos según el comportamiento de borrador definido en `house-drafts`.

#### Scenario: Ir a características y volver
- **WHEN** el usuario rellena una casa nueva, abre el enlace "Administrar características" y regresa al formulario
- **THEN** conserva todos los datos que había escrito
