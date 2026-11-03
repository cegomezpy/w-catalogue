# Spec Delta

## MODIFIED Requirements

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
