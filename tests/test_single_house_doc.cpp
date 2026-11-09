#include "doctest.h"

#include "document_env.hpp"
#include "db/migrations.hpp"
#include "runtime/paths.hpp"

namespace fs = std::filesystem;
using namespace wcatalog;
using namespace wcdoc;

namespace {

std::vector<std::int64_t> add_photos(DocEnv& e, std::int64_t house, int n) {
    std::vector<std::int64_t> ids;
    for (int i = 0; i < n; ++i) ids.push_back(e.photo(house));
    return ids;
}

Json single_house_doc(DocEnv& e, std::int64_t house) {
    return e.documents->create(Json{{"tipo", "catalogo_casa"}, {"casa_id", house}});
}

using Ids = std::vector<std::int64_t>;

Ids page_photo_ids(const Json& page) {
    Ids ids;
    for (const Json& f : page["fotos"]) ids.push_back(f["id"].get<std::int64_t>());
    return ids;
}

Json page(const char* dist, std::initializer_list<std::int64_t> photos) {
    Json list = Json::array();
    for (auto v : photos) list.push_back(v);
    return Json{{"distribucion", dist}, {"fotos", list}};
}

}  // namespace

TEST_CASE("catalogo de una casa: se crea con las paginas automaticas (4, 4 y 1 fotos con 9 fotos)") {
    DocEnv e("wc_doc_cc_auto");
    const auto h = e.house("Casa grande");
    const auto ph = add_photos(e, h, 9);
    const Json doc = single_house_doc(e, h);
    CHECK(doc["tipo"] == "catalogo_casa");
    CHECK(doc["titulo_efectivo"] == "Casa grande");
    const Json pages = doc["casas"][0]["paginas_efectivas"];
    REQUIRE(pages.size() == 3);
    CHECK(pages[0]["tipo"] == "ficha");
    CHECK(pages[1]["tipo"] == "fotos");
    CHECK(pages[0]["distribucion"] == "principal-3");
    CHECK(pages[1]["distribucion"] == "principal-3");
    CHECK(pages[2]["distribucion"] == "una");
    CHECK(page_photo_ids(pages[0]) == Ids{ph[0], ph[1], ph[2], ph[3]});
    CHECK(page_photo_ids(pages[1]) == Ids{ph[4], ph[5], ph[6], ph[7]});
    CHECK(page_photo_ids(pages[2]) == Ids{ph[8]});
    CHECK(e.documents->list()[0]["casas"] == 1);
}

TEST_CASE("catalogo de una casa: casas con 0, 1 y 4 fotos") {
    DocEnv e("wc_doc_cc_few");
    const auto none = e.house("Sin fotos");
    const Json d0 = single_house_doc(e, none);
    REQUIRE(d0["casas"][0]["paginas_efectivas"].size() == 1);
    CHECK(d0["casas"][0]["paginas_efectivas"][0]["fotos"].empty());
    CHECK(d0["casas"][0]["paginas_efectivas"][0]["distribucion"] == "una");

    const auto one = e.house("Una foto");
    add_photos(e, one, 1);
    CHECK(single_house_doc(e, one)["casas"][0]["paginas_efectivas"].size() == 1);

    const auto four = e.house("Cuatro");
    add_photos(e, four, 4);
    const Json d4 = single_house_doc(e, four);
    REQUIRE(d4["casas"][0]["paginas_efectivas"].size() == 1);
    CHECK(d4["casas"][0]["paginas_efectivas"][0]["fotos"].size() == 4);
}

TEST_CASE("catalogo de una casa: exige casa_id, una sola casa y que la casa exista") {
    DocEnv e("wc_doc_cc_validate");
    const auto h = e.house("A"), h2 = e.house("B");
    CHECK(e.errors_of(Json{{"tipo", "catalogo_casa"}}).count("casa_id") == 1);
    CHECK(e.errors_of(Json{{"tipo", "catalogo_casa"}, {"casa_id", 999}}).count("casa_id") == 1);
    CHECK(e.errors_of(Json{{"tipo", "catalogo_casa"}, {"casas", DocEnv::casas({h, h2})}}).count("casas") == 1);
    CHECK(e.errors_of(Json{{"tipo", "catalogo_casa"}, {"casa_id", h}, {"casas", DocEnv::casas({h, h2})}}).count("casas") == 1);
    CHECK(e.documents->list().empty());
}

