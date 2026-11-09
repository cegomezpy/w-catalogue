#include "doctest.h"

#include <filesystem>

#include "db/database.hpp"
#include "db/migrations.hpp"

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
};
}  // namespace

TEST_CASE("migracion 8: documento admite catalogo_casa y las paginas nacen de distribucion y fotos") {
    TempDir tmp("wcatalog-test-mig-v8");
    Database db(tmp.path / "c.db");
    std::vector<Migration> upto7(app_migrations().begin(), app_migrations().begin() + 7);
    migrate(db, upto7, tmp.path / "backups");
    REQUIRE(db.user_version() == 7);
    const std::string ts = "'2026-01-01T00:00:00Z'";
    db.exec("INSERT INTO casa (titulo, creado, actualizado) VALUES ('A', " + ts + "," + ts + ")");
    db.exec("INSERT INTO casa (titulo, creado, actualizado) VALUES ('B', " + ts + "," + ts + ")");
    db.exec("INSERT INTO documento (tipo, creado, actualizado) VALUES ('flyer', " + ts + "," + ts + ")");
    db.exec("INSERT INTO documento (tipo, creado, actualizado) VALUES ('catalogo', " + ts + "," + ts + ")");
    db.exec("INSERT INTO documento_casa (documento_id, casa_id, orden, distribucion, fotos) "
            "VALUES (1, 1, 1, 'principal-2', '[3,1,6]')");
    db.exec("INSERT INTO documento_casa (documento_id, casa_id, orden) VALUES (2, 1, 1)");
    db.exec("INSERT INTO documento_casa (documento_id, casa_id, orden, descripcion_corta) VALUES (2, 2, 2, 'corta')");

    migrate(db, app_migrations(), tmp.path / "backups");
    CHECK(db.user_version() >= 8);

    // los documentos y sus casas siguen ahí (la recreación no disparó la cascada)
    {
        Statement st = db.prepare("SELECT COUNT(*) FROM documento");
        st.step();
        CHECK(st.column_int(0) == 2);
        Statement st2 = db.prepare("SELECT COUNT(*) FROM documento_casa");
        st2.step();
        CHECK(st2.column_int(0) == 3);
    }
    // cada elección existente es ahora una lista de una página equivalente
    {
        Statement st = db.prepare("SELECT paginas FROM documento_casa WHERE documento_id = 1");
        REQUIRE(st.step());
        CHECK(st.column_text(0) == R"([{"distribucion":"principal-2","fotos":[3,1,6]}])");
        Statement auto_st = db.prepare("SELECT paginas FROM documento_casa WHERE documento_id = 2 AND casa_id = 1");
        REQUIRE(auto_st.step());
        CHECK(auto_st.column_text(0) == R"([{"distribucion":null,"fotos":[]}])");
        Statement short_st = db.prepare("SELECT descripcion_corta FROM documento_casa WHERE casa_id = 2");
        REQUIRE(short_st.step());
        CHECK(short_st.column_text(0) == "corta");
    }
    // el tipo nuevo se admite, uno desconocido no, y las claves y cascadas siguen
    db.exec("INSERT INTO documento (tipo, creado, actualizado) VALUES ('catalogo_casa', " + ts + "," + ts + ")");
    CHECK_THROWS_AS(db.exec("INSERT INTO documento (tipo, creado, actualizado) VALUES ('otro', " + ts + "," + ts + ")"),
                    DbError);
    CHECK_THROWS_AS(db.exec("INSERT INTO documento_casa (documento_id, casa_id, orden) VALUES (3, 99, 1)"), DbError);
    CHECK_THROWS_AS(db.exec("INSERT INTO documento_casa (documento_id, casa_id, orden) VALUES (99, 1, 1)"), DbError);
    db.exec("DELETE FROM documento WHERE id = 2");
    Statement left = db.prepare("SELECT COUNT(*) FROM documento_casa");
    left.step();
    CHECK(left.column_int(0) == 1);
}
