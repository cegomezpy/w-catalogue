#include "documents/document_service.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <random>
#include <set>

#include "documents/document_text.hpp"
#include "imaging/photo_pipeline.hpp"
#include "runtime/log.hpp"
#include "runtime/paths.hpp"

namespace fs = std::filesystem;

namespace wcatalog {

namespace {

const char* const kNow = "strftime('%Y-%m-%dT%H:%M:%fZ', 'now')";

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto a = s.find_first_not_of(ws);
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(ws) - a + 1);
}

std::size_t utf8_length(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++n;
    }
    return n;
}

std::string random_name() {
    static std::mutex m;
    static std::mt19937_64 rng{std::random_device{}()};
    std::lock_guard<std::mutex> lock(m);
    char buf[40];
    std::snprintf(buf, sizeof buf, "%016llx%016llx", static_cast<unsigned long long>(rng()),
                  static_cast<unsigned long long>(rng()));
    return buf;
}

void write_file(const fs::path& file, const std::uint8_t* data, std::size_t size) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (out) out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    if (!out) throw std::runtime_error("No se pudo escribir el archivo: " + to_utf8(file));
}

struct TmpDirGuard {
    fs::path dir;
    ~TmpDirGuard() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

void bind_opt_text(Statement& st, int i, const std::optional<std::string>& v) {
    if (v) st.bind(i, *v);
    else st.bind_null(i);
}

}  // namespace

struct DocumentService::Parsed {
    std::optional<std::string> title, description;
    std::int64_t house_id = 0;  // flyer
    struct Entry {
        std::int64_t house_id = 0;
        std::optional<std::string> short_description;
    };
    std::vector<Entry> houses;  // catálogo
    Json formats = Json::array();
    bool has_formats = false;
};

DocumentService::DocumentService(Database& db, const FormatCatalog& formats, const DistributionCatalog& distributions,
                                 DocumentPaths paths)
    : db_(db), formats_(formats), distributions_(distributions), paths_(std::move(paths)) {}

fs::path DocumentService::doc_dir(std::int64_t id) const { return paths_.documents_dir / std::to_string(id); }

std::string DocumentService::type_of(std::int64_t id) const {
    Statement st = db_.prepare("SELECT tipo FROM documento WHERE id = ?");
    st.bind(1, id);
    if (!st.step()) throw NotFoundError("El documento no existe");
    return st.column_text(0);
}

DocumentService::Parsed DocumentService::parse(const Json& payload, bool creating, const std::string& type) const {
    std::map<std::string, std::string> errors;
    Parsed p;
    if (!payload.is_object()) throw ValidationFailed({{"", "Se esperaba un objeto JSON"}});

    // texto opcional: ausente, null o vacío -> sin valor propio
    auto optional_text = [&](const char* key, std::size_t max_chars, std::optional<std::string>& target) {
        if (!payload.contains(key) || payload[key].is_null()) return;
        if (!payload[key].is_string()) {
            errors[key] = "Debe ser un texto";
            return;
        }
        const std::string v = trim(payload[key].get<std::string>());
        if (utf8_length(v) > max_chars) errors[key] = "Máximo " + std::to_string(max_chars) + " caracteres";
        else if (!v.empty()) target = v;
    };
    optional_text("titulo", kMaxDocumentTitleChars, p.title);
    optional_text("descripcion", kMaxDocumentDescriptionChars, p.description);

    auto existing_house = [&](std::int64_t id) {
        Statement st = db_.prepare("SELECT 1 FROM casa WHERE id = ?");
        st.bind(1, id);
        return st.step();
    };

    if (type != "catalogo") {  // flyer y catálogo de una casa: una sola casa
        if (type == "catalogo_casa" && payload.contains("casas") && !payload["casas"].is_null()) {
            errors["casas"] = "El catálogo de una casa tiene una sola casa: use casa_id";
        }
        if (creating) {
            if (!payload.contains("casa_id") || !payload["casa_id"].is_number_integer()) {
                errors["casa_id"] = "Elija la casa del documento";
            } else {
                p.house_id = payload["casa_id"].get<std::int64_t>();
                if (!existing_house(p.house_id)) errors["casa_id"] = "La casa no existe";
            }
        }
    } else {
        if (!p.title && !errors.count("titulo")) errors["titulo"] = "El título del catálogo es obligatorio";
        const bool has_list = payload.contains("casas") && payload["casas"].is_array();
        if (!has_list || payload["casas"].empty()) {
            errors["casas"] = "Hace falta al menos una casa";
        } else if (payload["casas"].size() > static_cast<std::size_t>(kMaxHousesPerCatalog)) {
            errors["casas"] = "Un catálogo admite como máximo " + std::to_string(kMaxHousesPerCatalog) + " casas";
        } else {
            std::set<std::int64_t> seen;
            for (const Json& item : payload["casas"]) {
                if (!item.is_object() || !item.contains("casa_id") || !item["casa_id"].is_number_integer()) {
                    errors["casas"] = "Cada casa necesita un casa_id entero";
                    break;
                }
                Parsed::Entry e;
                e.house_id = item["casa_id"].get<std::int64_t>();
                if (!existing_house(e.house_id)) {
                    errors["casas"] = "La casa " + std::to_string(e.house_id) + " no existe";
                    break;
                }
                if (!seen.insert(e.house_id).second) {
                    errors["casas"] = "Una casa está repetida en el catálogo";
                    break;
                }
                if (item.contains("descripcion_corta") && !item["descripcion_corta"].is_null()) {
                    if (!item["descripcion_corta"].is_string()) {
                        errors["casas"] = "La descripción corta debe ser un texto";
                        break;
                    }
                    const std::string v = trim(item["descripcion_corta"].get<std::string>());
                    if (utf8_length(v) > static_cast<std::size_t>(kMaxShortDescriptionChars)) {
                        errors["casas"] = "La descripción corta admite como máximo " +
                                          std::to_string(kMaxShortDescriptionChars) + " caracteres";
                        break;
                    }
                    if (!v.empty()) e.short_description = v;
                }
                p.houses.push_back(std::move(e));
            }
        }
    }

    if (payload.contains("formatos_preferidos") && !payload["formatos_preferidos"].is_null()) {
        const Json& f = payload["formatos_preferidos"];
        if (!f.is_array()) {
            errors["formatos_preferidos"] = "Debe ser una lista de formatos";
        } else {
            for (const Json& id : f) {
                if (!id.is_string() || !formats_.find(id.get<std::string>())) {
                    errors["formatos_preferidos"] = "Formato desconocido";
                    break;
                }
            }
            if (!errors.count("formatos_preferidos")) {
                p.formats = f;
                p.has_formats = true;
            }
        }
    }

    if (!errors.empty()) throw ValidationFailed(std::move(errors));
    return p;
}

