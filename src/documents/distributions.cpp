#include "documents/distributions.hpp"

#include <algorithm>
#include <fstream>
#include <set>
#include <stdexcept>

#include "runtime/paths.hpp"

namespace fs = std::filesystem;
using Json = nlohmann::json;

namespace wcatalog {

namespace {
constexpr std::size_t kAutomaticMaxSlots = 4;
bool is_mosaic(const PhotoDistribution& d) { return d.id.rfind("mosaico", 0) == 0; }
}  // namespace

DistributionCatalog DistributionCatalog::load(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw std::runtime_error("No se encontró el archivo de distribuciones: " + to_utf8(file));
    Json doc = Json::parse(in, nullptr, false);
    if (doc.is_discarded() || !doc.is_array()) {
        throw std::runtime_error("El archivo de distribuciones no es una lista JSON válida: " + to_utf8(file));
    }

    DistributionCatalog catalog;
    std::set<std::string> seen;
    for (const Json& item : doc) {
        if (!item.is_object()) throw std::runtime_error("Distribución inválida en " + to_utf8(file));
        PhotoDistribution d;
        d.id = item.value("id", "");
        d.name = item.value("nombre", "");
        d.slots = item.value("huecos", 0);
        const bool id_ok = !d.id.empty() && d.id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos;
        if (!id_ok || d.name.empty() || d.slots < 1) {
            throw std::runtime_error("Distribución inválida en " + to_utf8(file) + ": " + item.dump());
        }
        if (!seen.insert(d.id).second) throw std::runtime_error("Distribución repetida: " + d.id);
        catalog.items_.push_back(std::move(d));
    }
    if (catalog.items_.empty()) throw std::runtime_error("No hay distribuciones definidas en " + to_utf8(file));
    return catalog;
}

std::optional<PhotoDistribution> DistributionCatalog::find(const std::string& id) const {
    for (const PhotoDistribution& d : items_) {
        if (d.id == id) return d;
    }
    return std::nullopt;
}

Json DistributionCatalog::to_json() const {
    Json out = Json::array();
    for (const PhotoDistribution& d : items_) out.push_back(Json{{"id", d.id}, {"nombre", d.name}, {"huecos", d.slots}});
    return out;
}

const PhotoDistribution& DistributionCatalog::automatic(std::size_t photo_count) const {
    const std::size_t cap = std::min(std::max<std::size_t>(photo_count, 1), kAutomaticMaxSlots);
    const PhotoDistribution* best = nullptr;
    for (const PhotoDistribution& d : items_) {
        if (static_cast<std::size_t>(d.slots) > cap) continue;
        if (!best || d.slots > best->slots || (d.slots == best->slots && is_mosaic(*best) && !is_mosaic(d))) best = &d;
    }
    return best ? *best : reduced(photo_count);
}

const PhotoDistribution& DistributionCatalog::reduced(std::size_t photo_count) const {
    const std::size_t cap = std::max<std::size_t>(photo_count, 1);
    const PhotoDistribution* best = nullptr;
    for (const PhotoDistribution& d : items_) {
        if (static_cast<std::size_t>(d.slots) > cap) continue;
        if (!best || d.slots > best->slots) best = &d;
    }
    // si ninguna cabe (el archivo no define una de 1 hueco), la de menos huecos
    if (!best) {
        best = &*std::min_element(items_.begin(), items_.end(),
                                  [](const auto& a, const auto& b) { return a.slots < b.slots; });
    }
    return *best;
}

ResolvedPhotoSlots resolve_photo_slots(const std::optional<std::string>& distribution,
                                       const std::vector<std::int64_t>& chosen,
                                       const std::vector<std::int64_t>& house_photos,
                                       const DistributionCatalog& catalog) {
    std::optional<PhotoDistribution> dist;
    if (distribution) dist = catalog.find(*distribution);
    const bool manual = dist.has_value();
    if (!manual) dist = catalog.automatic(house_photos.size());
    if (house_photos.size() < static_cast<std::size_t>(dist->slots)) dist = catalog.reduced(house_photos.size());

    const std::size_t slots = static_cast<std::size_t>(dist->slots);
    ResolvedPhotoSlots out{dist->id, {}};
    std::vector<std::optional<std::int64_t>> filled(slots);
    std::set<std::int64_t> used;

    // primero las fotos elegidas que siguen existiendo (la primera aparición gana)
    if (manual) {
        for (std::size_t i = 0; i < slots && i < chosen.size(); ++i) {
            const bool exists = std::find(house_photos.begin(), house_photos.end(), chosen[i]) != house_photos.end();
            if (exists && used.insert(chosen[i]).second) filled[i] = chosen[i];
        }
    }
    // luego cada hueco libre toma la siguiente foto de la casa que no esté en uso
    auto next = house_photos.begin();
    for (std::size_t i = 0; i < slots; ++i) {
        if (filled[i]) continue;
        while (next != house_photos.end() && used.count(*next)) ++next;
        if (next == house_photos.end()) break;
        filled[i] = *next;
        used.insert(*next);
    }
    for (const auto& f : filled) {
        if (f) out.photos.push_back(*f);
    }
    return out;
}

}  // namespace wcatalog
