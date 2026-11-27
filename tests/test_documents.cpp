#include "doctest.h"

#include <filesystem>
#include <fstream>

#include <httplib.h>

#include "documents/formats.hpp"
#include "documents/template_engine.hpp"
#include "http/routes_documents.hpp"
#include "http/server.hpp"
#include "runtime/paths.hpp"

namespace fs = std::filesystem;
using namespace wcatalog;

namespace {

struct TempDir {
    fs::path path;
    explicit TempDir(const char* name) {
        path = fs::temp_directory_path() / name;
        fs::remove_all(path);
        fs::create_directories(path);
    }
    ~TempDir() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
    void write(const std::string& rel, const std::string& content) const {
        fs::create_directories((path / fs::u8path(rel)).parent_path());
        std::ofstream(path / fs::u8path(rel), std::ios::binary) << content;
    }
};

}  // namespace

TEST_CASE("Inja renderiza if, for e include") {
    TempDir t("wc_tpl_basic");
    t.write("parciales/_item.html", "<li>{{ n.nombre }}</li>");
    t.write("pagina.html",
            "{% if titulo %}<h1>{{ titulo }}</h1>{% endif %}"
            "{% if oculto %}<p>no</p>{% endif %}"
            "<ul>{% for n in nombres %}{% include \"parciales/_item.html\" %}{% endfor %}</ul>");
    TemplateEngine engine(t.path);
    nlohmann::json data = {{"titulo", "Casa en Miramar"}, {"oculto", nullptr}, {"nombres", nlohmann::json::array()}};
    data["nombres"].push_back({{"nombre", "Año"}});
    data["nombres"].push_back({{"nombre", "Bañera"}});
    const std::string html = engine.render("pagina.html", data);
    CHECK(html == "<h1>Casa en Miramar</h1><ul><li>Año</li><li>Bañera</li></ul>");
}

TEST_CASE("plantillas: el texto se escapa salvo los iconos *_svg, a cualquier profundidad") {
    TempDir t("wc_tpl_svg");
    t.write("pagina.html",
            "{% for b in casa.badges %}<b>{% if b.icono_svg %}{{ b.icono_svg }}{% endif %}{{ b.texto }}</b>{% endfor %}"
            "<i>{{ casa.titulo_svg_no }}</i>");
    TemplateEngine engine(t.path);
    const std::string icon = "<svg class=\"icono\" aria-hidden=\"true\"><path d=\"M1 1\"/></svg>";
    nlohmann::json data = {{"casa", {{"titulo_svg_no", "<script>alert(1)</script>"},
                                     {"badges", nlohmann::json::array({{{"texto", "<script>x</script>"}, {"icono_svg", icon}},
                                                                       {{"texto", "Sin icono"}, {"icono_svg", nullptr}},
                                                                       {{"texto", "Vacío"}, {"icono_svg", ""}}})}}}};
    const std::string html = engine.render("pagina.html", data);
    CHECK(html == "<b>" + icon + "&lt;script&gt;x&lt;/script&gt;</b><b>Sin icono</b><b>Vacío</b>"
                  "<i>&lt;script&gt;alert(1)&lt;/script&gt;</i>");
}

TEST_CASE("formatos: templates/formatos.json define los tres formatos") {
    const FormatCatalog cat = FormatCatalog::load(fs::path(WCATALOG_SOURCE_DIR) / "templates" / "formatos.json");
    REQUIRE(cat.all().size() == 3);
    auto ig = cat.find("instagram-4x5");
    REQUIRE(ig);
    CHECK(ig->name == "Instagram 4:5");
    CHECK(ig->width == 1080);
    CHECK(ig->height == 1350);
    CHECK(ig->max_badges == 8);
    auto ls = cat.find("landscape-16x9");
    REQUIRE(ls);
    CHECK(ls->width == 1920);
    CHECK(ls->height == 1080);
    auto mv = cat.find("movil-9x16");
    REQUIRE(mv);
    CHECK(mv->width == 1080);
    CHECK(mv->height == 1920);
    CHECK_FALSE(cat.find("desconocido"));
}