// Upsert y no borrar-e-insertar: las casas que siguen en el documento conservan su elección de fotos.
void DocumentService::write_houses(std::int64_t doc_id, const Parsed& p) {
    Statement up = db_.prepare(
        "INSERT INTO documento_casa (documento_id, casa_id, orden, descripcion_corta) VALUES (?, ?, ?, ?) "
        "ON CONFLICT (documento_id, casa_id) DO UPDATE SET orden = excluded.orden, "
        "descripcion_corta = excluded.descripcion_corta");
    std::int64_t order = 0;
    for (const Parsed::Entry& e : p.houses) {
        up.reset();
        up.bind(1, doc_id).bind(2, e.house_id).bind(3, ++order);
        bind_opt_text(up, 4, e.short_description);
        up.step();
    }
    // las casas que ya no están salen del documento (con su elección)
    Statement sel = db_.prepare("SELECT casa_id FROM documento_casa WHERE documento_id = ?");
    sel.bind(1, doc_id);
    std::vector<std::int64_t> gone;
    while (sel.step()) {
        const std::int64_t id = sel.column_int(0);
        const bool kept = std::any_of(p.houses.begin(), p.houses.end(), [&](const Parsed::Entry& e) { return e.house_id == id; });
        if (!kept) gone.push_back(id);
    }
    Statement del = db_.prepare("DELETE FROM documento_casa WHERE documento_id = ? AND casa_id = ?");
    for (std::int64_t id : gone) {
        del.reset();
        del.bind(1, doc_id).bind(2, id);
        del.step();
    }
}

Json DocumentService::create(const Json& payload) {
    if (!payload.is_object() || !payload.contains("tipo") || !payload["tipo"].is_string() ||
        (payload["tipo"] != "flyer" && payload["tipo"] != "catalogo" && payload["tipo"] != "catalogo_casa")) {
        throw ValidationFailed({{"tipo", "El tipo debe ser flyer, catalogo o catalogo_casa"}});
    }
    const std::string type = payload["tipo"].get<std::string>();
    Parsed p = parse(payload, true, type);

    std::int64_t id = 0;
    {
        Transaction tx(db_);
        Statement ins = db_.prepare(std::string("INSERT INTO documento (tipo, titulo, descripcion, formatos_preferidos, "
                                                "creado, actualizado) VALUES (?, ?, ?, ?, ") + kNow + ", " + kNow + ")");
        ins.bind(1, type);
        bind_opt_text(ins, 2, p.title);
        bind_opt_text(ins, 3, p.description);
        ins.bind(4, p.formats.dump());
        ins.step();
        id = db_.last_insert_rowid();
        if (type != "catalogo") p.houses.push_back({p.house_id, std::nullopt});
        write_houses(id, p);
        if (type == "catalogo_casa") store_pages(id, p.house_id, automatic_pages(p.house_id));
        tx.commit();
    }
    return get(id);
}

