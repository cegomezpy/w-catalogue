## ADDED Requirements

### Requirement: Modo de descripción larga
El editor SHALL permitir elegir, por documento con casas, qué hacer cuando la descripción no cabe: "Acortar" (por defecto), "Achicar foto" o "Avisar". Los documentos existentes SHALL usar "Acortar". La elección SHALL guardarse con el documento y aplicarse a la vista previa y a la exportación. La portada del catálogo SHALL quedar fuera de este modo.

#### Scenario: Elegir Achicar foto
- **WHEN** el usuario elige "Achicar foto" en un flyer con descripción larga
- **THEN** la vista previa y el PDF muestran la descripción completa con la foto más baja

#### Scenario: Documento existente
- **WHEN** el usuario abre un documento creado antes de este cambio
- **THEN** el modo de descripción larga es "Acortar" y la vista previa no cambia

### Requirement: Alerta de descripción cortada
Si en la vista previa alguna página termina con la descripción acortada con "…", en cualquier modo, el editor SHALL mostrar una alerta visible que indique en qué página ocurre y sugiera editar el texto o cambiar a "Achicar foto". La alerta SHALL desaparecer cuando la descripción quepa. Al exportar con una alerta activa, el editor SHALL repetir el aviso sin impedir la exportación.

#### Scenario: Descripción que no cabe
- **WHEN** el modo es "Avisar" y la descripción no cabe en la vista previa
- **THEN** la descripción se corta con "…" y el editor muestra la alerta con la página afectada

#### Scenario: Se edita el texto
- **WHEN** el usuario acorta la descripción hasta que cabe
- **THEN** la alerta desaparece

#### Scenario: Exportar con alerta
- **WHEN** el usuario exporta con la alerta activa
- **THEN** el editor recuerda que la descripción está cortada y la exportación se realiza igualmente
