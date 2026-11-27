#include "doctest.h"

#include <httplib.h>

#include <chrono>
#include <filesystem>
#include <fstream>

#include "db/migrations.hpp"
#include "domain/errors.hpp"
#include "http/routes_houses.hpp"
#include "http/server.hpp"
#include "houses/feature_service.hpp"
#include "houses/house_draft_service.hpp"
#include "houses/house_service.hpp"
#include "settings/settings_service.hpp"

namespace fs = std::filesystem;
using namespace wcatalog;
using namespace std::chrono;

namespace {

struct DraftEnv {
    fs::path dir;
    std::unique_ptr<Database> db;
    std::unique_ptr<SettingsService> settings;
    std::unique_ptr<FeatureService> features;
    std::unique_ptr<HouseService> houses;
    system_clock::time_point now = system_clock::now();
    std::unique_ptr<HouseDraftService> drafts;

    explicit DraftEnv(const char* name) {
        dir = fs::temp_directory_path() / name;
        fs::remove_all(dir);
        fs::create_directories(dir);
        db = open_app_database(dir / "c.db", dir / "backups");
        settings = std::make_unique<SettingsService>(*db);
        features = std::make_unique<FeatureService>(*db);
        houses = std::make_unique<HouseService>(*db, *settings, *features);
        drafts = std::make_unique<HouseDraftService>(*db, settings.get(), [this] { return now; });
    }
    ~DraftEnv() {
        drafts.reset();
        houses.reset();
        features.reset();
        settings.reset();
        db.reset();
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    int count() {
        Statement st = db->prepare("SELECT COUNT(*) FROM casa_borrador");
        st.step();
        return static_cast<int>(st.column_int(0));
    }
};

}  // namespace

TEST_CASE("Borradores: la migracion crea la tabla y una base anterior migra sin perder datos") {
    fs::path dir = fs::temp_directory_path() / "wcatalog-test-draftmig";
    fs::remove_all(dir);
    fs::create_directories(dir);
    {
        Database db(dir / "c.db");
        std::vector<Migration> upto6(app_migrations().begin(), app_migrations().begin() + 6);
        migrate(db, upto6, dir / "backups");
        REQUIRE(db.user_version() == 6);
        db.exec("INSERT INTO casa (titulo, texto_busqueda, creado, actualizado) VALUES ('Casa', 'casa', 'x', 'x')");
        migrate(db, app_migrations(), dir / "backups");
        CHECK(db.user_version() == latest_version(app_migrations()));
        CHECK(latest_version(app_migrations()) >= 7);
        Statement st = db.prepare("SELECT COUNT(*) FROM casa");
        st.step();
        CHECK(st.column_int(0) == 1);
        db.exec("INSERT INTO casa_borrador (clave, datos, modificado) VALUES ('nueva', '{}', 'x')");
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
}

TEST_CASE("Borradores: guardar, leer, reemplazar y eliminar") {
    DraftEnv e("wcatalog-test-draft1");
    CHECK(e.drafts->get("nueva").is_null());
    e.drafts->put("nueva", Json{{"f", Json{{"titulo", "Casa en Miramar"}}}});
    Json d = e.drafts->get("nueva");
    REQUIRE(d.is_object());
    CHECK(d["datos"]["f"]["titulo"] == "Casa en Miramar");
    e.drafts->put("nueva", Json{{"f", Json{{"titulo", "Otra"}}}});
    CHECK(e.count() == 1);
    CHECK(e.drafts->get("nueva")["datos"]["f"]["titulo"] == "Otra");
    e.drafts->remove("nueva");
    e.drafts->remove("nueva");  // idempotente
    CHECK(e.drafts->get("nueva").is_null());
}

TEST_CASE("Borradores: caducidad a las 24 h, renovada por cada cambio") {
    DraftEnv e("wcatalog-test-draft2");
    e.drafts->put("nueva", Json::object());
    e.now += hours(25);
    CHECK(e.drafts->get("nueva").is_null());
    CHECK(e.count() == 0);  // get lo elimina

    e.drafts->put("nueva", Json::object());
    e.now += hours(23);
    e.drafts->put("nueva", Json{{"f", Json::object()}});  // renueva
    e.now += hours(23);
    CHECK(e.drafts->get("nueva").is_object());

    // purge_expired borra solo los vencidos
    e.drafts->put("casa:7", Json::object());
    e.now += hours(2);  // nueva lleva 25 h desde su ultima modificacion; casa:7, 2 h
    CHECK(e.drafts->purge_expired() == 1);
    CHECK(e.drafts->get("casa:7").is_object());
    CHECK(e.count() == 1);
}

TEST_CASE("Borradores: clave invalida, datos no objeto y tamano excedido") {
    DraftEnv e("wcatalog-test-draft3");
    CHECK_THROWS_AS(e.drafts->put("otra", Json::object()), ValidationFailed);
    CHECK_THROWS_AS(e.drafts->put("casa:", Json::object()), ValidationFailed);
    CHECK_THROWS_AS(e.drafts->put("casa:1x", Json::object()), ValidationFailed);
    CHECK_THROWS_AS(e.drafts->get("../x"), ValidationFailed);
    CHECK_THROWS_AS(e.drafts->put("nueva", Json::array()), ValidationFailed);
    CHECK_THROWS_AS(e.drafts->put("nueva", Json{{"x", std::string(70 * 1024, 'a')}}), ValidationFailed);
    CHECK(e.count() == 0);
}

TEST_CASE("Borradores: crear, actualizar y eliminar casas limpian su borrador") {
    DraftEnv e("wcatalog-test-draft4");
    e.drafts->put("nueva", Json::object());
    e.drafts->put("casa:7", Json::object());
    e.drafts->put("casa:9", Json::object());

    // guardado rechazado: el borrador se conserva
    CHECK_THROWS_AS(e.houses->create(Json{{"titulo", ""}}), ValidationFailed);
    CHECK(e.drafts->get("nueva").is_object());

    Json h = e.houses->create(Json{{"titulo", "Casa"}});
    CHECK(e.drafts->get("nueva").is_null());
    CHECK(e.drafts->get("casa:7").is_object());

    const std::int64_t id = h["id"];
    const std::string key = "casa:" + std::to_string(id);
    e.drafts->put("nueva", Json::object());
    e.drafts->put(key, Json::object());
    CHECK_THROWS_AS(e.houses->update(id, Json{{"titulo", ""}}), ValidationFailed);
    CHECK(e.drafts->get(key).is_object());
    e.houses->update(id, Json{{"titulo", "Casa 2"}});
    CHECK(e.drafts->get(key).is_null());
    CHECK(e.drafts->get("nueva").is_object());  // el de casa nueva no se toca

    e.drafts->put(key, Json::object());
    e.houses->remove(id);
    CHECK(e.drafts->get(key).is_null());
    CHECK(e.drafts->get("casa:9").is_object());
}

TEST_CASE("API borradores: 404, 400, guardar y leer, DELETE idempotente, sin aparecer en la lista") {
    DraftEnv e("wcatalog-test-draftapi");
    fs::create_directories(e.dir / "web");
    std::ofstream(e.dir / "web" / "index.html") << "x";
    HttpServer server(e.dir / "web");
    register_house_draft_routes(server.raw(), *e.drafts);
    register_house_routes(server.raw(), *e.houses);
    int port = server.start();
    httplib::Client cli("127.0.0.1", port);
    auto put = [&](const std::string& p, const Json& b) { return cli.Put(p, b.dump(), "application/json"); };

    auto none = cli.Get("/api/casas/borrador/nueva");
    REQUIRE(none);
    CHECK(none->status == 404);

    auto bad = cli.Get("/api/casas/borrador/otra");
    REQUIRE(bad);
    CHECK(bad->status == 400);
    auto badput = put("/api/casas/borrador/casa:x", Json{{"datos", Json::object()}});
    REQUIRE(badput);
    CHECK(badput->status == 400);
    auto nodata = put("/api/casas/borrador/nueva", Json{{"datos", "texto"}});
    REQUIRE(nodata);
    CHECK(nodata->status == 400);

    auto ok = put("/api/casas/borrador/nueva", Json{{"datos", Json{{"f", Json{{"titulo", "Hola"}}}}}});
    REQUIRE(ok);
    CHECK(ok->status == 200);
    auto got = cli.Get("/api/casas/borrador/nueva");
    REQUIRE(got);
    CHECK(got->status == 200);
    CHECK(Json::parse(got->body)["datos"]["f"]["titulo"] == "Hola");

    auto list = cli.Get("/api/casas");
    REQUIRE(list);
    CHECK(Json::parse(list->body).empty());

    auto d1 = cli.Delete("/api/casas/borrador/nueva");
    auto d2 = cli.Delete("/api/casas/borrador/nueva");
    REQUIRE(d1);
    REQUIRE(d2);
    CHECK(d1->status == 200);
    CHECK(d2->status == 200);
    CHECK(cli.Get("/api/casas/borrador/nueva")->status == 404);
    CHECK(cli.Delete("/api/casas/borrador/otra")->status == 400);

    put("/api/casas/borrador/casa:3", Json{{"datos", Json::object()}});
    e.now += hours(25);
    CHECK(cli.Get("/api/casas/borrador/casa:3")->status == 404);
    server.stop();
}

TEST_CASE("Borradores: la vigencia sigue el ajuste de horas y la lista muestra los vigentes") {
    DraftEnv e("wcatalog-test-draft5");
    e.drafts->put("nueva", Json{{"f", Json{{"titulo", "Casa en Miramar"}}}});
    e.now += hours(1);
    e.drafts->put("casa:4", Json::object());

    Json l = e.drafts->list();
    REQUIRE(l.size() == 2);
    CHECK(l[0]["clave"] == "casa:4");  // el mas reciente primero
    CHECK(l[0]["titulo"] == "");
    CHECK(l[1]["titulo"] == "Casa en Miramar");

    e.settings->update(Json{{"general", {{"borradorHoras", "48"}}}});
    e.now += hours(30);  // nueva: 31 h, casa:4: 30 h
    CHECK(e.drafts->list().size() == 2);
    e.now += hours(18);  // nueva: 49 h
    Json l2 = e.drafts->list();
    REQUIRE(l2.size() == 1);
    CHECK(l2[0]["clave"] == "casa:4");

    e.settings->update(Json{{"general", {{"borradorHoras", "2"}}}});
    CHECK(e.drafts->list().empty());
    CHECK_THROWS_AS(e.settings->update(Json{{"general", {{"borradorHoras", "0"}}}}), ValidationFailed);
    CHECK_THROWS_AS(e.settings->update(Json{{"general", {{"borradorHoras", "abc"}}}}), ValidationFailed);
}