Json DocumentService::update(std::int64_t id, const Json& payload) {
    const std::string type = type_of(id);
    Parsed p = parse(payload, false, type);

    Transaction tx(db_);
    {
        Statement up = db_.prepare(std::string("UPDATE documento SET titulo = ?, descripcion = ?, "
                                               "formatos_preferidos = COALESCE(?, formatos_preferidos), actualizado = ") +
                                   kNow + " WHERE id = ?");
        bind_opt_text(up, 1, p.title);
        bind_opt_text(up, 2, p.description);
        if (p.has_formats) up.bind(3, p.formats.dump());
        else up.bind_null(3);
        up.bind(4, id);
        up.step();
    }
    if (type == "catalogo") {
        write_houses(id, p);
        drop_cover_if_invalid(id);
    }
    tx.commit();
    return get(id);
}

// La portada elegida entre las fotos de las casas deja de valer si su casa sale del catálogo.
void DocumentService::drop_cover_if_invalid(std::int64_t doc_id) {
    Statement up = db_.prepare(
        "UPDATE documento SET portada_foto_id = NULL WHERE id = ? AND portada_foto_id IS NOT NULL AND "
        "portada_foto_id NOT IN (SELECT f.id FROM foto f JOIN documento_casa dc ON dc.casa_id = f.casa_id "
        "WHERE dc.documento_id = ?)");
    up.bind(1, doc_id).bind(2, doc_id);
    up.step();
}

void DocumentService::remove_cover_files(std::int64_t id) const {
    std::error_code ec;
    fs::remove_all(doc_dir(id), ec);
    if (ec) log().warn("No se pudo borrar la carpeta del documento " + std::to_string(id) + ": " + ec.message());
}

void DocumentService::remove(std::int64_t id) {
    {
        Statement st = db_.prepare("DELETE FROM documento WHERE id = ?");
        st.bind(1, id);
        st.step();
    }
    if (db_.changes() == 0) throw NotFoundError("El documento no existe");
    remove_cover_files(id);
}

Json DocumentService::get(std::int64_t id) const {
    Json doc;
    std::int64_t cover_photo = 0;
    bool own_cover = false;
    {
        Statement st = db_.prepare(
            "SELECT id, tipo, titulo, descripcion, portada_foto_id, portada_propia, formatos_preferidos, creado, "
            "actualizado FROM documento WHERE id = ?");
        st.bind(1, id);
        if (!st.step()) throw NotFoundError("El documento no existe");
        doc = Json{{"id", st.column_int(0)},
                   {"tipo", st.column_text(1)},
                   {"titulo", st.is_null(2) ? Json(nullptr) : Json(st.column_text(2))},
                   {"descripcion", st.is_null(3) ? Json(nullptr) : Json(st.column_text(3))},
                   {"formatos_preferidos", Json::parse(st.column_text(6), nullptr, false)},
                   {"creado", st.column_text(7)},
                   {"actualizado", st.column_text(8)}};
        if (doc["formatos_preferidos"].is_discarded()) doc["formatos_preferidos"] = Json::array();
        cover_photo = st.is_null(4) ? 0 : st.column_int(4);
        own_cover = st.column_int(5) != 0;
    }

    Json houses = Json::array();
    std::string first_title, first_description;
    {
        Statement st = db_.prepare(
            "SELECT dc.casa_id, c.titulo, c.descripcion, dc.orden, dc.descripcion_corta, dc.paginas, dc.badges_modo, dc.descripcion_modo "
            "FROM documento_casa dc "
            "JOIN casa c ON c.id = dc.casa_id WHERE dc.documento_id = ? ORDER BY dc.orden, dc.casa_id");
        st.bind(1, id);
        while (st.step()) {
            const std::string description = st.column_text(2);
            const bool has_short = !st.is_null(4);
            if (houses.empty()) {
                first_title = st.column_text(1);
                first_description = description;
            }
            Json pages = parse_pages(st.column_text(5));
            Json choice = Json{{"distribucion", pages[0]["distribucion"]}, {"fotos", pages[0]["fotos"]}};
            houses.push_back(Json{{"casa_id", st.column_int(0)},
                                  {"titulo", st.column_text(1)},
                                  {"orden", st.column_int(3)},
                                  {"descripcion_corta", has_short ? Json(st.column_text(4)) : Json(nullptr)},
                                  {"descripcion_corta_efectiva",
                                   has_short ? st.column_text(4) : make_short_description(description)},
                                  {"fotos_eleccion", choice},
                                  {"badges_modo", st.column_text(6)},
                                  {"descripcion_modo", st.column_text(7)},
                                  {"paginas", pages}});
        }
    }
    const bool multipage = doc["tipo"] == "catalogo_casa";
    for (Json& h : houses) {
        Json effective = effective_pages(h["casa_id"].get<std::int64_t>(), h["paginas"]);
        h["fotos_efectivas"] = Json{{"distribucion", effective[0]["distribucion"]}, {"fotos", effective[0]["fotos"]}};
        if (multipage) h["paginas_efectivas"] = effective;
        else h.erase("paginas");
    }
    doc["badges_modo"] = houses.empty() ? Json("todos") : houses[0]["badges_modo"];
    doc["descripcion_modo"] = houses.empty() ? Json("acortar") : houses[0]["descripcion_modo"];
    doc["casas"] = houses;

    const bool is_flyer = doc["tipo"] != "catalogo";  // flyer y catálogo de una casa heredan el título de la casa
    doc["titulo_efectivo"] = !doc["titulo"].is_null() ? doc["titulo"] : Json(is_flyer ? first_title : "");
    doc["descripcion_efectiva"] =
        !doc["descripcion"].is_null() ? doc["descripcion"] : Json(is_flyer ? first_description : "");

    doc["portada"] = nullptr;
    if (own_cover) {
        doc["portada"] = Json{{"origen", "subida"},
                              {"foto_id", nullptr},
                              {"url", "/media/documentos/" + std::to_string(id) + "/portada_opt.jpg"}};
    } else if (cover_photo != 0) {
        Statement st = db_.prepare("SELECT casa_id FROM foto WHERE id = ?");
        st.bind(1, cover_photo);
        if (st.step()) {
            doc["portada"] = Json{{"origen", "casa"},
                                  {"foto_id", cover_photo},
                                  {"url", "/media/fotos/" + std::to_string(st.column_int(0)) + "/" +
                                              std::to_string(cover_photo) + "_opt.jpg"}};
        }
    }
    return doc;
}

