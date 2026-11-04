## 1. Backend: almacenamiento y API del logo

- [x] 1.1 Añadir `logo_dir` a `AppPaths` (`data/logo`), crearlo en `ensure_data_dirs` y cubrirlo en `test_paths.cpp`
- [x] 1.2 Implementar `process_logo` en `imaging/` (valida PNG/JPEG, ≤ 5 MB, límite de píxeles, reduce a ≤ 800 px sin ampliar, conserva alfa) con tests de transparencia, tamaño, archivo falso y archivo grande
- [x] 1.3 Crear `LogoService` (guardar, reemplazar, quitar, estado; borra el archivo anterior) con tests de reemplazo, quitar y rechazo conservando el anterior
- [x] 1.4 Registrar `POST/DELETE/GET /api/ajustes/logo` y `GET /media/logo` en `routes_settings` con tests HTTP (subida válida, inválida, quitar, 404 sin logo)

## 2. Contexto y plantillas

- [x] 2.1 Añadir `logo` (`src`, `ancho`, `alto` o `null`) al contexto en `document_context.cpp`, con el archivo en `assets/` al exportar y `/media/logo?v=` en vista previa; test en `test_document_context.cpp`
- [x] 2.2 Crear `_logo.html`, incluirlo en `_contacto.html` (el pie se muestra con contacto o con logo) y en el panel de `_portada.html`
- [x] 2.3 Añadir estilos del logo en `base.css` (altura acotada, `object-fit: contain`) para los tres formatos
- [x] 2.4 Tests de render: con logo, sin logo, solo logo sin contacto, logo muy ancho; comprobar que siguen siendo una página y que el ajuste de contenido no cambia
- [x] 2.5 Test de exportación: el logo se copia a `assets/` y el HTML lo referencia con ruta relativa

## 3. Interfaz de Ajustes

- [x] 3.1 Añadir la tarjeta "Logo" en `index.html` y `ajustes.js`: vista previa, botones "Subir logo" y "Quitar logo", error del servidor y ayuda sobre fondo transparente
- [x] 3.2 Prueba manual en la app (la hace el usuario): subir, reemplazar, quitar y exportar un flyer y un catálogo
