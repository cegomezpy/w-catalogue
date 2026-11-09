# Tasks

> Requisito previo: `pending-design-model-render` aplicado.

## 1. Datos

- [x] 1.1 Migración: columna `documento_casa.paginas` rellenada desde `distribucion` y `fotos`. Verificar con test que flyers y catálogos existentes quedan con una página equivalente.
- [x] 1.2 Tipo de documento `catalogo_casa` (siempre una casa) en `DocumentService`. Verificar con test de creación y de rechazo con más de una casa.
- [x] 1.3 Guardado de páginas con unicidad de fotos en el documento, mínimo una página, ficha siempre primera. Verificar con tests de foto repetida, quitar la única página y reordenar.

## 2. Reparto automático y fotos

- [x] 2.1 Reparto en trozos de hasta 4 fotos con la regla automática, y "Automática" que lo regenera. Verificar con tests de 0, 1, 4 y 9 fotos.
- [x] 2.2 Foto eliminada: el hueco toma la siguiente foto libre del documento o la página usa una distribución menor, sin repetir fotos entre páginas. Verificar con tests de ambos casos.

## 3. Render y exportación

- [x] 3.1 Página de fotos en el diseño (`paginas.casa_fotos`) con encabezado reducido y contacto. Verificar con test de render de la página 2 sin franja de datos.
- [x] 3.2 Contexto con páginas de la casa y numeración "X de N" sin contar la portada. Verificar con test de HTML con portada y tres páginas.
- [x] 3.3 Exportación HTML y PDF con todas las páginas, igual que la vista previa. Verificar con la prueba de exportación existente ampliada.

## 4. Interfaz

- [x] 4.1 Crear un catálogo de una casa desde la pantalla de documentos. Verificar con test JS del formulario y prueba manual.
- [x] 4.2 Editor de páginas: añadir, quitar, reordenar, distribución y fotos por página. Verificar con tests JS de la lógica y prueba manual.

## 5. Cierre

- [x] 5.1 Revisión conjunta con casa de 9 fotos en cada formato y suite completa. Verificar con todos los tests en verde.