std::vector<std::int64_t> DocumentService::house_photo_ids(std::int64_t house_id) const {
    std::vector<std::int64_t> ids;
    Statement st = db_.prepare("SELECT id FROM foto WHERE casa_id = ? ORDER BY orden, id");
    st.bind(1, house_id);
    while (st.step()) ids.push_back(st.column_int(0));
    return ids;
}

// Lista de páginas guardada: [{distribucion: id|null, fotos: [id]}]. Una lista ilegible o vacía vale una página automática.
Json DocumentService::parse_pages(const std::string& raw) {
    Json pages = Json::parse(raw, nullptr, false);
    Json out = Json::array();
    if (pages.is_array()) {
        for (const Json& p : pages) {
            if (!p.is_object()) continue;
            Json fotos = p.contains("fotos") && p["fotos"].is_array() ? p["fotos"] : Json::array();
            Json dist = p.contains("distribucion") && p["distribucion"].is_string() ? p["distribucion"] : Json(nullptr);
            std::string pie = p.contains("pie") && p["pie"].is_string() ? p["pie"].get<std::string>() : std::string();
            Json badges = Json::array();  // ids de característica asignados a la página
            if (p.contains("badges") && p["badges"].is_array()) {
                for (const Json& b : p["badges"]) {
                    if (b.is_number_integer()) badges.push_back(b);
                }
            }
            out.push_back(Json{{"distribucion", dist}, {"fotos", fotos}, {"pie", pie}, {"badges", badges}});
        }
    }
    if (out.empty()) {
        out.push_back(Json{{"distribucion", nullptr}, {"fotos", Json::array()}, {"pie", ""}, {"badges", Json::array()}});
    }
    return out;
}

// Lo que saldrá de verdad en las fotos de cada página: [{tipo: "ficha"|"fotos", distribucion, fotos: [{id, url_min}]}].
// Una foto sale en una sola página: los huecos libres no toman las fotos elegidas por otras páginas ni las ya
// usadas en páginas anteriores. Con una sola página equivale a la resolución de siempre.
Json DocumentService::effective_pages(std::int64_t house_id, const Json& pages) const {
    const std::vector<std::int64_t> house_photos = house_photo_ids(house_id);
    auto chosen_of = [](const Json& page) {
        std::vector<std::int64_t> chosen;
        if (!page["distribucion"].is_string()) return chosen;  // automática: la elección se ignora
        for (const Json& v : page["fotos"]) {
            if (v.is_number_integer()) chosen.push_back(v.get<std::int64_t>());
        }
        return chosen;
    };

    Json out = Json::array();
    std::set<std::int64_t> used_before;
    for (std::size_t i = 0; i < pages.size(); ++i) {
        std::set<std::int64_t> reserved = used_before;
        for (std::size_t j = 0; j < pages.size(); ++j) {
            if (j == i) continue;
            for (std::int64_t pid : chosen_of(pages[j])) reserved.insert(pid);
        }
        std::vector<std::int64_t> available;
        for (std::int64_t pid : house_photos) {
            if (!reserved.count(pid)) available.push_back(pid);
        }
        std::optional<std::string> dist;
        if (pages[i]["distribucion"].is_string()) dist = pages[i]["distribucion"].get<std::string>();
        const ResolvedPhotoSlots r = resolve_photo_slots(dist, chosen_of(pages[i]), available, distributions_);
        Json photos = Json::array();
        for (std::int64_t pid : r.photos) {
            used_before.insert(pid);
            photos.push_back(Json{{"id", pid},
                                  {"url_min", "/media/fotos/" + std::to_string(house_id) + "/" + std::to_string(pid) + "_min.jpg"}});
        }
        out.push_back(Json{{"tipo", i == 0 ? "ficha" : "fotos"}, {"distribucion", r.distribution}, {"fotos", photos},
                            {"pie", pages[i].value("pie", "")},
                           {"badges", i == 0 || !pages[i].contains("badges") ? Json::array() : pages[i]["badges"]}});
    }
    return out;
}