TEST_CASE("catalogo de una casa: set_pages guarda paginas distintas, reordena y la ficha sigue primera") {
    DocEnv e("wc_doc_cc_pages");
    const auto h = e.house("A");
    const auto ph = add_photos(e, h, 7);
    const std::int64_t id = single_house_doc(e, h)["id"].get<std::int64_t>();

    Json doc = e.documents->set_pages(
        id, Json{{"paginas", Json::array({page("principal-2", {ph[3], ph[0], ph[5]}),
                                           page("mosaico-4", {ph[1], ph[2], ph[4], ph[6]})})}});
    Json pages = doc["casas"][0]["paginas_efectivas"];
    REQUIRE(pages.size() == 2);
    CHECK(pages[0]["distribucion"] == "principal-2");
    CHECK(pages[1]["distribucion"] == "mosaico-4");
    CHECK(page_photo_ids(pages[0]) == Ids{ph[3], ph[0], ph[5]});
    CHECK(page_photo_ids(pages[1]) == Ids{ph[1], ph[2], ph[4], ph[6]});

    // reordenar: la que era la segunda pasa a ser la ficha
    const Json saved = doc["casas"][0]["paginas"];
    doc = e.documents->set_pages(id, Json{{"paginas", Json::array({saved[1], saved[0]})}});
    pages = doc["casas"][0]["paginas_efectivas"];
    CHECK(pages[0]["tipo"] == "ficha");
    CHECK(pages[0]["distribucion"] == "mosaico-4");
    CHECK(pages[1]["tipo"] == "fotos");
    CHECK(pages[1]["distribucion"] == "principal-2");

    // el orden de las fotos de la casa no cambia
    Statement st = e.db->prepare("SELECT id FROM foto WHERE casa_id = ? ORDER BY orden, id");
    st.bind(1, h);
    for (std::int64_t expected : ph) {
        REQUIRE(st.step());
        CHECK(st.column_int(0) == expected);
    }
}

TEST_CASE("catalogo de una casa: set_pages rechaza foto repetida, ajena, sin paginas o distribucion desconocida") {
    DocEnv e("wc_doc_cc_reject");
    const auto h = e.house("A"), other = e.house("B");
    const auto ph = add_photos(e, h, 4);
    const auto foreign = e.photo(other);
    const Json created = single_house_doc(e, h);
    const std::int64_t id = created["id"].get<std::int64_t>();
    auto error_of = [&](const Json& payload) {
        try {
            e.documents->set_pages(id, payload);
        } catch (const ValidationFailed& v) {
            return v.fields.count("paginas") ? v.fields.at("paginas") : std::string("otro campo");
        }
        return std::string();
    };

    const std::string repeated =
        error_of(Json{{"paginas", Json::array({page("principal-1", {ph[0], ph[1]}), page("una", {ph[1]})})}});
    CHECK(repeated.find("página 1") != std::string::npos);
    CHECK(repeated.find("Página 2") != std::string::npos);
    CHECK(error_of(Json{{"paginas", Json::array({page("una", {foreign})})}}).find("no pertenece") != std::string::npos);
    CHECK(!error_of(Json{{"paginas", Json::array()}}).empty());  // siempre queda al menos una página
    CHECK(!error_of(Json{}).empty());
    CHECK(!error_of(Json{{"paginas", Json::array({page("no-existe", {})})}}).empty());
    CHECK(!error_of(Json{{"paginas", Json::array({page("una", {ph[0], ph[1]})})}}).empty());  // más fotos que huecos

    // los rechazos no cambian lo guardado
    CHECK(e.documents->get(id)["casas"][0]["paginas"] == created["casas"][0]["paginas"]);

    // solo el catálogo de una casa tiene páginas
    const Json flyer = e.documents->create(Json{{"tipo", "flyer"}, {"casa_id", h}});
    CHECK_THROWS_AS(e.documents->set_pages(flyer["id"].get<std::int64_t>(), Json{{"automatica", true}}), ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_house_photos(id, h, Json{{"distribucion", "una"}, {"fotos", Json::array()}}),
                    ValidationFailed);
    CHECK_THROWS_AS(e.documents->set_pages(999, Json{{"automatica", true}}), NotFoundError);
}

