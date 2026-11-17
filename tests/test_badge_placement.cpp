#include "doctest.h"

#include "document_env.hpp"
#include "documents/document_renderer.hpp"

using namespace wcatalog;
using namespace wcdoc;

namespace {

// Casa con n badges ("Extra 0"...), devuelve la casa y los ids de sus características en orden.
struct BadgeHouse {
    std::int64_t house = 0;
    std::vector<std::int64_t> features;
};

BadgeHouse badge_house(DocEnv& e, int n, int photos = 0) {
    Json values = Json::array();
    BadgeHouse out;
    for (int i = 0; i < n; ++i) {
        Feature f = e.features->create(Json{{"etiqueta", "Extra " + std::to_string(i)},
                                            {"categoria", "otra"},
                                            {"tipo", "bool"},
                                            {"badge", Json{{"visible", true}, {"rol", "secundario"}}}});
        values.push_back(Json{{"caracteristica_id", f.id}, {"valor", true}});
        out.features.push_back(f.id);
    }
    out.house = e.houses->create(Json{{"titulo", "Casa"}, {"caracteristicas", values}})["id"].get<std::int64_t>();
    for (int i = 0; i < photos; ++i) e.photo(out.house);
    return out;
}

std::int64_t single_doc(DocEnv& e, std::int64_t house) {
    return e.documents->create(Json{{"tipo", "catalogo_casa"}, {"casa_id", house}})["id"].get<std::int64_t>();
}

std::int64_t flyer(DocEnv& e, std::int64_t house) {
    return e.documents->create(Json{{"tipo", "flyer"}, {"casa_id", house}})["id"].get<std::int64_t>();
}

Json mode(const char* m) { return Json{{"modo", m}}; }

// Páginas actuales del documento con los badges de la página `n` (1 = ficha) sustituidos.
Json with_badges(DocEnv& e, std::int64_t doc, std::size_t n, std::initializer_list<std::int64_t> ids) {
    Json pages = e.documents->get(doc)["casas"][0]["paginas"];
    Json list = Json::array();
    for (auto v : ids) list.push_back(v);
    pages[n - 1]["badges"] = list;
    return Json{{"paginas", pages}};
}

Json snapshot(DocEnv& e, std::int64_t doc, const char* format = "instagram-4x5") {
    DocumentSnapshot snap = e.builder->snapshot(doc, RenderMode::Preview);
    return DocumentContextBuilder::for_format(snap.context, *e.formats.find(format));
}

std::vector<std::string> badge_texts(const Json& entry) {
    std::vector<std::string> out;
    for (const Json& b : entry["badges"]) out.push_back(b["texto"].get<std::string>());
    return out;
}

std::string render_html(DocEnv& e, std::int64_t doc, const char* format = "instagram-4x5") {
    DocumentRenderer renderer(e.engine);
    return renderer.render(snapshot(e, doc, format));
}

std::vector<std::string> pages_of(const std::string& html) {
    std::vector<std::string> pages;
    const std::string mark = "<section class=\"pagina ";
    for (std::size_t pos = html.find(mark); pos != std::string::npos;) {
        const std::size_t next = html.find(mark, pos + mark.size());
        pages.push_back(html.substr(pos, next == std::string::npos ? std::string::npos : next - pos));
        pos = next;
    }
    return pages;
}

bool has(const std::string& html, const std::string& needle) { return html.find(needle) != std::string::npos; }

}  // namespace

TEST_CASE("badges: el modo por defecto es 'todos' y solo admite el modo propio del tipo de documento") {
    DocEnv e("wc_badges_mode");
    const auto bh = badge_house(e, 2);
    const auto fid = flyer(e, bh.house);
    CHECK(e.documents->get(fid)["badges_modo"] == "todos");

    CHECK(e.documents->set_badges_mode(fid, mode("recortar"))["badges_modo"] == "recortar");
    CHECK(e.documents->get(fid)["casas"][0]["badges_modo"] == "recortar");
    CHECK(e.documents->set_badges_mode(fid, mode("todos"))["badges_modo"] == "todos");
    CHECK_THROWS_AS(e.documents->set_badges_mode(fid, mode("repartir")), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_badges_mode(fid, mode("otro")), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_badges_mode(fid, Json::object()), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_badges_mode(fid, Json::array()), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_badges_mode(9999, mode("todos")), NotFoundError);

    const auto sid = single_doc(e, bh.house);
    CHECK(e.documents->get(sid)["badges_modo"] == "todos");
    CHECK(e.documents->set_badges_mode(sid, mode("repartir"))["badges_modo"] == "repartir");
    CHECK_THROWS_AS(e.documents->set_badges_mode(sid, mode("recortar")), ValidationFailed);

    // el modo se aplica a todas las casas de un catálogo de varias casas
    const auto other = badge_house(e, 1);
    const Json cat = e.catalog("Cat", {bh.house, other.house});
    const auto cid = cat["id"].get<std::int64_t>();
    const Json doc = e.documents->set_badges_mode(cid, mode("recortar"));
    CHECK(doc["casas"][0]["badges_modo"] == "recortar");
    CHECK(doc["casas"][1]["badges_modo"] == "recortar");
}