// Reparto automático: trozos de hasta 4 fotos en el orden de la casa, cada uno con su distribución automática.
// Sin fotos, una página con el hueco único y vacío.
Json DocumentService::automatic_pages(std::int64_t house_id) const {
    const std::vector<std::int64_t> photos = house_photo_ids(house_id);
    Json pages = Json::array();
    constexpr std::size_t kPerPage = 4;
    for (std::size_t at = 0; at < photos.size(); at += kPerPage) {
        const std::size_t n = std::min(kPerPage, photos.size() - at);
        const PhotoDistribution& d = distributions_.automatic(n);
        Json ids = Json::array();
        for (std::size_t k = 0; k < n && k < static_cast<std::size_t>(d.slots); ++k) ids.push_back(photos[at + k]);
        pages.push_back(Json{{"distribucion", d.id}, {"fotos", ids}});
    }
    if (pages.empty()) pages.push_back(Json{{"distribucion", distributions_.automatic(0).id}, {"fotos", Json::array()}});
    return pages;
}

void DocumentService::store_pages(std::int64_t doc_id, std::int64_t house_id, const Json& pages) {
    Statement up = db_.prepare("UPDATE documento_casa SET paginas = ? WHERE documento_id = ? AND casa_id = ?");
    up.bind(1, pages.dump()).bind(2, doc_id).bind(3, house_id);
    up.step();
    Statement touch = db_.prepare(std::string("UPDATE documento SET actualizado = ") + kNow + " WHERE id = ?");
    touch.bind(1, doc_id);
    touch.step();
}

