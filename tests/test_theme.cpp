#include "doctest.h"

#include <httplib.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "db/migrations.hpp"
#include "fonts/font_library.hpp"
#include "http/json_response.hpp"
#include "http/routes_settings.hpp"
#include "http/routes_theme.hpp"
#include "http/server.hpp"
#include "settings/settings_service.hpp"
#include "settings/theme.hpp"

namespace fs = std::filesystem;
using namespace wcatalog;

namespace {

const fs::path kFontsDir = fs::path(WCATALOG_SOURCE_DIR) / "fonts";

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

bool contains(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }

struct Env {
    fs::path dir;
    std::unique_ptr<Database> db;
    std::unique_ptr<SettingsService> settings;
    std::unique_ptr<FontLibrary> lib;

    explicit Env(const char* name) {
        dir = fs::temp_directory_path() / name;
        fs::remove_all(dir);
        fs::create_directories(dir);
        db = open_app_database(dir / "c.db", dir / "backups");
        settings = std::make_unique<SettingsService>(*db);
        lib = std::make_unique<FontLibrary>(*db, *settings,
                                            FontPaths{kFontsDir, dir / "data" / "fuentes", dir / "data" / "tmp"});
        lib->load_manifest();
        settings->set_font_validator([this](const std::string& f) { return lib->family_exists(f); });
    }
    ~Env() {
        lib.reset();
        settings.reset();
        db.reset();
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

}  // namespace

TEST_CASE("Tema: contiene las 5 variables y los @font-face de las familias elegidas") {
    Env e("wcatalog-test-theme1");
    std::string css = build_theme_css(*e.settings, *e.lib, "/media/fuentes/");
    for (const char* v : {"--color-primario: #1F3A5F", "--color-secundario: #E07A3F", "--color-terciario: #F4EFE6",
                          "--fuente-titulos: \"Playfair Display\", serif", "--fuente-texto: \"Inter\", sans-serif"}) {
        CHECK(contains(css, v));
    }
    // 2 familias elegidas x 2 pesos = 4 @font-face; Poppins y Montserrat no se emiten
    size_t faces = 0;
    for (size_t p = css.find("@font-face"); p != std::string::npos; p = css.find("@font-face", p + 1)) ++faces;
    CHECK(faces == 4);
    CHECK(contains(css, "url(\"/media/fuentes/incluidas/PlayfairDisplay-Bold.ttf\")"));
    CHECK(contains(css, "font-weight: 700"));
    CHECK_FALSE(contains(css, "Poppins-"));
}

TEST_CASE("Tema: refleja un cambio de color y de fuente de inmediato") {
    Env e("wcatalog-test-theme2");
    e.settings->update(Json{{"tema", {{"colorPrimario", "#112233"}}}, {"tipografia", {{"fuenteTitulos", "Poppins"}}}});
    std::string css = build_theme_css(*e.settings, *e.lib, "/media/fuentes/");
    CHECK(contains(css, "--color-primario: #112233"));
    CHECK(contains(css, "--fuente-titulos: \"Poppins\", sans-serif"));
    CHECK(contains(css, "Poppins-Regular.ttf"));
    CHECK_FALSE(contains(css, "PlayfairDisplay"));
}

TEST_CASE("Tema: la URL base es parametrizable para la exportacion") {
    Env e("wcatalog-test-theme3");
    std::string css = build_theme_css(*e.settings, *e.lib, "assets/fuentes/", false);
    CHECK(contains(css, "url(\"assets/fuentes/Inter-Regular.ttf\")"));
    CHECK_FALSE(contains(css, "/media/"));
    CHECK_FALSE(contains(css, "incluidas/"));
}

TEST_CASE("Tema: una familia importada elegida incluye todas sus variantes") {
    Env e("wcatalog-test-theme4");
    // Lobos (5 letras como Inter) importada en dos pesos
    auto renamed = [&](const std::string& file) {
        std::string b = slurp(kFontsDir / file);
        auto wide = [](const std::string& s) { std::string w; for (char c : s) { w += '\0'; w += c; } return w; };
        for (size_t p = b.find(wide("Inter")); p != std::string::npos; p = b.find(wide("Inter"), p + 10)) b.replace(p, 10, wide("Lobos"));
        for (size_t p = b.find("Inter"); p != std::string::npos; p = b.find("Inter", p + 5)) b.replace(p, 5, "Lobos");
        return b;
    };
    for (auto [file, peso] : {std::pair<const char*, int>{"Inter-Regular.ttf", 400}, {"Inter-Bold.ttf", 700}}) {
        Json a = e.lib->analyze(renamed(file), file);
        e.lib->import_font(Json{{"token", a["token"]}, {"familia", "Lobos"}, {"peso", peso}, {"estilo", "normal"}});
    }
    e.settings->update(Json{{"tipografia", {{"fuenteTitulos", "Lobos"}}}});
    std::string css = build_theme_css(*e.settings, *e.lib, "/media/fuentes/");
    CHECK(contains(css, "font-family: \"Lobos\""));
    CHECK(contains(css, "/media/fuentes/importadas/lobos-400-normal.ttf"));
    CHECK(contains(css, "/media/fuentes/importadas/lobos-700-normal.ttf"));
}

TEST_CASE("Tema: si la familia elegida ya no existe se usa la de por defecto") {
    Env e("wcatalog-test-theme5");
    // se fuerza un valor huerfano directamente en la base (como si la fuente se hubiera borrado a mano)
    e.db->exec("INSERT INTO ajustes (clave, valor) VALUES ('tipografia.fuenteTitulos', 'Fantasma')");
    std::string css = build_theme_css(*e.settings, *e.lib, "/media/fuentes/");
    CHECK(contains(css, "--fuente-titulos: \"Playfair Display\", serif"));
    CHECK_FALSE(contains(css, "Fantasma"));
}

TEST_CASE("API tema.css: no-store y refleja cambios") {
    Env e("wcatalog-test-theme6");
    fs::create_directories(e.dir / "web");
    std::ofstream(e.dir / "web" / "index.html") << "x";
    HttpServer server(e.dir / "web");
    register_settings_routes(server.raw(), *e.settings);
    register_theme_routes(server.raw(), *e.settings, *e.lib);
    int port = server.start();
    httplib::Client cli("127.0.0.1", port);

    auto r1 = cli.Get("/api/tema.css");
    REQUIRE(r1);
    CHECK(r1->status == 200);
    CHECK(r1->get_header_value("Content-Type").find("text/css") == 0);
    CHECK(r1->get_header_value("Cache-Control") == "no-store");
    CHECK(contains(r1->body, "--color-primario: #1F3A5F"));

    cli.Put("/api/ajustes", Json{{"tema", {{"colorPrimario", "#abcdef"}}}}.dump(), "application/json");
    auto r2 = cli.Get("/api/tema.css");
    REQUIRE(r2);
    CHECK(contains(r2->body, "--color-primario: #ABCDEF"));
    server.stop();
}

// ---------- Contraste: tests/fixtures/contraste.json, el mismo que recorre tests/js/contraste.test.js ----------

namespace {

Json contrast_fixture() {
    return Json::parse(slurp(fs::path(WCATALOG_SOURCE_DIR) / "tests" / "fixtures" / "contraste.json"));
}

// Tono en grados y croma (máx − mín de los canales, 0..255) de un #RRGGBB.
struct Tone {
    double hue;
    int chroma;
};

Tone tone_of(const std::string& hex) {
    const int r = std::stoi(hex.substr(1, 2), nullptr, 16), g = std::stoi(hex.substr(3, 2), nullptr, 16),
              b = std::stoi(hex.substr(5, 2), nullptr, 16);
    const int max = std::max({r, g, b}), min = std::min({r, g, b}), d = max - min;
    if (d == 0) return {0, 0};
    double h;
    if (max == r) h = 60.0 * (g - b) / d;
    else if (max == g) h = 60.0 * ((b - r) / static_cast<double>(d) + 2);
    else h = 60.0 * ((r - g) / static_cast<double>(d) + 4);
    return {h < 0 ? h + 360 : h, d};
}

double hue_distance(double a, double b) {
    const double d = std::fabs(a - b);
    return std::min(d, 360 - d);
}

}  // namespace

TEST_CASE("Contraste: color de texto sobre cada fondo del fixture") {
    for (const Json& c : contrast_fixture()["sobre"]) {
        const std::string fondo = c["fondo"], esperado = c["sobre"];
        INFO(c["caso"].get<std::string>() << " (" << fondo << ")");
        CHECK(on_color(fondo) == esperado);
        CHECK(contrast(fondo, on_color(fondo)) >= 4.5);
    }
}

TEST_CASE("Contraste: acentos como texto grande sobre el terciario") {
    for (const Json& c : contrast_fixture()["acentos"]) {
        const std::string acento = c["acento"], terciario = c["terciario"], esperado = c["texto"], ajuste = c["ajuste"];
        INFO(c["caso"].get<std::string>() << " (" << acento << " sobre " << terciario << ")");
        const std::string texto = accent_text(acento, terciario);
        CHECK(texto == esperado);
        CHECK(contrast(texto, terciario) >= 3.0);
        if (ajuste == "ninguno") {
            CHECK(texto == acento);
            continue;
        }
        CHECK(texto != acento);
        if (ajuste == "aclarar") CHECK(luminance(texto) > luminance(acento));
        else CHECK(luminance(texto) < luminance(acento));
        // mismo tono: ±1°, o el error de redondear a #RRGGBB si el resultado es casi gris
        const Tone antes = tone_of(acento), despues = tone_of(texto);
        if (antes.chroma == 0) {
            CHECK(despues.chroma == 0);
        } else {
            REQUIRE(despues.chroma > 0);
            CHECK(hue_distance(antes.hue, despues.hue) <= std::max(1.0, 120.0 / despues.chroma));
        }
    }
}

TEST_CASE("Tema: publica los colores de texto derivados del tema por defecto") {
    Env e("wcatalog-test-theme-contraste");
    std::string css = build_theme_css(*e.settings, *e.lib, "/media/fuentes/");
    // estos valores son también los de respaldo de templates/base.css y web/css/app.css
    for (const char* v : {"--color-sobre-primario: #FFFFFF;", "--color-sobre-secundario: #1B1B1F;",
                          "--color-sobre-terciario: #1B1B1F;", "--color-primario-texto: #1F3A5F;",
                          "--color-secundario-texto: #DC6927;"}) {
        CHECK_MESSAGE(contains(css, v), v);
    }
}

TEST_CASE("API tema.css: los colores de texto derivados siguen al tema guardado") {
    Env e("wcatalog-test-theme-contraste-api");
    fs::create_directories(e.dir / "web");
    std::ofstream(e.dir / "web" / "index.html") << "x";
    HttpServer server(e.dir / "web");
    register_settings_routes(server.raw(), *e.settings);
    register_theme_routes(server.raw(), *e.settings, *e.lib);
    int port = server.start();
    httplib::Client cli("127.0.0.1", port);

    // el tema del usuario: fondo de página casi negro y un secundario oscuro
    cli.Put("/api/ajustes",
            Json{{"tema", {{"colorPrimario", "#D6E7FF"}, {"colorSecundario", "#2F2B28"}, {"colorTerciario", "#010042"}}}}
                .dump(),
            "application/json");
    auto r = cli.Get("/api/tema.css");
    REQUIRE(r);
    for (const char* v : {"--color-sobre-primario: #1B1B1F;", "--color-sobre-secundario: #FFFFFF;",
                          "--color-sobre-terciario: #FFFFFF;", "--color-primario-texto: #D6E7FF;",
                          "--color-secundario-texto: #655D56;"}) {
        CHECK_MESSAGE(contains(r->body, v), v);
    }

    // terciario claro: el texto de la página vuelve a ser oscuro
    cli.Put("/api/ajustes", Json{{"tema", {{"colorTerciario", "#F4EFE6"}}}}.dump(), "application/json");
    auto r2 = cli.Get("/api/tema.css");
    REQUIRE(r2);
    CHECK(contains(r2->body, "--color-sobre-terciario: #1B1B1F;"));
    CHECK(contains(r2->body, "--color-primario-texto: #3488FF;"));
    server.stop();
}

TEST_CASE("abrir-enlace: solo https; file: y http: devuelven 400") {
    Env e("wcatalog-test-theme7");
    fs::create_directories(e.dir / "web");
    std::ofstream(e.dir / "web" / "index.html") << "x";
    HttpServer server(e.dir / "web");
    std::vector<std::string> opened;
    register_system_routes(server.raw(), [&](const std::string& u) { opened.push_back(u); return true; });
    int port = server.start();
    httplib::Client cli("127.0.0.1", port);

    auto post = [&](const Json& body) { return cli.Post("/api/sistema/abrir-enlace", body.dump(), "application/json"); };

    for (const char* bad : {"file:///C:/Windows/System32/calc.exe", "http://fonts.google.com", "ftp://x.com",
                            "javascript:alert(1)", "C:\\Windows\\notepad.exe", "https://", "https:///etc/passwd",
                            "https://a.com/ b", "HTTP://fonts.google.com"}) {
        auto r = post(Json{{"url", bad}});
        REQUIRE(r);
        CHECK_MESSAGE(r->status == 400, bad);
    }
    CHECK(post(Json{{"url", 5}})->status == 400);
    CHECK(post(Json::object())->status == 400);
    CHECK(opened.empty());

    auto ok = post(Json{{"url", "https://fonts.google.com"}});
    REQUIRE(ok);
    CHECK(ok->status == 200);
    REQUIRE(opened.size() == 1);
    CHECK(opened[0] == "https://fonts.google.com");
    server.stop();
}