TEST_CASE("badges: set_pages guarda los badges por pagina, rechaza repetidos y la ficha no los guarda") {
    DocEnv e("wc_badges_pages");
    const auto bh = badge_house(e, 4, 9);  // 9 fotos: tres páginas
    const auto id = single_doc(e, bh.house);
    const auto& f = bh.features;

    Json doc = e.documents->set_pages(id, with_badges(e, id, 2, {f[0], f[1]}));
    CHECK(doc["casas"][0]["paginas_efectivas"][1]["badges"] == Json::array({f[0], f[1]}));
    CHECK(doc["casas"][0]["paginas_efectivas"][2]["badges"] == Json::array());

    // la ficha ignora lo que se le mande
    doc = e.documents->set_pages(id, with_badges(e, id, 1, {f[3]}));
    CHECK(doc["casas"][0]["paginas_efectivas"][0]["badges"] == Json::array());

    // el mismo badge en dos páginas se rechaza, indicando dónde está ya
    Json pages = e.documents->get(id)["casas"][0]["paginas"];
    pages[1]["badges"] = Json::array({f[0]});
    pages[2]["badges"] = Json::array({f[0]});
    try {
        e.documents->set_pages(id, Json{{"paginas", pages}});
        FAIL("debía rechazar el badge repetido");
    } catch (const ValidationFailed& v) {
        CHECK(v.fields.at("paginas").find("ya está en la página 2") != std::string::npos);
    }
    // lo guardado antes sigue igual
    CHECK(e.documents->get(id)["casas"][0]["paginas"][1]["badges"] == Json::array({f[0], f[1]}));

    pages[2]["badges"] = Json::array({"x"});
    CHECK_THROWS_AS(e.documents->set_pages(id, Json{{"paginas", pages}}), ValidationFailed);
    pages[2]["badges"] = 5;
    CHECK_THROWS_AS(e.documents->set_pages(id, Json{{"paginas", pages}}), ValidationFailed);
}

TEST_CASE("badges: Automatica conserva los badges por numero de pagina y los de paginas que ya no existen se pierden") {
    DocEnv e("wc_badges_auto");
    const auto bh = badge_house(e, 3, 9);
    const auto id = single_doc(e, bh.house);
    const auto& f = bh.features;
    e.documents->set_pages(id, with_badges(e, id, 2, {f[0]}));
    Json pages = e.documents->get(id)["casas"][0]["paginas"];
    pages[2]["badges"] = Json::array({f[1]});
    e.documents->set_pages(id, Json{{"paginas", pages}});

    Json out = e.documents->set_pages(id, Json{{"automatica", true}})["casas"][0]["paginas_efectivas"];
    REQUIRE(out.size() == 3);
    CHECK(out[1]["badges"] == Json::array({f[0]}));
    CHECK(out[2]["badges"] == Json::array({f[1]}));

    // quitar la página 3 devuelve su badge a la portada
    pages = e.documents->get(id)["casas"][0]["paginas"];
    pages.erase(pages.begin() + 2);
    out = e.documents->set_pages(id, Json{{"paginas", pages}})["casas"][0]["paginas_efectivas"];
    REQUIRE(out.size() == 2);
    e.documents->set_badges_mode(id, mode("repartir"));
    const Json snap = snapshot(e, id);
    CHECK(badge_texts(snap["casas"][0]) == std::vector<std::string>{"Extra 1", "Extra 2"});
    CHECK(badge_texts(snap["casas"][1]) == std::vector<std::string>{"Extra 0"});
}

TEST_CASE("badges: for_format solo recorta en modo 'recortar'") {
    DocEnv e("wc_badges_cap");
    const auto bh = badge_house(e, 14);
    const auto id = flyer(e, bh.house);
    for (const char* format : {"instagram-4x5", "landscape-16x9", "movil-9x16"}) {
        INFO(format);
        const Json all = snapshot(e, id, format);
        CHECK(all["casas"][0]["badges"].size() == 14);
        CHECK(all["casas"][0]["badges_restantes"] == 0);
    }
    e.documents->set_badges_mode(id, mode("recortar"));
    const Json ig = snapshot(e, id, "instagram-4x5");
    CHECK(ig["casas"][0]["badges"].size() == 8);
    CHECK(ig["casas"][0]["badges_restantes"] == 6);
    const Json ls = snapshot(e, id, "landscape-16x9");
    CHECK(ls["casas"][0]["badges"].size() == 10);
    CHECK(ls["casas"][0]["badges_restantes"] == 4);
}