// Páginas del catálogo de una casa: {automatica: true} o {paginas: [{distribucion, fotos: [id]}]}.
Json DocumentService::set_pages(std::int64_t id, const Json& payload) {
    if (type_of(id) != "catalogo_casa") {
        throw ValidationFailed({{"paginas", "Solo el catálogo de una casa tiene páginas"}});
    }
    if (!payload.is_object()) throw ValidationFailed({{"", "Se esperaba un objeto JSON"}});
    std::int64_t house_id = 0;
    {
        Statement st = db_.prepare("SELECT casa_id FROM documento_casa WHERE documento_id = ?");
        st.bind(1, id);
        if (!st.step()) throw NotFoundError("El documento no tiene casa");
        house_id = st.column_int(0);
    }

    Json pages = Json::array();
    if (payload.contains("automatica") && payload["automatica"] == true) {
        pages = automatic_pages(house_id);
        // el reparto es nuevo, pero los pies ya escritos se conservan por número de página
        const Json old_pages = get(id)["casas"][0]["paginas"];
        for (std::size_t i = 0; i < pages.size() && i < old_pages.size(); ++i) {
            pages[i]["pie"] = old_pages[i].value("pie", "");
            if (i > 0 && old_pages[i].contains("badges")) pages[i]["badges"] = old_pages[i]["badges"];
        }
    } else {
        if (!payload.contains("paginas") || !payload["paginas"].is_array() || payload["paginas"].empty()) {
            throw ValidationFailed({{"paginas", "Hace falta al menos una página"}});
        }
        if (payload["paginas"].size() > static_cast<std::size_t>(kMaxPagesPerDocument)) {
            throw ValidationFailed(
                {{"paginas", "Un documento admite como máximo " + std::to_string(kMaxPagesPerDocument) + " páginas"}});
        }
        const std::vector<std::int64_t> own = house_photo_ids(house_id);
        std::map<std::int64_t, std::size_t> seen;  // foto -> número de página donde ya está
        std::map<std::int64_t, std::size_t> seen_badges;  // badge (id de característica) -> página donde ya está
        std::size_t number = 0;
        for (const Json& page : payload["paginas"]) {
            ++number;
            const std::string where = "Página " + std::to_string(number) + ": ";
            if (!page.is_object() || !page.contains("distribucion") || !page["distribucion"].is_string() ||
                !distributions_.find(page["distribucion"].get<std::string>())) {
                throw ValidationFailed({{"paginas", where + "distribución desconocida"}});
            }
            const PhotoDistribution dist = *distributions_.find(page["distribucion"].get<std::string>());
            const Json empty = Json::array();
            const Json& photos = page.contains("fotos") ? page["fotos"] : empty;
            if (!photos.is_array()) throw ValidationFailed({{"paginas", where + "las fotos deben ser una lista de ids"}});
            if (photos.size() > static_cast<std::size_t>(dist.slots)) {
                throw ValidationFailed({{"paginas", where + "hay más fotos que huecos en la distribución"}});
            }
            Json ids = Json::array();
            for (const Json& v : photos) {
                if (!v.is_number_integer()) throw ValidationFailed({{"paginas", where + "cada foto debe ser un id entero"}});
                const std::int64_t pid = v.get<std::int64_t>();
                if (std::find(own.begin(), own.end(), pid) == own.end()) {
                    throw ValidationFailed({{"paginas", where + "la foto " + std::to_string(pid) + " no pertenece a la casa"}});
                }
                const auto dup = seen.find(pid);
                if (dup != seen.end()) {
                    throw ValidationFailed({{"paginas", where + "la foto " + std::to_string(pid) + " ya está en la página " +
                                                            std::to_string(dup->second)}});
                }
                seen[pid] = number;
                ids.push_back(pid);
            }
            std::string pie;
            if (page.contains("pie") && !page["pie"].is_null()) {
                if (!page["pie"].is_string()) throw ValidationFailed({{"paginas", where + "el pie debe ser texto"}});
                pie = page["pie"].get<std::string>();
                const auto b = pie.find_first_not_of(" \t\r\n");
                const auto e = pie.find_last_not_of(" \t\r\n");
                pie = b == std::string::npos ? std::string() : pie.substr(b, e - b + 1);
                if (pie.size() > 200) throw ValidationFailed({{"paginas", where + "el pie admite como máximo 200 caracteres"}});
            }
            // badges de la página: un badge solo puede estar en una página; la primera (la ficha) no los guarda,
            // ahí salen los que no están asignados a ninguna otra
            Json badge_ids = Json::array();
            if (page.contains("badges") && !page["badges"].is_null()) {
                if (!page["badges"].is_array()) {
                    throw ValidationFailed({{"paginas", where + "los badges deben ser una lista de ids"}});
                }
                for (const Json& v : page["badges"]) {
                    if (!v.is_number_integer()) throw ValidationFailed({{"paginas", where + "cada badge debe ser un id entero"}});
                    const std::int64_t bid = v.get<std::int64_t>();
                    const auto dup = seen_badges.find(bid);
                    if (dup != seen_badges.end()) {
                        throw ValidationFailed({{"paginas", where + "el badge " + std::to_string(bid) + " ya está en la página " +
                                                                std::to_string(dup->second)}});
                    }
                    seen_badges[bid] = number;
                    if (number > 1) badge_ids.push_back(bid);
                }
            }
            pages.push_back(Json{{"distribucion", dist.id}, {"fotos", ids}, {"pie", pie}, {"badges", badge_ids}});
        }
    }

    Transaction tx(db_);
    store_pages(id, house_id, pages);
    tx.commit();
    return get(id);
}

// Modo de badges: flyer y catálogo de varias casas, todos|recortar; catálogo de una casa, todos|repartir.
Json DocumentService::set_badges_mode(std::int64_t id, const Json& payload) {
    const std::string type = type_of(id);
    if (!payload.is_object()) throw ValidationFailed({{"", "Se esperaba un objeto JSON"}});
    if (!payload.contains("modo") || !payload["modo"].is_string()) {
        throw ValidationFailed({{"modo", "Falta el modo de badges"}});
    }
    const std::string mode = payload["modo"].get<std::string>();
    const std::string other = type == "catalogo_casa" ? "repartir" : "recortar";
    if (mode != "todos" && mode != other) {
        throw ValidationFailed({{"modo", "Modo de badges no válido para este documento: " + mode}});
    }
    Transaction tx(db_);
    Statement up = db_.prepare("UPDATE documento_casa SET badges_modo = ? WHERE documento_id = ?");
    up.bind(1, mode).bind(2, id);
    up.step();
    Statement touch = db_.prepare(std::string("UPDATE documento SET actualizado = ") + kNow + " WHERE id = ?");
    touch.bind(1, id);
    touch.step();
    tx.commit();
    return get(id);
}

