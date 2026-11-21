#include "documents/document_context.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "documents/document_text.hpp"
#include "settings/theme.hpp"

namespace fs = std::filesystem;

namespace wcatalog {

namespace {

std::string now_text() {
    std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
    localtime_s(&tm, &t);
    std::ostringstream os;
    os << std::put_time(&tm, "%Y-%m-%d %H:%M");
    return os.str();
}

// Coordenada con hasta `decimals` decimales, sin ceros sobrantes.
std::string coord_text(double v, int decimals) {
    char buf[40];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, v);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (s.back() == '0') s.pop_back();
        if (s.back() == '.') s.pop_back();
    }
    return s;
}

std::string capitalized(const std::string& s) {
    if (s.empty()) return s;
    std::string out = s;
    out[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(out[0])));
    return out;
}

void add_datum(Json& list, Json icon_svg, const char* label, const std::string& value) {
    list.push_back(Json{{"etiqueta", label}, {"valor", value}, {"icono_svg", std::move(icon_svg)}});
}

Json optional_count(const Json& v) { return v.is_number() ? Json(std::to_string(v.get<std::int64_t>())) : Json(nullptr); }

Json location_context(const Json& house) {
    std::vector<std::string> parts;
    for (const char* key : {"direccion", "barrio", "municipio", "provincia"}) {
        const std::string v = house[key].get<std::string>();
        if (!v.empty()) parts.push_back(v);
    }
    std::string text;
    for (std::size_t i = 0; i < parts.size(); ++i) text += (i ? ", " : "") + parts[i];

    Json loc = {{"texto", text.empty() ? Json(nullptr) : Json(text)},
                {"coordenadas_texto", nullptr},
                {"mapa_url", nullptr}};
    if (house["lat"].is_number() && house["lon"].is_number()) {
        const std::string lat = coord_text(house["lat"].get<double>(), 6);
        const std::string lon = coord_text(house["lon"].get<double>(), 6);
        loc["coordenadas_texto"] = coord_text(house["lat"].get<double>(), 5) + ", " + coord_text(house["lon"].get<double>(), 5);
        loc["mapa_url"] = "https://www.google.com/maps?q=" + lat + "," + lon;
    }
    return loc;
}

std::string origin_dir(const std::string& origin) { return origin == "incluida" ? "incluidas" : "importadas"; }

}  // namespace

DocumentContextBuilder::DocumentContextBuilder(DocumentService& documents, HouseService& houses,
                                               const SettingsService& settings, const FontLibrary& fonts,
                                               const IconLibrary& icons, fs::path photos_dir)
    : documents_(documents),
      houses_(houses),
      settings_(settings),
      fonts_(fonts),
      icons_(icons),
      photos_dir_(std::move(photos_dir)) {}

Json DocumentContextBuilder::icon(const std::string& name) const {
    std::string svg = icons_.svg(name);
    return svg.empty() ? Json(nullptr) : Json(std::move(svg));
}

