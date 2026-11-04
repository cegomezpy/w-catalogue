#include "doctest.h"

#include <httplib.h>

#include <fstream>
#include <iterator>

#include "http/routes_settings.hpp"
#include "http/server.hpp"
#include "imaging/logo_pipeline.hpp"
#include "photo_fixtures.hpp"
#include "settings/logo_service.hpp"
#include "stb_image.h"

namespace fs = std::filesystem;
using namespace wcatalog;
using namespace photo_test;

namespace {

Bytes slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

struct Decoded {
    int w = 0, h = 0;
    Bytes px;  // RGBA
};

Decoded decode(const Bytes& png) {
    Decoded d;
    int comp = 0;
    unsigned char* p = stbi_load_from_memory(png.data(), static_cast<int>(png.size()), &d.w, &d.h, &comp, 4);
    REQUIRE(p != nullptr);
    d.px.assign(p, p + std::size_t(d.w) * d.h * 4);
    stbi_image_free(p);
    return d;
}

}  // namespace

TEST_CASE("Logo: un PNG con transparencia conserva el alfa") {
    const ProcessedLogo r = process_logo(alpha_png(40, 20).data(), alpha_png(40, 20).size());
    CHECK(r.width == 40);
    CHECK(r.height == 20);
    const Decoded d = decode(r.png);
    CHECK(d.px[3] == 255);                           // izquierda opaca
    CHECK(d.px[(30) * 4 + 3] == 0);                  // derecha transparente
}

TEST_CASE("Logo: se reduce a 800 px de lado mayor sin deformar y no se amplia") {
    const Bytes big = alpha_png(3000, 1500);
    const ProcessedLogo r = process_logo(big.data(), big.size());
    CHECK(r.width == 800);
    CHECK(r.height == 400);
    const Bytes small = alpha_png(100, 50);
    const ProcessedLogo s = process_logo(small.data(), small.size());
    CHECK(s.width == 100);
    CHECK(s.height == 50);
}

TEST_CASE("Logo: un JPEG se acepta y se guarda como PNG") {
    const Bytes jpg = plain_jpeg();
    const ProcessedLogo r = process_logo(jpg.data(), jpg.size());
    CHECK(r.width == 16);
    CHECK(decode(r.png).px[3] == 255);
}

TEST_CASE("Logo: archivos no admitidos se rechazan con mensaje") {
    const std::string text = "esto no es una imagen";
    CHECK_THROWS_AS(process_logo(reinterpret_cast<const std::uint8_t*>(text.data()), text.size()), PhotoRejected);
    CHECK_THROWS_AS(process_logo(nullptr, 0), PhotoRejected);

    Bytes truncated = alpha_png(40, 20);
    truncated.resize(40);
    CHECK_THROWS_AS(process_logo(truncated.data(), truncated.size()), PhotoRejected);

    Bytes huge = alpha_png(8, 8);
    huge.resize(kLogoMaxBytes + 1, 0);
    try {
        process_logo(huge.data(), huge.size());
        FAIL("debia rechazarse");
    } catch (const PhotoRejected& e) {
        CHECK(std::string(e.what()).find("5 MB") != std::string::npos);
    }
}

TEST_CASE("LogoService: guardar, reemplazar y quitar") {
    Dir tmp("wcat_logo_service");
    LogoService svc(tmp.path / "logo");
    CHECK(svc.state()["existe"] == false);
    CHECK(svc.file().empty());

    const Bytes a = alpha_png(40, 20);
    const Json st = svc.save(a.data(), a.size());
    CHECK(st["existe"] == true);
    CHECK(st["ancho"] == 40);
    CHECK(st["alto"] == 20);
    REQUIRE_FALSE(svc.file().empty());
    CHECK(decode(slurp(svc.file())).px[3] == 255);

    const Bytes b = alpha_png(60, 30);
    CHECK(svc.save(b.data(), b.size())["ancho"] == 60);

    // un archivo inválido no toca el logo vigente
    const std::string text = "nada";
    CHECK_THROWS_AS(svc.save(reinterpret_cast<const std::uint8_t*>(text.data()), text.size()), PhotoRejected);
    CHECK(svc.state()["ancho"] == 60);

    svc.remove();
    CHECK(svc.state()["existe"] == false);
    CHECK_FALSE(fs::exists(tmp.path / "logo" / "logo.png"));
    svc.remove();  // sin logo no falla
}

TEST_CASE("Logo: rutas HTTP de subida, consulta, imagen y borrado") {
    Dir tmp("wcat_logo_http");
    fs::create_directories(tmp.path / "web");
    std::ofstream(tmp.path / "web" / "index.html") << "x";
    LogoService svc(tmp.path / "logo");
    HttpServer server(tmp.path / "web");
    register_logo_routes(server.raw(), svc);
    const int port = server.start();
    httplib::Client cli("127.0.0.1", port);

    CHECK(cli.Get("/media/logo")->status == 404);
    CHECK(Json::parse(cli.Get("/api/ajustes/logo")->body)["existe"] == false);

    auto none = cli.Post("/api/ajustes/logo", "", "text/plain");
    REQUIRE(none);
    CHECK(none->status == 400);

    const Bytes text(10, 'x');
    auto bad = cli.Post("/api/ajustes/logo", httplib::UploadFormDataItems{
        {"archivo", std::string(text.begin(), text.end()), "logo.png", "image/png"}});
    REQUIRE(bad);
    CHECK(bad->status == 400);
    CHECK(bad->body.find("PNG o JPEG") != std::string::npos);

    const Bytes png = alpha_png(40, 20);
    auto ok = cli.Post("/api/ajustes/logo", httplib::UploadFormDataItems{
        {"archivo", std::string(png.begin(), png.end()), "logo.png", "image/png"}});
    REQUIRE(ok);
    CHECK(ok->status == 200);
    CHECK(Json::parse(ok->body)["existe"] == true);

    auto img = cli.Get("/media/logo");
    REQUIRE(img);
    CHECK(img->status == 200);
    CHECK(img->get_header_value("Content-Type") == "image/png");

    auto del = cli.Delete("/api/ajustes/logo");
    REQUIRE(del);
    CHECK(Json::parse(del->body)["existe"] == false);
    CHECK(cli.Get("/media/logo")->status == 404);
    server.stop();
}