TEST_CASE("badges: en 'repartir' cada pagina muestra los suyos, la ficha el resto y ninguno se repite") {
    DocEnv e("wc_badges_share");
    const auto bh = badge_house(e, 5, 9);
    const auto id = single_doc(e, bh.house);
    const auto& f = bh.features;
    Json pages = e.documents->get(id)["casas"][0]["paginas"];
    pages[1]["badges"] = Json::array({f[1], f[2]});
    pages[2]["badges"] = Json::array({f[3], 987654});  // un id que ya no es badge de la casa se ignora
    e.documents->set_pages(id, Json{{"paginas", pages}});

    // modo "todos": la ficha los muestra todos y las páginas de fotos ninguno (las asignaciones se conservan)
    Json snap = snapshot(e, id);
    REQUIRE(snap["casas"].size() == 3);
    CHECK(snap["casas"][0]["badges"].size() == 5);
    CHECK(snap["casas"][1]["badges"].empty());
    CHECK(snap["casas"][2]["badges"].empty());

    e.documents->set_badges_mode(id, mode("repartir"));
    snap = snapshot(e, id);
    CHECK(badge_texts(snap["casas"][0]) == std::vector<std::string>{"Extra 0", "Extra 4"});
    CHECK(badge_texts(snap["casas"][1]) == std::vector<std::string>{"Extra 1", "Extra 2"});
    CHECK(badge_texts(snap["casas"][2]) == std::vector<std::string>{"Extra 3"});
    CHECK(snap["casas"][1]["badges_total"] == 2);
    for (const char* format : {"landscape-16x9", "movil-9x16"}) {
        const Json other = snapshot(e, id, format);
        CHECK(other["casas"][0]["badges_restantes"] == 0);
        CHECK(other["casas"][1]["badges_restantes"] == 0);
    }

    // volver a "todos" conserva las asignaciones
    e.documents->set_badges_mode(id, mode("todos"));
    e.documents->set_badges_mode(id, mode("repartir"));
    CHECK(badge_texts(snapshot(e, id)["casas"][1]) == std::vector<std::string>{"Extra 1", "Extra 2"});
}

TEST_CASE("badges: el HTML de una pagina de fotos solo lleva los badges asignados") {
    DocEnv e("wc_badges_render");
    const auto bh = badge_house(e, 4, 9);
    const auto id = single_doc(e, bh.house);
    e.documents->set_pages(id, with_badges(e, id, 2, {bh.features[1]}));
    e.documents->set_badges_mode(id, mode("repartir"));

    const auto pages = pages_of(render_html(e, id));
    REQUIRE(pages.size() == 3);
    CHECK(has(pages[0], "data-modo=\"repartir\""));
    CHECK(has(pages[0], "Extra 0"));
    CHECK_FALSE(has(pages[0], ">Extra 1<"));
    CHECK(has(pages[1], "<div class=\"badges\" data-total=\"1\" data-modo=\"repartir\">"));
    CHECK(has(pages[1], ">Extra 1<"));
    CHECK_FALSE(has(pages[1], ">Extra 0<"));
    CHECK_FALSE(has(pages[2], "class=\"badges\""));
    // nunca se repite un badge entre páginas
    for (int i = 0; i < 4; ++i) {
        int n = 0;
        for (const auto& p : pages) n += has(p, ">Extra " + std::to_string(i) + "<") ? 1 : 0;
        CHECK(n == 1);
    }

    // sin "+N" visible: ni en 'repartir' ni en 'todos'
    for (const auto& p : pages) CHECK_FALSE(has(p, "<span class=\"badge mas\">"));
    e.documents->set_badges_mode(id, mode("todos"));
    const auto all = pages_of(render_html(e, id));
    CHECK(has(all[0], "data-modo=\"todos\""));
    CHECK_FALSE(has(all[1], "class=\"badges\""));
    // el script de encaje distingue el modo: solo "recortar" oculta badges
    CHECK(has(all[0], "data-modo") );
}

TEST_CASE("badges: un flyer con 14 badges muestra los 14 sin '+N' y en 'recortar' 8 con '+6'") {
    DocEnv e("wc_badges_flyer");
    const auto bh = badge_house(e, 14);
    const auto id = flyer(e, bh.house);
    std::string html = render_html(e, id);
    auto count = [](const std::string& h, const std::string& n) {
        int c = 0;
        for (std::size_t p = h.find(n); p != std::string::npos; p = h.find(n, p + n.size())) ++c;
        return c;
    };
    CHECK(count(html, "class=\"badge secundario\"") == 14);
    CHECK_FALSE(has(html, "<span class=\"badge mas\">"));
    e.documents->set_badges_mode(id, mode("recortar"));
    html = render_html(e, id);
    CHECK(count(html, "class=\"badge secundario\"") == 8);
    CHECK(has(html, "<span class=\"badge mas\">+6</span>"));
}