DocumentSnapshot DocumentContextBuilder::snapshot(std::int64_t document_id, RenderMode mode) const {
    const Json doc = documents_.get(document_id);
    const bool is_flyer = doc["tipo"] == "flyer";
    const bool is_single_house_catalog = doc["tipo"] == "catalogo_casa";
    // el flyer y el catálogo de una casa pueden tener título y descripción propios
    const bool own_text = doc["tipo"] != "catalogo";
    const bool exporting = mode == RenderMode::Export;
    if (exporting && doc["casas"].empty()) {
        throw ValidationFailed({{"casas", "El catálogo no tiene casas; agregue al menos una para exportarlo"}});
    }

    DocumentSnapshot snap;
    std::vector<Json> full_houses;  // para ubicar la foto de portada
    Json houses = Json::array();  // una entrada por página de casa (un catálogo de una casa repite la casa)
    int house_count = 0;
    const std::string currency_default = settings_.value("general.moneda");

    for (const Json& ref : doc["casas"]) {
        const Json house = houses_.get(ref["casa_id"].get<std::int64_t>());
        full_houses.push_back(house);

        Json c;
        c["id"] = house["id"];
        c["pagina"] = ++house_count;  // en el catálogo, tras la portada: "n / total"
        c["tipo_pagina"] = "ficha";
        // el flyer puede tener título y descripción propios; en un catálogo valen los de la casa
        c["titulo"] = own_text ? doc["titulo_efectivo"] : house["titulo"];
        c["descripcion"] = own_text ? doc["descripcion_efectiva"] : house["descripcion"];
        c["descripcion_corta"] = own_text ? Json(make_short_description(doc["descripcion_efectiva"].get<std::string>()))
                                          : ref["descripcion_corta_efectiva"];

        c["operacion_texto"] = house["operacion"] == "venta"      ? Json("En venta")
                               : house["operacion"] == "alquiler" ? Json("En alquiler")
                                                                  : Json(nullptr);
        c["estado_texto"] = house["estado"] == "disponible" ? Json(nullptr) : Json(capitalized(house["estado"].get<std::string>()));

        // precio: "ocultar" nunca muestra precio (haya o no importe); si no, importe con moneda o "Consultar"
        if (house["sin_precio"] == "ocultar") {
            c["precio_texto"] = nullptr;
        } else if (house["precio"].is_number()) {
            const std::string cur = house["moneda"].is_string() ? house["moneda"].get<std::string>() : currency_default;
            c["precio_texto"] = format_price(std::llround(house["precio"].get<double>() * 100.0), cur);
        } else if (house["sin_precio"] == "consultar") {
            c["precio_texto"] = "Consultar";
        } else {
            c["precio_texto"] = nullptr;
        }

        Json data = Json::array();
        auto count_text = [&](const char* key) { return std::to_string(house[key].get<std::int64_t>()); };
        if (house["cuartos"].is_number()) add_datum(data, icon("bed-double"), "Cuartos", count_text("cuartos"));
        if (house["banos"].is_number()) add_datum(data, icon("bath"), "Baños", count_text("banos"));
        if (house["comedores_independientes"].is_number()) {
            add_datum(data, icon("utensils"), "Comedores", count_text("comedores_independientes"));
        }
        if (house["niveles"].is_number()) add_datum(data, icon("layers"), "Niveles", count_text("niveles"));
        if (house["area_construida_m2"].is_number()) {
            add_datum(data, icon("ruler"), "Área construida",
                      format_number(house["area_construida_m2"].get<double>()) + " m²");
        }
        if (house["area_terreno_m2"].is_number()) {
            add_datum(data, icon("land-plot"), "Terreno", format_number(house["area_terreno_m2"].get<double>()) + " m²");
        }
        c["datos"] = data;
        c["cuartos"] = optional_count(house["cuartos"]);
        c["banos"] = optional_count(house["banos"]);
        c["ubicacion"] = location_context(house);
        c["ubicacion"]["icono_svg"] = icon("map-pin");

        Json badges = Json::array();
        for (const Json& b : house["badges"]) {
            const std::string icon_name = b["icono"].is_string() ? b["icono"].get<std::string>() : "";
            badges.push_back(Json{{"caracteristica_id", b["caracteristica_id"]},
                                  {"texto", b["texto"]},
                                  {"rol", b["rol"]},
                                  {"icono", b["icono"]},
                                  {"icono_svg", icon(icon_name)}});
        }
        c["badges"] = badges;
        c["badges_total"] = badges.size();
        c["badges_restantes"] = 0;
        c["badges_modo"] = ref["badges_modo"];
        c["descripcion_modo"] = ref["descripcion_modo"];
        c["pie_texto"] = "";

        // solo las fotos de los huecos (ya resueltas por el servicio): ni se muestran ni se copian las demás
        auto page_photos = [&](const Json& effective) {
            Json photos = Json::array();
            for (const Json& slot : effective["fotos"]) {
                const auto found = std::find_if(house["fotos"].begin(), house["fotos"].end(),
                                                [&](const Json& f) { return f["id"] == slot["id"]; });
                if (found == house["fotos"].end()) continue;
                const Json& p = *found;
                const std::int64_t pid = p["id"].get<std::int64_t>();
                std::string src = p["url_opt"].get<std::string>();
                if (exporting) {
                    src = "assets/fotos/" + std::to_string(pid) + ".jpg";
                    snap.assets.push_back({photos_dir_ / std::to_string(house["id"].get<std::int64_t>()) /
                                               (std::to_string(pid) + "_opt.jpg"),
                                           "fotos/" + std::to_string(pid) + ".jpg"});
                }
                photos.push_back(Json{{"src", src}, {"ancho", p["ancho"]}, {"alto", p["alto"]}, {"pie", p["pie"].get<std::string>().empty() ? Json(nullptr) : p["pie"]}});
            }
            return photos;
        };
        auto set_photos = [&](Json& entry, const Json& effective) {
            Json photos = page_photos(effective);
            entry["distribucion"] = effective["distribucion"];
            entry["foto_principal"] = photos.empty() ? Json(nullptr) : photos[0];
            entry["fotos"] = std::move(photos);
        };

        if (!is_single_house_catalog) {
            set_photos(c, ref["fotos_efectivas"]);
            houses.push_back(std::move(c));
            continue;
        }
        // catálogo de una casa: una entrada por página, la primera con la ficha y las demás solo con fotos
        const Json& pages = ref["paginas_efectivas"];
        for (std::size_t i = 0; i < pages.size(); ++i) {
            Json entry = c;
            entry["pagina"] = static_cast<int>(i) + 1;  // la portada no cuenta
            entry["pagina_texto"] = std::to_string(i + 1) + " de " + std::to_string(pages.size());
            entry["tipo_pagina"] = i == 0 ? "ficha" : "fotos";
            const std::string footer = pages[i].value("pie", "");
            entry["pie_texto"] = i == 0 ? std::string() : footer;
            // Con "repartir" cada página de fotos muestra los badges que se le asignaron y la ficha, los demás;
            // si no, la ficha los muestra todos y las páginas de fotos ninguno. Un badge sale en una sola página.
            Json page_badges = Json::array();
            for (const Json& b : c["badges"]) {
                bool assigned_here = false, assigned_elsewhere = false;
                for (std::size_t k = 1; k < pages.size(); ++k) {
                    if (!pages[k].contains("badges")) continue;
                    for (const Json& id : pages[k]["badges"]) {
                        if (id == b["caracteristica_id"]) (k == i ? assigned_here : assigned_elsewhere) = true;
                    }
                }
                const bool share = ref["badges_modo"] == "repartir";
                if (i == 0 ? !(share && (assigned_here || assigned_elsewhere)) : (share && assigned_here)) {
                    page_badges.push_back(b);
                }
            }
            entry["badges"] = page_badges;
            entry["badges_total"] = page_badges.size();
            set_photos(entry, pages[i]);
            houses.push_back(std::move(entry));
        }
    }

    // portada del catálogo
    Json cover = nullptr;
    if (!doc["portada"].is_null()) {
        const Json& pc = doc["portada"];
        cover = Json{{"origen", pc["origen"]}, {"src", pc["url"]}};
        if (exporting) {
            fs::path from;
            if (pc["origen"] == "subida") {
                from = documents_.cover_file(document_id);
            } else {
                for (const Json& h : full_houses) {
                    for (const Json& p : h["fotos"]) {
                        if (p["id"] == pc["foto_id"]) {
                            from = photos_dir_ / std::to_string(h["id"].get<std::int64_t>()) /
                                   (std::to_string(p["id"].get<std::int64_t>()) + "_opt.jpg");
                        }
                    }
                }
            }
            if (from.empty()) {
                cover = nullptr;
            } else {
                cover["src"] = "assets/fotos/portada.jpg";
                snap.assets.push_back({from, "fotos/portada.jpg"});
            }
        }
    }

    // contacto: solo si hay algún dato. Cada elemento lleva el icono de su tipo y solo el valor, sin prefijo.
    const std::string contact_name = settings_.value("contacto.nombre");
    Json contact_items = Json::array();
    const std::pair<const char*, const char*> contact_types[] = {{"telefono", "phone"}, {"whatsapp", "message-circle"},
                                                                 {"email", "mail"},     {"web", "globe"},
                                                                 {"instagram", "at-sign"}, {"facebook", "thumbs-up"}};
    for (const auto& [type, icon_name] : contact_types) {
        const std::string value = settings_.value(std::string("contacto.") + type);
        if (!value.empty()) contact_items.push_back(Json{{"tipo", type}, {"texto", value}, {"icono_svg", icon(icon_name)}});
    }
    const bool has_contact = !contact_name.empty() || !contact_items.empty();
    const Json contact = {{"nombre", contact_name.empty() ? Json(nullptr) : Json(contact_name)}, {"items", contact_items}};

    // logo: solo si hay uno guardado; en la exportación se copia junto al HTML
    Json logo = nullptr;
    if (logo_) {
        const Json st = logo_->state();
        if (st.value("existe", false)) {
            logo = Json{{"ancho", st["ancho"]}, {"alto", st["alto"]}};
            if (exporting) {
                logo["src"] = "assets/logo.png";
                snap.assets.push_back({logo_->file(), "logo.png"});
            } else {
                logo["src"] = "/media/logo?v=" + st["version"].get<std::string>();
            }
        }
    }

    // tema: en la exportación las fuentes van junto al HTML
    std::string theme_css;
    if (exporting) {
        theme_css = build_theme_css(settings_, fonts_, "assets/fuentes/", false);
        for (const FontVariant& v : theme_font_variants(settings_, fonts_)) {
            const fs::path from = fonts_.file_path(origin_dir(v.origin), v.file);
            if (!from.empty()) snap.assets.push_back({from, "fuentes/" + v.file});
        }
    } else {
        theme_css = build_theme_css(settings_, fonts_, "/media/fuentes/", true);
    }

    snap.context = Json{{"documento", Json{{"id", doc["id"]},
                                            {"tipo", doc["tipo"]},
                                            {"es_flyer", is_flyer},
                                            {"es_catalogo", doc["tipo"] == "catalogo"},
                                            {"es_catalogo_casa", is_single_house_catalog},
                                            {"con_portada", doc["tipo"] == "catalogo" || (is_single_house_catalog && !cover.is_null())},
                                            {"casas_texto", house_count == 1 ? "1 propiedad" : std::to_string(house_count) + " propiedades"},
                                            {"total_casas", house_count},
                                            {"total_paginas", houses.size()},
                                            {"titulo", doc["titulo_efectivo"]},
                                            {"descripcion", doc["descripcion_efectiva"].get<std::string>().empty()
                                                                ? Json(nullptr)
                                                                : doc["descripcion_efectiva"]}}},
                        {"casas", houses},
                        {"portada", cover},
                        {"tema_css", theme_css},
                        {"contacto", has_contact ? contact : Json(nullptr)},
                        {"logo", logo},
                        {"formato", nullptr},
                        {"modo", exporting ? "export" : "preview"},
                        {"generado_en", now_text()}};
    return snap;
}

Json DocumentContextBuilder::for_format(const Json& snapshot_context, const DocFormat& format) {
    Json ctx = snapshot_context;
    ctx["formato"] = Json{{"id", format.id},
                          {"nombre", format.name},
                          {"ancho", format.width},
                          {"alto", format.height},
                          {"max_badges", format.max_badges},
                          {"lineas_descripcion", format.description_lines}};
    for (Json& house : ctx["casas"]) {
        // el tope del formato solo vale en el modo "recortar"; en los demás se ven todos los badges
        if (house.value("badges_modo", "todos") != "recortar") {
            house["badges_restantes"] = 0;
            continue;
        }
        Json& badges = house["badges"];
        const std::size_t total = badges.size();
        const std::size_t keep = static_cast<std::size_t>(std::max(0, format.max_badges));
        if (total > keep) {
            badges.erase(badges.begin() + static_cast<std::ptrdiff_t>(keep), badges.end());
            house["badges_restantes"] = static_cast<int>(total - keep);
        } else {
            house["badges_restantes"] = 0;
        }
    }
    return ctx;
}

}  // namespace wcatalog