TEST_CASE("catalogo de una casa: Automatica descarta las paginas editadas y una foto nueva no entra sola") {
    DocEnv e("wc_doc_cc_regen");
    const auto h = e.house("A");
    const auto ph = add_photos(e, h, 5);
    const std::int64_t id = single_house_doc(e, h)["id"].get<std::int64_t>();
    e.documents->set_pages(id, Json{{"paginas", Json::array({page("una", {ph[4]})})}});
    const auto added = e.photo(h);

    Json pages = e.documents->get(id)["casas"][0]["paginas_efectivas"];
    REQUIRE(pages.size() == 1);
    CHECK(page_photo_ids(pages[0]) == Ids{ph[4]});

    pages = e.documents->set_pages(id, Json{{"automatica", true}})["casas"][0]["paginas_efectivas"];
    REQUIRE(pages.size() == 2);  // 6 fotos: 4 + 2
    CHECK(page_photo_ids(pages[1]) == Ids{ph[4], added});
}

TEST_CASE("catalogo de una casa: foto eliminada la sustituye una foto libre o baja la distribucion, sin repetir") {
    DocEnv e("wc_doc_cc_removed");
    const auto h = e.house("A");
    const auto ph = add_photos(e, h, 5);
    const std::int64_t id = single_house_doc(e, h)["id"].get<std::int64_t>();
    e.documents->set_pages(
        id, Json{{"paginas", Json::array({page("principal-1", {ph[0], ph[1]}), page("principal-1", {ph[2], ph[3]})})}});

    // hay una foto libre (ph[4]): sustituye a la eliminada en la página 2 y la página 1 no cambia
    e.photos->remove(ph[2]);
    Json pages = e.documents->get(id)["casas"][0]["paginas_efectivas"];
    CHECK(page_photo_ids(pages[0]) == Ids{ph[0], ph[1]});
    CHECK(page_photo_ids(pages[1]) == Ids{ph[4], ph[3]});

    // sin fotos libres: la página 2 se queda con una foto y una distribución menor
    e.photos->remove(ph[4]);
    pages = e.documents->get(id)["casas"][0]["paginas_efectivas"];
    CHECK(page_photo_ids(pages[0]) == Ids{ph[0], ph[1]});
    CHECK(pages[1]["distribucion"] == "una");
    CHECK(page_photo_ids(pages[1]) == Ids{ph[3]});
}

TEST_CASE("catalogo de una casa: portada opcional y se elimina junto con su casa") {
    DocEnv e("wc_doc_cc_cover");
    const auto h = e.house("A");
    const auto ph = add_photos(e, h, 2);
    const std::int64_t id = single_house_doc(e, h)["id"].get<std::int64_t>();
    CHECK(e.documents->set_cover_photo(id, Json{{"foto_id", ph[1]}})["portada"]["origen"] == "casa");

    const Json refs = e.documents->for_house(h);
    REQUIRE(refs.size() == 1);
    CHECK(refs[0]["efecto"] == "se_elimina");
    e.houses->remove(h);
    CHECK(e.documents->list().empty());
}

TEST_CASE("catalogo de una casa: el pie de cada pagina se guarda, se recorta y se valida") {
    DocEnv e("wc_doc_cc_pie");
    const auto h = e.house("A");
    const auto ph = add_photos(e, h, 2);
    const std::int64_t id = single_house_doc(e, h)["id"].get<std::int64_t>();

    Json p2 = page("una", {ph[1]});
    p2["pie"] = "  Vistas al mar  ";
    Json doc = e.documents->set_pages(id, Json{{"paginas", Json::array({page("una", {ph[0]}), p2})}});
    CHECK(doc["casas"][0]["paginas_efectivas"][0]["pie"] == "");
    CHECK(doc["casas"][0]["paginas_efectivas"][1]["pie"] == "Vistas al mar");

    Json long_page = page("una", {});
    long_page["pie"] = std::string(201, 'x');
    CHECK_THROWS_AS(e.documents->set_pages(id, Json{{"paginas", Json::array({page("una", {ph[0]}), long_page})}}),
                    ValidationFailed);
}

TEST_CASE("catalogo de una casa: el reparto automatico conserva los pies ya escritos") {
    DocEnv e("wc_doc_cc_pie_auto");
    const auto h = e.house("A");
    const auto ph = add_photos(e, h, 6);
    const std::int64_t id = single_house_doc(e, h)["id"].get<std::int64_t>();
    Json p2 = page("una", {ph[4]});
    p2["pie"] = "Segunda";
    e.documents->set_pages(id, Json{{"paginas", Json::array({page("mosaico-4", {ph[0], ph[1], ph[2], ph[3]}), p2})}});
    const Json pages = e.documents->set_pages(id, Json{{"automatica", true}})["casas"][0]["paginas_efectivas"];
    REQUIRE(pages.size() == 2);
    CHECK(pages[1]["pie"] == "Segunda");
}