TEST_CASE("formatos: un archivo roto o un formato invalido da un error claro") {
    TempDir t("wc_fmt_bad");
    CHECK_THROWS_WITH_AS(FormatCatalog::load(t.path / "no-existe.json"), doctest::Contains("formatos"), std::runtime_error);
    t.write("a.json", "{no es json");
    CHECK_THROWS_AS(FormatCatalog::load(t.path / "a.json"), std::runtime_error);
    t.write("b.json", R"([{"id":"x","nombre":"X","ancho":0,"alto":10}])");
    CHECK_THROWS_AS(FormatCatalog::load(t.path / "b.json"), std::runtime_error);
    t.write("c.json", R"([{"id":"x","nombre":"X","ancho":5,"alto":10},{"id":"x","nombre":"Y","ancho":5,"alto":10}])");
    CHECK_THROWS_WITH_AS(FormatCatalog::load(t.path / "c.json"), doctest::Contains("repetido"), std::runtime_error);
}

TEST_CASE("GET /api/formatos devuelve los tres formatos con sus dimensiones") {
    TempDir t("wc_fmt_http");
    t.write("web/index.html", "<html></html>");
    const FormatCatalog cat = FormatCatalog::load(fs::path(WCATALOG_SOURCE_DIR) / "templates" / "formatos.json");
    HttpServer server(t.path / "web");
    register_format_routes(server.raw(), cat);
    const int port = server.start();
    httplib::Client cli("127.0.0.1", port);
    auto res = cli.Get("/api/formatos");
    REQUIRE(res);
    CHECK(res->status == 200);
    const nlohmann::json body = nlohmann::json::parse(res->body);
    REQUIRE(body.size() == 3);
    CHECK(body[0]["id"] == "instagram-4x5");
    CHECK(body[0]["ancho"] == 1080);
    CHECK(body[0]["alto"] == 1350);
    CHECK(body[1]["ancho"] == 1920);
    CHECK(body[2]["alto"] == 1920);
    server.stop();
}

TEST_CASE("distribuciones: templates/distribuciones.json define las cinco") {
    const DistributionCatalog cat =
        DistributionCatalog::load(fs::path(WCATALOG_SOURCE_DIR) / "templates" / "distribuciones.json");
    REQUIRE(cat.all().size() == 5);
    CHECK(cat.find("una")->slots == 1);
    CHECK(cat.find("principal-1")->slots == 2);
    CHECK(cat.find("principal-2")->slots == 3);
    CHECK(cat.find("principal-3")->name == "Principal + 3 en tira");
    CHECK(cat.find("mosaico-4")->slots == 4);
    CHECK_FALSE(cat.find("desconocida"));
    // automática: por número de fotos, con preferencia de principal-3 sobre el mosaico
    CHECK(cat.automatic(0).id == "una");
    CHECK(cat.automatic(1).id == "una");
    CHECK(cat.automatic(2).id == "principal-1");
    CHECK(cat.automatic(3).id == "principal-2");
    CHECK(cat.automatic(4).id == "principal-3");
    CHECK(cat.automatic(12).id == "principal-3");
    // reducida: la de más huecos que cabe; si empatan, la primera del archivo
    CHECK(cat.reduced(3).id == "principal-2");
    CHECK(cat.reduced(4).id == "principal-3");
    CHECK(cat.reduced(0).id == "una");
}

namespace {
using Ids = std::vector<std::int64_t>;
const DistributionCatalog& dist_catalog() {
    static const DistributionCatalog cat =
        DistributionCatalog::load(fs::path(WCATALOG_SOURCE_DIR) / "templates" / "distribuciones.json");
    return cat;
}
ResolvedPhotoSlots resolve(std::optional<std::string> d, Ids chosen, Ids photos) {
    return resolve_photo_slots(d, chosen, photos, dist_catalog());
}
}  // namespace

TEST_CASE("resolve_photo_slots: automatica con 0, 1, 2, 3 y 5 fotos") {
    CHECK(resolve(std::nullopt, {}, {}).distribution == "una");
    CHECK(resolve(std::nullopt, {}, {}).photos.empty());
    CHECK(resolve(std::nullopt, {}, {7}).photos == Ids{7});
    auto two = resolve(std::nullopt, {}, {7, 8});
    CHECK(two.distribution == "principal-1");
    CHECK(two.photos == Ids{7, 8});
    CHECK(resolve(std::nullopt, {}, {7, 8, 9}).distribution == "principal-2");
    auto five = resolve(std::nullopt, {}, {1, 2, 3, 4, 5});
    CHECK(five.distribution == "principal-3");
    CHECK(five.photos == Ids{1, 2, 3, 4});
}