Json DocumentService::set_description_mode(std::int64_t id, const Json& payload) {
    type_of(id);
    if (!payload.is_object()) throw ValidationFailed({{"", "Se esperaba un objeto JSON"}});
    if (!payload.contains("modo") || !payload["modo"].is_string()) {
        throw ValidationFailed({{"modo", "Falta el modo de descripción"}});
    }
    const std::string mode = payload["modo"].get<std::string>();
    if (mode != "acortar" && mode != "achicar-foto" && mode != "avisar") {
        throw ValidationFailed({{"modo", "Modo de descripción no válido: " + mode}});
    }
    Transaction tx(db_);
    Statement up = db_.prepare("UPDATE documento_casa SET descripcion_modo = ? WHERE documento_id = ?");
    up.bind(1, mode).bind(2, id);
    up.step();
    Statement touch = db_.prepare(std::string("UPDATE documento SET actualizado = ") + kNow + " WHERE id = ?");
    touch.bind(1, id);
    touch.step();
    tx.commit();
    return get(id);
}

Json DocumentService::set_house_photos(std::int64_t id, std::int64_t house_id, const Json& payload) {
    if (type_of(id) == "catalogo_casa") {
        throw ValidationFailed({{"fotos", "En el catálogo de una casa las fotos se eligen por página"}});
    }
    {
        Statement st = db_.prepare("SELECT 1 FROM documento_casa WHERE documento_id = ? AND casa_id = ?");
        st.bind(1, id).bind(2, house_id);
        if (!st.step()) {
            type_of(id);  // NotFoundError si es el documento el que no existe
            throw NotFoundError("La casa no pertenece al documento");
        }
    }
    if (!payload.is_object()) throw ValidationFailed({{"", "Se esperaba un objeto JSON"}});

    std::optional<std::string> dist;
    Json ids = Json::array();
    const Json& d = payload.contains("distribucion") ? payload["distribucion"] : Json(nullptr);
    if (!d.is_null()) {
        if (!d.is_string() || !distributions_.find(d.get<std::string>())) {
            throw ValidationFailed({{"distribucion", "Distribución desconocida"}});
        }
        dist = d.get<std::string>();
        const Json empty = Json::array();
        const Json& photos = payload.contains("fotos") ? payload["fotos"] : empty;
        if (!photos.is_array()) throw ValidationFailed({{"fotos", "Debe ser una lista de ids de foto"}});
        if (photos.size() > static_cast<std::size_t>(distributions_.find(*dist)->slots)) {
            throw ValidationFailed({{"fotos", "Hay más fotos que huecos en la distribución elegida"}});
        }
        const std::vector<std::int64_t> own = house_photo_ids(house_id);
        std::set<std::int64_t> seen;
        for (const Json& v : photos) {
            if (!v.is_number_integer()) throw ValidationFailed({{"fotos", "Cada foto debe ser un id entero"}});
            const std::int64_t pid = v.get<std::int64_t>();
            if (std::find(own.begin(), own.end(), pid) == own.end()) {
                throw ValidationFailed({{"fotos", "La foto " + std::to_string(pid) + " no pertenece a la casa"}});
            }
            if (!seen.insert(pid).second) throw ValidationFailed({{"fotos", "Una foto no puede ocupar dos huecos"}});
            ids.push_back(pid);
        }
    }

    Transaction tx(db_);
    store_pages(id, house_id, Json::array({Json{{"distribucion", dist ? Json(*dist) : Json(nullptr)}, {"fotos", ids}}}));
    tx.commit();
    return get(id);
}

Json DocumentService::list() const {
    Json out = Json::array();
    Statement st = db_.prepare(
        "SELECT d.id, d.tipo, COALESCE(d.titulo, (SELECT c.titulo FROM documento_casa dc JOIN casa c ON c.id = dc.casa_id "
        "WHERE dc.documento_id = d.id ORDER BY dc.orden LIMIT 1), ''), "
        "(SELECT COUNT(*) FROM documento_casa WHERE documento_id = d.id), d.actualizado "
        "FROM documento d ORDER BY d.actualizado DESC, d.id DESC");
    while (st.step()) {
        out.push_back(Json{{"id", st.column_int(0)},
                           {"tipo", st.column_text(1)},
                           {"titulo", st.column_text(2)},
                           {"casas", st.column_int(3)},
                           {"actualizado", st.column_text(4)}});
    }
    return out;
}

Json DocumentService::for_house(std::int64_t house_id) const {
    Json out = Json::array();
    Statement st = db_.prepare(
        "SELECT d.id, d.tipo, COALESCE(d.titulo, (SELECT c.titulo FROM casa c WHERE c.id = ?), '') FROM documento d "
        "JOIN documento_casa dc ON dc.documento_id = d.id WHERE dc.casa_id = ? ORDER BY d.actualizado DESC, d.id DESC");
    st.bind(1, house_id).bind(2, house_id);
    while (st.step()) {
        const std::string type = st.column_text(1);
        out.push_back(Json{{"id", st.column_int(0)},
                           {"tipo", type},
                           {"titulo", st.column_text(2)},
                           {"efecto", type == "catalogo" ? "se_quita" : "se_elimina"}});
    }
    return out;
}

