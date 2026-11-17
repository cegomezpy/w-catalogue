#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "documents/document_service.hpp"
#include "documents/formats.hpp"
#include "documents/icon_library.hpp"
#include "fonts/font_library.hpp"
#include "houses/house_service.hpp"
#include "settings/logo_service.hpp"
#include "settings/settings_service.hpp"

namespace wcatalog {

enum class RenderMode {
    Preview,  // vista previa en la app: recursos bajo /media/
    Export,   // HTML exportado: recursos relativos bajo assets/
};

// Un archivo que el HTML exportado necesita junto a él: `from` en disco, `to` relativo a assets/.
struct AssetFile {
    std::filesystem::path from;
    std::string to;
};

// Instantánea de un documento: todos los datos que muestran las plantillas, ya resueltos. Es válida para
// cualquier formato (`for_format` la adapta) y no cambia aunque después cambien las casas o el tema.
struct DocumentSnapshot {
    Json context;
    std::vector<AssetFile> assets;  // solo en modo Export
};

// Construye el contexto de las plantillas. Toda la lógica de "qué mostrar" (textos por defecto, recorte
// de descripciones, resolución del precio, iconos) vive aquí; las plantillas solo deciden dónde y cómo.
// Los iconos van como SVG en línea en claves *_svg (null si no hay): ubicación, datos, badges y contacto.
class DocumentContextBuilder {
public:
    DocumentContextBuilder(DocumentService& documents, HouseService& houses, const SettingsService& settings,
                           const FontLibrary& fonts, const IconLibrary& icons, std::filesystem::path photos_dir);

    // Logo del negocio (opcional): si hay uno guardado, el contexto lleva `logo` {src, ancho, alto}.
    void set_logo_service(const LogoService* logo) { logo_ = logo; }

    // NotFoundError si el documento no existe; ValidationFailed si un catálogo no tiene casas
    // (en vista previa se permite, para poder editarlo).
    DocumentSnapshot snapshot(std::int64_t document_id, RenderMode mode) const;

    // Copia de la instantánea para un formato: `formato` y, solo en las casas con `badges_modo` "recortar", los
    // badges recortados a `max_badges` (`badges_restantes` cuenta los recortados; `badges_total`, todos).
    static Json for_format(const Json& snapshot_context, const DocFormat& format);

private:
    Json icon(const std::string& name) const;

    DocumentService& documents_;
    HouseService& houses_;
    const SettingsService& settings_;
    const FontLibrary& fonts_;
    const IconLibrary& icons_;
    std::filesystem::path photos_dir_;
    const LogoService* logo_ = nullptr;
};

}  // namespace wcatalog
