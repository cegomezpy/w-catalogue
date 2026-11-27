#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace wcatalog {

// Distribución de fotos (templates/distribuciones.json): cuántos huecos tiene la zona de fotos de una casa.
// Cómo se dibuja cada una vive en base.css, por formato.
struct PhotoDistribution {
    std::string id;
    std::string name;
    int slots = 0;
};

// Catálogo de distribuciones leído de un archivo de datos, para añadir una sin recompilar.
class DistributionCatalog {
public:
    // Lee el archivo. Lanza std::runtime_error con el motivo si falta o es inválido.
    static DistributionCatalog load(const std::filesystem::path& file);

    const std::vector<PhotoDistribution>& all() const { return items_; }
    std::optional<PhotoDistribution> find(const std::string& id) const;

    // [{id, nombre, huecos}]
    nlohmann::json to_json() const;

    // Distribución automática para una casa con `photo_count` fotos: la de más huecos que no supere
    // min(fotos, 4) (mínimo 1), con preferencia por las "principal-*" y "una" sobre el mosaico.
    const PhotoDistribution& automatic(std::size_t photo_count) const;

    // La de más huecos con huecos ≤ `photo_count` (mínimo 1 hueco); si empatan, la primera del archivo.
    const PhotoDistribution& reduced(std::size_t photo_count) const;

private:
    std::vector<PhotoDistribution> items_;
};

// Resultado de resolver los huecos de una casa: la distribución efectiva y la foto de cada hueco, en orden.
// Sin fotos, `photos` queda vacío y la plantilla dibuja el bloque neutro.
struct ResolvedPhotoSlots {
    std::string distribution;
    std::vector<std::int64_t> photos;
};

// Función pura: qué distribución y qué fotos se muestran para una casa.
//   distribution: la elegida, o nullopt/desconocida = automática (y entonces `chosen` se ignora).
//   chosen: id de foto elegido para cada hueco, en orden (puede ser más corta que los huecos).
//   house_photos: ids de las fotos que tiene ahora la casa, en su orden.
// Las fotos elegidas que ya no existen o están repetidas se descartan; si la casa tiene menos fotos que
// huecos, se usa la distribución reducida; cada hueco sin foto válida toma la siguiente de la casa sin usar.
ResolvedPhotoSlots resolve_photo_slots(const std::optional<std::string>& distribution,
                                       const std::vector<std::int64_t>& chosen,
                                       const std::vector<std::int64_t>& house_photos,
                                       const DistributionCatalog& catalog);

}  // namespace wcatalog