Json DocumentService::set_cover_upload(std::int64_t id, const std::uint8_t* data, std::size_t size) {
    if (type_of(id) == "flyer") throw ValidationFailed({{"portada", "Solo los catálogos tienen portada"}});

    // decodificar y redimensionar es lo pesado: se hace sin tener la base bloqueada
    const ProcessedPhoto processed = process_photo(data, size);

    std::error_code ec;
    fs::create_directories(paths_.tmp_dir, ec);
    TmpDirGuard tmp{paths_.tmp_dir / ("portada-" + random_name())};
    fs::create_directories(tmp.dir, ec);
    if (ec) throw std::runtime_error("No se pudo crear la carpeta temporal: " + to_utf8(tmp.dir));
    write_file(tmp.dir / ("orig." + processed.original_ext), data, size);
    write_file(tmp.dir / "opt.jpg", processed.opt_jpeg.data(), processed.opt_jpeg.size());
    write_file(tmp.dir / "min.jpg", processed.min_jpeg.data(), processed.min_jpeg.size());

    Transaction tx(db_);
    type_of(id);  // sigue existiendo
    const fs::path dest = doc_dir(id);
    fs::create_directories(dest, ec);
    if (ec) throw std::runtime_error("No se pudo crear la carpeta del documento: " + to_utf8(dest));
    // una portada anterior de otro formato no debe quedar huérfana
    for (const char* old : {"portada_orig.jpg", "portada_orig.png"}) fs::remove(dest / old, ec);
    fs::rename(tmp.dir / ("orig." + processed.original_ext), dest / ("portada_orig." + processed.original_ext));
    fs::rename(tmp.dir / "opt.jpg", dest / "portada_opt.jpg");
    fs::rename(tmp.dir / "min.jpg", dest / "portada_min.jpg");
    {
        Statement up = db_.prepare(
            std::string("UPDATE documento SET portada_propia = 1, portada_foto_id = NULL, actualizado = ") + kNow +
            " WHERE id = ?");
        up.bind(1, id);
        up.step();
    }
    tx.commit();
    return get(id);
}

Json DocumentService::set_cover_photo(std::int64_t id, const Json& payload) {
    if (type_of(id) == "flyer") throw ValidationFailed({{"portada", "Solo los catálogos tienen portada"}});
    if (!payload.is_object() || !payload.contains("foto_id") ||
        !(payload["foto_id"].is_null() || payload["foto_id"].is_number_integer())) {
        throw ValidationFailed({{"foto_id", "Indique el id de una foto, o null para quitar la portada"}});
    }

    Transaction tx(db_);
    if (payload["foto_id"].is_null()) {
        Statement up = db_.prepare(
            std::string("UPDATE documento SET portada_propia = 0, portada_foto_id = NULL, actualizado = ") + kNow +
            " WHERE id = ?");
        up.bind(1, id);
        up.step();
    } else {
        const std::int64_t photo = payload["foto_id"].get<std::int64_t>();
        {
            Statement chk = db_.prepare(
                "SELECT 1 FROM foto f JOIN documento_casa dc ON dc.casa_id = f.casa_id "
                "WHERE f.id = ? AND dc.documento_id = ?");
            chk.bind(1, photo).bind(2, id);
            if (!chk.step()) throw ValidationFailed({{"foto_id", "La foto no pertenece a una casa del catálogo"}});
        }
        Statement up = db_.prepare(
            std::string("UPDATE documento SET portada_propia = 0, portada_foto_id = ?, actualizado = ") + kNow +
            " WHERE id = ?");
        up.bind(1, photo).bind(2, id);
        up.step();
    }
    tx.commit();
    // la portada subida ya no se usa
    remove_cover_files(id);
    return get(id);
}

fs::path DocumentService::cover_file(std::int64_t id) const {
    Statement st = db_.prepare("SELECT portada_propia FROM documento WHERE id = ?");
    st.bind(1, id);
    if (!st.step() || st.column_int(0) == 0) return {};
    const fs::path p = doc_dir(id) / "portada_opt.jpg";
    std::error_code ec;
    return fs::is_regular_file(p, ec) ? p : fs::path{};
}

void DocumentService::cleanup_tmp(int max_age_hours) {
    std::error_code ec;
    if (!fs::is_directory(paths_.tmp_dir, ec)) return;
    const auto limit = fs::file_time_type::clock::now() - std::chrono::hours(max_age_hours);
    for (const auto& e : fs::directory_iterator(paths_.tmp_dir, ec)) {
        const std::string name = to_utf8(e.path().filename());
        if (!e.is_directory() || name.rfind("portada-", 0) != 0) continue;
        std::error_code e2;
        if (e.last_write_time(e2) < limit) fs::remove_all(e.path(), e2);
    }
}

}  // namespace wcatalog