TEST_CASE("resolve_photo_slots: elegidas respetadas, automatica las descarta") {
    auto r = resolve("principal-2", {4, 1, 6}, {1, 2, 3, 4, 5, 6});
    CHECK(r.distribution == "principal-2");
    CHECK(r.photos == Ids{4, 1, 6});
    CHECK(resolve(std::nullopt, {4, 1, 6}, {1, 2, 3, 4, 5, 6}).photos == Ids{1, 2, 3, 4});
}

TEST_CASE("resolve_photo_slots: foto elegida eliminada o repetida toma la siguiente sin usar") {
    auto gone = resolve("principal-2", {99, 1, 2}, {1, 2, 3, 4});  // la 99 ya no existe
    CHECK(gone.photos == Ids{3, 1, 2});  // el hueco 0 toma la primera no usada: la 3
    auto dup = resolve("principal-1", {2, 2}, {1, 2, 3});
    CHECK(dup.photos == Ids{2, 1});
    auto partial = resolve("principal-2", {4}, {1, 2, 3, 4});  // elección más corta que los huecos
    CHECK(partial.photos == Ids{4, 1, 2});
}

TEST_CASE("resolve_photo_slots: sin fotos suficientes usa la distribucion reducida") {
    auto r = resolve("mosaico-4", {1, 2, 3, 4}, {1, 2, 3});
    CHECK(r.distribution == "principal-2");
    CHECK(r.photos == Ids{1, 2, 3});
    CHECK(resolve("principal-3", {}, {}).photos.empty());
    CHECK(resolve("principal-3", {}, {}).distribution == "una");
}

TEST_CASE("resolve_photo_slots: distribucion desconocida se trata como automatica") {
    auto r = resolve("quitada-del-json", {3}, {1, 2});
    CHECK(r.distribution == "principal-1");
    CHECK(r.photos == Ids{1, 2});
}

TEST_CASE("distribuciones: un archivo roto o una distribucion invalida da un error claro") {
    TempDir t("wc_dist_bad");
    CHECK_THROWS_WITH_AS(DistributionCatalog::load(t.path / "no-existe.json"), doctest::Contains("distribuciones"),
                         std::runtime_error);
    t.write("a.json", "{no es json");
    CHECK_THROWS_AS(DistributionCatalog::load(t.path / "a.json"), std::runtime_error);
    t.write("b.json", R"([{"id":"x","nombre":"X","huecos":0}])");
    CHECK_THROWS_AS(DistributionCatalog::load(t.path / "b.json"), std::runtime_error);
    t.write("c.json", R"([{"id":"x","nombre":"X","huecos":1},{"id":"x","nombre":"Y","huecos":2}])");
    CHECK_THROWS_WITH_AS(DistributionCatalog::load(t.path / "c.json"), doctest::Contains("repetida"), std::runtime_error);
    t.write("d.json", "[]");
    CHECK_THROWS_AS(DistributionCatalog::load(t.path / "d.json"), std::runtime_error);
}

TEST_CASE("GET /api/distribuciones devuelve las cinco distribuciones con sus huecos") {
    TempDir t("wc_dist_http");
    t.write("web/index.html", "<html></html>");
    const DistributionCatalog cat =
        DistributionCatalog::load(fs::path(WCATALOG_SOURCE_DIR) / "templates" / "distribuciones.json");
    HttpServer server(t.path / "web");
    register_distribution_routes(server.raw(), cat);
    const int port = server.start();
    httplib::Client cli("127.0.0.1", port);
    auto res = cli.Get("/api/distribuciones");
    REQUIRE(res);
    CHECK(res->status == 200);
    const nlohmann::json body = nlohmann::json::parse(res->body);
    REQUIRE(body.size() == 5);
    CHECK(body[0]["id"] == "una");
    CHECK(body[0]["huecos"] == 1);
    CHECK(body[2]["nombre"] == "Principal + 2");
    CHECK(body[4]["huecos"] == 4);
    server.stop();
}

TEST_CASE("resolve_templates_dir prefiere templates/ junto al exe y cae al nivel superior") {
    TempDir t("wc_tpl_resolve");
    fs::create_directories(t.path / "build");
    fs::create_directories(t.path / "templates");
    CHECK(resolve_templates_dir(t.path / "build") == t.path / "templates");
    fs::create_directories(t.path / "build" / "templates");
    CHECK(resolve_templates_dir(t.path / "build") == t.path / "build" / "templates");
}
