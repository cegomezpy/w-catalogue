#include "doctest.h"

#include "document_env.hpp"
#include "documents/document_renderer.hpp"

using namespace wcatalog;
using namespace wcdoc;

namespace {

Json mode(const char* m) { return Json{{"modo", m}}; }

std::int64_t make_house(DocEnv& e) {
    return e.houses->create(Json{{"titulo", "Casa"}, {"descripcion", "Una casa con una descripcion"}})["id"]
        .get<std::int64_t>();
}

std::int64_t doc_of(DocEnv& e, const char* type, std::int64_t house) {
    return e.documents->create(Json{{"tipo", type}, {"casa_id", house}})["id"].get<std::int64_t>();
}

std::string render_html(DocEnv& e, std::int64_t doc) {
    DocumentSnapshot snap = e.builder->snapshot(doc, RenderMode::Preview);
    DocumentRenderer renderer(e.engine);
    return renderer.render(DocumentContextBuilder::for_format(snap.context, *e.formats.find("instagram-4x5")));
}

bool has(const std::string& html, const std::string& needle) { return html.find(needle) != std::string::npos; }

}  // namespace

TEST_CASE("descripcion: el modo por defecto es 'acortar' y solo admite los tres modos") {
    DocEnv e("wc_desc_mode");
    const auto house = make_house(e);
    const auto fid = doc_of(e, "flyer", house);
    CHECK(e.documents->get(fid)["descripcion_modo"] == "acortar");

    CHECK(e.documents->set_description_mode(fid, mode("achicar-foto"))["descripcion_modo"] == "achicar-foto");
    CHECK(e.documents->get(fid)["casas"][0]["descripcion_modo"] == "achicar-foto");
    CHECK_THROWS_AS(e.documents->set_description_mode(fid, mode("avisar")), ValidationFailed);
    CHECK(e.documents->set_description_mode(fid, mode("acortar"))["descripcion_modo"] == "acortar");
    CHECK_THROWS_AS(e.documents->set_description_mode(fid, mode("otro")), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_description_mode(fid, Json::object()), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_description_mode(fid, Json::array()), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_description_mode(9999, mode("acortar")), NotFoundError);

    // vale también en el catálogo de una casa y en el de varias, para todas sus casas
    const auto sid = doc_of(e, "catalogo_casa", house);
    CHECK(e.documents->set_description_mode(sid, mode("achicar-foto"))["descripcion_modo"] == "achicar-foto");
    const auto other = make_house(e);
    const auto cid = e.catalog("Cat", {house, other})["id"].get<std::int64_t>();
    const Json doc = e.documents->set_description_mode(cid, mode("achicar-foto"));
    CHECK(doc["casas"][0]["descripcion_modo"] == "achicar-foto");
    CHECK(doc["casas"][1]["descripcion_modo"] == "achicar-foto");
}

TEST_CASE("descripcion: el modo llega a la pagina de la casa y no a la portada") {
    DocEnv e("wc_desc_render");
    const auto house = make_house(e);
    const auto fid = doc_of(e, "flyer", house);
    CHECK(has(render_html(e, fid), "data-descripcion-modo=\"acortar\""));
    e.documents->set_description_mode(fid, mode("achicar-foto"));
    const std::string html = render_html(e, fid);
    CHECK(has(html, "data-descripcion-modo=\"achicar-foto\""));
    // el script de encaje marca las paginas con la descripcion cortada
    CHECK(has(html, "data-descripcion-cortada"));
    CHECK(has(html, "--foto-escala"));
    // sin tope de lineas ni minimo alto de foto: la descripcion se ve entera, por larga que sea
    CHECK(has(html, "'--lineas', 1000"));
    CHECK_FALSE(has(html, "0.35 *"));

    const auto cid = e.catalog("Cat", {house})["id"].get<std::int64_t>();
    const std::string cat = render_html(e, cid);
    const std::size_t cover = cat.find("class=\"pagina portada");
    REQUIRE(cover != std::string::npos);
    const std::size_t next = cat.find("<section class=\"pagina casa", cover);
    CHECK_FALSE(has(cat.substr(cover, next - cover), "data-descripcion-modo"));
}
