#include "doctest.h"

#include <cstdlib>
#include <fstream>
#include <map>
#include <regex>

#include "document_env.hpp"
#include "documents/document_renderer.hpp"

namespace fs = std::filesystem;
using namespace wcatalog;
using namespace wcdoc;
using namespace photo_test;

namespace {

std::string render(DocEnv& e, std::int64_t doc_id, const char* format = "instagram-4x5",
                   RenderMode mode = RenderMode::Preview) {
    DocumentSnapshot snap = e.builder->snapshot(doc_id, mode);
    DocumentRenderer renderer(e.engine);
    std::string html = renderer.render(DocumentContextBuilder::for_format(snap.context, *e.formats.find(format)));
    // WCATALOG_DUMP_DIR: guarda el HTML de cada render para revisarlo a mano
    if (const char* dump = std::getenv("WCATALOG_DUMP_DIR")) {
        std::ofstream(fs::path(dump) / (std::to_string(doc_id) + "_" + format + "_" + e.dir.filename().string() + ".html"),
                      std::ios::binary)
            << html;
    }
    return html;
}

std::int64_t flyer_of(DocEnv& e, std::int64_t house_id) {
    return e.documents->create(Json{{"tipo", "flyer"}, {"casa_id", house_id}})["id"].get<std::int64_t>();
}

// Solo el cuerpo del documento: el CSS menciona clases y textos que no deben contar como contenido.
std::string body_of(const std::string& html) {
    const auto pos = html.find("</style>");
    return pos == std::string::npos ? html : html.substr(pos);
}

bool has(const std::string& html, const std::string& needle) { return html.find(needle) != std::string::npos; }

// Cada <section class="pagina ..."> del documento, en orden (la última llega hasta el final del HTML).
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

int count(const std::string& html, const std::string& needle) {
    int n = 0;
    for (std::size_t pos = html.find(needle); pos != std::string::npos; pos = html.find(needle, pos + needle.size())) ++n;
    return n;
}

// Contenedores sin nada dentro: señal de una sección que debía haberse omitido.
bool has_empty_block(const std::string& html) {
    // el bloque neutro de la foto es vacío a propósito
    static const std::regex empty_block(R"(<(div|p|ul|span|section|a) class="(?!foto-neutra)[^>]*>\s*</\1>)");
    std::smatch m;
    const std::string body = body_of(html);
    if (std::regex_search(body, m, empty_block)) {
        MESSAGE("bloque vacio: " << m.str());
        return true;
    }
    return false;
}

}  // namespace

TEST_CASE("render: flyer de casa minima, sin secciones vacias") {
    DocEnv e("wc_render_min");
    const auto h = e.house("Casa minima");
    const std::string html = render(e, flyer_of(e, h));
    CHECK(html.rfind("<!DOCTYPE html>", 0) == 0);  // el comentario inicial de _inicio.html no deja rastro
    CHECK(has(html, "<h1 class=\"titulo\">Casa minima</h1>"));
    CHECK(has(html, "foto-neutra"));
    CHECK(has(html, "<div class=\"precio\">Consultar</div>"));
    for (const char* absent : {"class=\"badges\"", "class=\"ubicacion\"", "class=\"pie contacto\"", "class=\"datos\"",
                               "class=\"texto\"", "class=\"descripcion\"", "class=\"etiquetas\"", "class=\"cabecera-catalogo\"",
                               "barra-pdf", "<img"}) {
        CHECK_MESSAGE(!has(body_of(html), absent), absent);
    }
    CHECK_FALSE(has_empty_block(html));
    CHECK(has(html, "@page { size: 1080px 1350px; margin: 0 }"));
    CHECK(has(html, "class=\"formato-instagram-4x5 modo-preview\""));
    CHECK(count(html, "class=\"pagina ") == 1);
    CHECK(count(html, "class=\"pagina casa\"") == 1);
    CHECK(has(html, "<div class=\"zona-fotos\" data-distribucion=\"una\">"));
}

TEST_CASE("render: precio oculto no deja ningun texto de precio") {
    DocEnv e("wc_render_hidden");
    const auto h = e.houses->create(Json{{"titulo", "Sin precio"}, {"sin_precio", "ocultar"}})["id"].get<std::int64_t>();
    const std::string html = render(e, flyer_of(e, h));
    CHECK_FALSE(has(html, "class=\"precio\""));
    CHECK_FALSE(has(html, "Consultar"));
    CHECK_FALSE(has_empty_block(html));
}

TEST_CASE("render: flyer completo con ubicacion, mapa, datos, contacto y fotos") {
    DocEnv e("wc_render_full");
    e.settings->update(Json{{"contacto", Json{{"nombre", "Ana"}, {"telefono", "+53 5555 5555"}}}});
    const auto h = e.houses->create(Json{{"titulo", "Casa en Miramar"},
                                         {"descripcion", "Amplia y luminosa."},
                                         {"operacion", "venta"},
                                         {"precio", 85000},
                                         {"moneda", "USD"},
                                         {"barrio", "Miramar"},
                                         {"lat", 23.1136},
                                         {"lon", -82.3666},
                                         {"cuartos", 3}})["id"].get<std::int64_t>();
    const auto photo = e.photo(h);
    const std::string html = render(e, flyer_of(e, h));
    CHECK(has(html, "<span class=\"etiqueta\">En venta</span>"));
    CHECK(has(html, "<div class=\"precio\">85,000 USD</div>"));
    CHECK(has(html, "<span class=\"direccion\">Miramar</span>"));
    CHECK(has(html, "href=\"https://www.google.com/maps?q=23.1136,-82.3666\""));
    CHECK(has(html, "<p class=\"descripcion\">Amplia y luminosa.</p>"));
    CHECK(has(html, "<span class=\"valor\">3</span><span class=\"etiqueta-dato\">Cuartos</span>"));
    CHECK(has(html, "<span class=\"nombre\">Ana</span>"));
    // cada dato y el contacto con su icono en línea, sin escapar
    CHECK(has(html, "<div class=\"dato\">" + e.icons.svg("bed-double") + "<span class=\"valor\">3</span>"));
    CHECK(has(html, "<span class=\"item telefono\">" + e.icons.svg("phone") + "<span>+53 5555 5555</span></span>"));
    CHECK(has(html, "<span class=\"lugar\">" + e.icons.svg("map-pin") + "<span class=\"direccion\">Miramar</span>"));
    CHECK_FALSE(has(html, "Tel. "));
    CHECK_FALSE(has(html, "&lt;svg"));
    CHECK(count(html, "class=\"pagina ") == 1);
    CHECK(has(html, "/media/fotos/" + std::to_string(h) + "/" + std::to_string(photo) + "_opt.jpg"));
    CHECK_FALSE(has(html, "foto-neutra\""));
    CHECK_FALSE(has_empty_block(html));
    // preview: sin la barra de PDF
    CHECK_FALSE(has(body_of(html), "Guardar como PDF"));
    // el CSS base y el del tema van dentro del HTML
    CHECK(has(html, "--color-primario: #1F3A5F"));
    CHECK(has(html, ".barra-pdf"));
    CHECK(has(html, "@media print"));
    CHECK(has(html, "font-family: \"Playfair Display\""));
}

TEST_CASE("render: 14 badges con maximo 8 muestran 8 y '+6'") {
    DocEnv e("wc_render_badges");
    Json values = Json::array();
    for (int i = 0; i < 14; ++i) {
        Feature f = e.features->create(Json{{"etiqueta", "Extra " + std::to_string(i)},
                                            {"categoria", "otra"},
                                            {"tipo", "bool"},
                                            {"badge", Json{{"visible", true}, {"rol", "secundario"}}}});
        values.push_back(Json{{"caracteristica_id", f.id}, {"valor", true}});
    }
    const auto h = e.houses->create(Json{{"titulo", "Casa"}, {"caracteristicas", values}})["id"].get<std::int64_t>();
    const auto id = flyer_of(e, h);
    e.documents->set_badges_mode(id, Json{{"modo", "recortar"}});  // el tope solo vale en "recortar"
    const std::string html = render(e, id, "instagram-4x5");
    CHECK(count(html, "class=\"badge secundario\"") == 8);
    CHECK(has(html, "<span class=\"badge mas\">+6</span>"));
    CHECK(count(html, "class=\"pagina casa\"") == 1);
}

TEST_CASE("render: el texto del usuario se escapa") {
    DocEnv e("wc_render_escape");
    const auto h = e.house("<script>alert(1)</script> & \"Casa\"", "<b>negrita</b>");
    const std::string html = render(e, flyer_of(e, h));
    CHECK_FALSE(has(html, "<script>alert"));
    CHECK(has(html, "&lt;script&gt;alert(1)&lt;/script&gt; &amp; &quot;Casa&quot;"));
    CHECK(has(html, "&lt;b&gt;negrita&lt;/b&gt;"));
}

TEST_CASE("render: catalogo con portada y una pagina por casa") {
    DocEnv e("wc_render_cat");
    const auto a = e.house("Casa A", "Descripcion A"), b = e.house("Casa B"), c = e.house("Casa C");
    const auto pa = e.photo(a);
    Json cat = e.documents->create(Json{{"tipo", "catalogo"},
                                        {"titulo", "Casas en La Habana"},
                                        {"descripcion", "Una seleccion"},
                                        {"casas", Json::array({Json{{"casa_id", c}}, Json{{"casa_id", a}, {"descripcion_corta", "Frente al mar"}}, Json{{"casa_id", b}}})}});
    const auto id = cat["id"].get<std::int64_t>();
    e.documents->set_cover_photo(id, Json{{"foto_id", pa}});

    const std::string html = render(e, id, "landscape-16x9");
    CHECK(count(html, "class=\"pagina portada\"") == 1);
    CHECK(count(html, "class=\"pagina casa\"") == 3);
    CHECK(has(html, "<h1 class=\"titulo\">Casas en La Habana</h1>"));
    CHECK(has(html, "<p class=\"descripcion\">Una seleccion</p>"));
    CHECK(has(html, "3 propiedades"));
    CHECK(has(html, "<p class=\"descripcion\">Frente al mar</p>"));
    // orden: C, A, B
    CHECK(html.find("Casa C") < html.find("Casa A"));
    CHECK(html.find("Casa A") < html.find("Casa B"));
    // la portada usa la foto elegida
    const std::string cover = "/media/fotos/" + std::to_string(a) + "/" + std::to_string(pa) + "_opt.jpg";
    const std::vector<std::string> pages = pages_of(html);
    REQUIRE(pages.size() == 4);
    CHECK(has(pages[0], "class=\"pagina portada\""));
    CHECK(has(pages[0], "<img src=\"" + cover + "\""));
    CHECK(has(html, "@page { size: 1920px 1080px; margin: 0 }"));
    CHECK_FALSE(has_empty_block(html));
}

TEST_CASE("render: catalogo sin portada ni descripcion usa el bloque neutro y omite el texto") {
    DocEnv e("wc_render_cat2");
    const auto a = e.house("Casa A");
    Json cat = e.catalog("Solo una", {a});
    const std::string html = render(e, cat["id"].get<std::int64_t>(), "movil-9x16");
    CHECK(has(html, "class=\"foto-neutra\""));
    CHECK(has(html, "1 propiedad<"));
    CHECK_FALSE(has(body_of(html), "propiedades"));
    CHECK_FALSE(has(body_of(html), "class=\"descripcion\""));
    CHECK_FALSE(has_empty_block(html));
}

TEST_CASE("render: cada pagina de casa del catalogo lleva el titulo del catalogo y 'n / total'") {
    DocEnv e("wc_render_cat_pages");
    const auto a = e.house("Casa A"), b = e.house("Casa B"), c = e.house("Casa C"), d = e.house("Casa D");
    Json cat = e.catalog("Casas en La Habana", {a, b, c, d});
    for (const char* format : {"instagram-4x5", "landscape-16x9", "movil-9x16"}) {
        INFO(format);
        const std::vector<std::string> pages = pages_of(render(e, cat["id"].get<std::int64_t>(), format));
        REQUIRE(pages.size() == 5);
        CHECK(has(pages[0], "class=\"pagina portada\""));
        CHECK_FALSE(has(pages[0], "cabecera-catalogo"));
        CHECK(has(pages[2], "Casa B"));
        CHECK(has(pages[2], "<span class=\"catalogo-titulo\">Casas en La Habana</span>"));
        CHECK(has(pages[2], "<span class=\"catalogo-pagina\">2 / 4</span>"));
        CHECK(has(pages[4], "<span class=\"catalogo-pagina\">4 / 4</span>"));
    }
    // un flyer no lleva cabecera de catálogo
    const std::string flyer = render(e, flyer_of(e, a));
    CHECK_FALSE(has(body_of(flyer), "cabecera-catalogo"));
}

TEST_CASE("render: la pagina de una casa con badges en el catalogo los muestra, con sus iconos") {
    DocEnv e("wc_render_cat_badges");
    Feature pool = e.features->create(Json{{"etiqueta", "Piscina"}, {"categoria", "espacios"}, {"tipo", "bool"},
                                           {"icono", "waves-ladder"}, {"badge", Json{{"visible", true}, {"rol", "primario"}}}});
    const auto plain = e.house("Sin badges");
    const auto h = e.houses->create(Json{{"titulo", "Con piscina"},
                                         {"caracteristicas", Json::array({Json{{"caracteristica_id", pool.id}, {"valor", true}}})}})["id"]
                       .get<std::int64_t>();
    Json cat = e.catalog("Cat", {plain, h});
    for (const char* format : {"instagram-4x5", "landscape-16x9", "movil-9x16"}) {
        INFO(format);
        const std::vector<std::string> pages = pages_of(render(e, cat["id"].get<std::int64_t>(), format));
        REQUIRE(pages.size() == 3);
        CHECK_FALSE(has(pages[1], "class=\"badges\""));
        CHECK(has(pages[2], "<div class=\"badges\" data-total=\"1\" data-modo=\"todos\">"));
        CHECK(has(pages[2], "<span class=\"badge primario\">" + e.icons.svg("waves-ladder") +
                                "<span class=\"texto-badge\">Piscina</span></span>"));
        // sin badges sobrantes, el "+N" queda oculto para que el script de encaje lo use si hace falta
        CHECK(has(pages[2], "<span class=\"badge mas\" hidden>+0</span>"));
    }
}

TEST_CASE("render: el script de encaje va en todas las paginas y el CSS tiene su respaldo") {
    DocEnv e("wc_render_encaje");
    const auto h = e.houses->create(Json{{"titulo", "Casa"}, {"descripcion", "Texto"}, {"barrio", "Miramar"}})["id"].get<std::int64_t>();
    const std::string html = render(e, flyer_of(e, h));
    const std::string body = body_of(html);
    // el script busca el área de la descripción por su clase: ningún otro elemento puede llevarla
    CHECK(count(body, "class=\"texto\"") == 1);
    CHECK(has(body, "<div class=\"texto\"><p class=\"descripcion\">Texto</p></div>"));
    CHECK(has(body, "<script>"));
    CHECK(has(body, "window.addEventListener('load', encajarTodo)"));
    CHECK(has(html, "data-lineas=\"6\""));
    CHECK(has(html, "-webkit-line-clamp: var(--lineas, 6)"));
    CHECK(has(html, "max-height: calc(var(--badges-filas)"));
    CHECK(has(html, ".encajado .badges { max-height: none; }"));
}

TEST_CASE("render: modo export incluye la barra Guardar como PDF y rutas relativas") {
    DocEnv e("wc_render_export");
    const auto h = e.house("Casa");
    e.photo(h);
    const std::string html = render(e, flyer_of(e, h), "instagram-4x5", RenderMode::Export);
    // clases separadas: con trim_blocks, un espacio tras %} desaparecía y quedaba "formato-instagram-4x5con-barra"
    CHECK(has(html, "<body class=\"formato-instagram-4x5 modo-export\">"));
    CHECK(has(html, "Guardar como PDF"));
    CHECK(has(html, "class=\"barra-pdf no-print\""));
    CHECK(has(html, "window.print()"));
    CHECK(has(html, "src=\"assets/fotos/"));
    CHECK(has(html, "url(\"assets/fuentes/"));
    CHECK_FALSE(has(html, "/media/"));
    CHECK_FALSE(has(html, "http://127.0.0.1"));
    CHECK_FALSE(has(html, "http://localhost"));
}

TEST_CASE("render: cada formato aplica su clase de composicion") {
    DocEnv e("wc_render_formats");
    const auto h = e.house("Casa");
    const auto id = flyer_of(e, h);
    CHECK(has(render(e, id, "instagram-4x5"), "class=\"formato-instagram-4x5 modo-preview\""));
    CHECK(has(render(e, id, "landscape-16x9"), "class=\"formato-landscape-16x9 modo-preview\""));
    const std::string mobile = render(e, id, "movil-9x16");
    CHECK(has(mobile, "class=\"formato-movil-9x16 modo-preview\""));
    CHECK(has(mobile, "width: 1080px; height: 1920px"));
}

TEST_CASE("render: ningun texto del documento tiene un color fijo ni se atenua con opacidad") {
    DocEnv e("wc_render_contraste");
    const auto h = e.house("Casa");
    const std::string html = render(e, flyer_of(e, h), "instagram-4x5", RenderMode::Export);
    const auto from = html.find("<style>"), to = html.find("</style>");
    REQUIRE(from != std::string::npos);
    REQUIRE(to != std::string::npos);
    // sin comentarios, que si no quedarían delante del selector
    const std::string css = std::regex_replace(html.substr(from, to - from), std::regex(R"(/\*[\s\S]*?\*/)"), "");

    // reglas sin llaves dentro (las de @media también salen, sin el @media)
    static const std::regex rule_re(R"(([^{}]+)\{([^{}]*)\})");
    static const std::regex fixed_color(R"((^|[\s;{])color:\s*(#fff\b|#ffffff\b|#1b1b1f\b))", std::regex::icase);
    std::map<std::string, std::string> rules;
    for (auto it = std::sregex_iterator(css.begin(), css.end(), rule_re); it != std::sregex_iterator(); ++it) {
        std::string selector = std::regex_replace((*it)[1].str(), std::regex(R"(^\s+|\s+$)"), "");
        const std::string body = (*it)[2].str();
        rules[selector] += body;
        // la barra "Guardar como PDF" es de pantalla y tiene un fondo oscuro fijo: su texto blanco no ignora el fondo
        if (selector.find(".barra-pdf") == 0 && selector != ".barra-pdf button") continue;
        INFO("regla: " << selector << " { " << body << " }");
        CHECK_FALSE(std::regex_search(body, fixed_color));
        CHECK(body.find("opacity:") == std::string::npos);
    }

    for (const char* rol : {"primario", "secundario", "terciario"}) {
        const std::string selector = std::string(".badge.") + rol;
        INFO(selector);
        REQUIRE(rules.count(selector) == 1);
        CHECK(has(rules[selector], std::string("color: var(--color-sobre-") + rol));
    }
    CHECK(has(rules[".badge.mas"], "color: var(--color-sobre-terciario"));
    CHECK(has(rules[".pagina"], "color: var(--color-sobre-terciario"));
}

// ---------- GET /render/{id}/{formato} ----------

#include <httplib.h>

#include "http/routes_documents.hpp"
#include "http/server.hpp"

namespace {

// Copia templates/ a una carpeta temporal para poder romperla sin tocar el original.
fs::path copy_templates(const fs::path& to) {
    fs::remove_all(to);
    fs::copy(fs::path(WCATALOG_SOURCE_DIR) / "templates", to, fs::copy_options::recursive);
    return to;
}

}  // namespace

TEST_CASE("GET /render: devuelve el HTML de la vista previa, sin cache, y valida el formato") {
    DocEnv e("wc_render_http");
    fs::create_directories(e.dir / "web");
    std::ofstream(e.dir / "web" / "index.html") << "<html></html>";
    const auto h = e.house("Casa en Miramar");
    const auto id = flyer_of(e, h);
    DocumentRenderer renderer(e.engine);
    HttpServer server(e.dir / "web");
    register_render_routes(server.raw(), *e.builder, renderer, e.formats);
    const int port = server.start();
    httplib::Client cli("127.0.0.1", port);

    auto ok = cli.Get("/render/" + std::to_string(id) + "/landscape-16x9");
    REQUIRE(ok);
    CHECK(ok->status == 200);
    CHECK(ok->get_header_value("Content-Type") == "text/html; charset=utf-8");
    CHECK(ok->get_header_value("Cache-Control") == "no-store");
    CHECK(has(ok->body, "Casa en Miramar"));
    CHECK(has(ok->body, "@page { size: 1920px 1080px; margin: 0 }"));

    auto bad_format = cli.Get("/render/" + std::to_string(id) + "/tiktok");
    REQUIRE(bad_format);
    CHECK(bad_format->status == 400);
    auto missing = cli.Get("/render/9999/instagram-4x5");
    REQUIRE(missing);
    CHECK(missing->status == 404);
    server.stop();
}

TEST_CASE("GET /render: una plantilla rota da un error claro con archivo y linea") {
    DocEnv e("wc_render_broken");
    fs::create_directories(e.dir / "web");
    std::ofstream(e.dir / "web" / "index.html") << "<html></html>";
    const fs::path tpl = copy_templates(e.dir / "templates");
    {
        std::ofstream out(tpl / "parciales" / "_precio.html", std::ios::binary | std::ios::trunc);
        out << "<div>\n{% if casa.precio_texto %}\n<b>{{ casa.precio_texto }}</b>\n";  // falta {% endif %}
    }
    TemplateEngine broken(tpl);
    const auto h = e.house("Casa");
    const auto id = flyer_of(e, h);
    DocumentRenderer renderer(broken);
    HttpServer server(e.dir / "web");
    register_render_routes(server.raw(), *e.builder, renderer, e.formats);
    const int port = server.start();
    httplib::Client cli("127.0.0.1", port);

    auto res = cli.Get("/render/" + std::to_string(id) + "/instagram-4x5");
    REQUIRE(res);
    CHECK(res->status == 500);
    CHECK(has(res->body, "No se pudo generar la vista previa"));
    CHECK(has(res->body, "parciales/_precio.html"));
    CHECK(has(res->body, "l\xC3\xADnea"));

    // el motor tambien lo informa directamente
    try {
        DocumentSnapshot snap = e.builder->snapshot(id, RenderMode::Preview);
        renderer.render(DocumentContextBuilder::for_format(snap.context, *e.formats.find("instagram-4x5")));
        FAIL("debia fallar");
    } catch (const TemplateError& err) {
        const std::string msg = err.what();
        CHECK(has(msg, "parciales/_precio.html"));
        CHECK(has(msg, "l\xC3\xADnea"));
    }
    server.stop();
}

TEST_CASE("GET /render: un error de datos en la plantilla tambien se informa") {
    DocEnv e("wc_render_baddata");
    const fs::path tpl = copy_templates(e.dir / "templates");
    {
        std::ofstream out(tpl / "flyer.html", std::ios::binary | std::ios::trunc);
        out << "<p>{{ variable_que_no_existe }}</p>\n";
    }
    TemplateEngine engine(tpl);
    const auto h = e.house("Casa");
    DocumentRenderer renderer(engine);
    DocumentSnapshot snap = e.builder->snapshot(flyer_of(e, h), RenderMode::Preview);
    try {
        renderer.render(DocumentContextBuilder::for_format(snap.context, *e.formats.find("instagram-4x5")));
        FAIL("debia fallar");
    } catch (const TemplateError& err) {
        CHECK(has(err.what(), "flyer.html"));
        CHECK(has(err.what(), "variable_que_no_existe"));
    }
}

TEST_CASE("render: 'Principal + 2' dibuja tres huecos con la foto principal primero y solo esas fotos") {
    DocEnv e("wc_render_slots");
    const auto h = e.house("Casa de fotos");
    std::vector<std::int64_t> ph;
    for (int i = 0; i < 6; ++i) ph.push_back(e.photo(h));
    const auto flyer = flyer_of(e, h);
    e.documents->set_house_photos(flyer, h, Json{{"distribucion", "principal-2"}, {"fotos", Json::array({ph[3], ph[0], ph[5]})}});
    const std::string html = body_of(render(e, flyer));
    const auto src = [&](std::int64_t id) { return "/media/fotos/" + std::to_string(h) + "/" + std::to_string(id) + "_opt.jpg"; };
    CHECK(has(html, "<div class=\"zona-fotos\" data-distribucion=\"principal-2\">"));
    CHECK(count(html, "<div class=\"hueco\">") == 3);
    CHECK(count(html, "<img ") == 3);
    CHECK_FALSE(has(html, "foto-neutra\""));
    const auto p0 = html.find(src(ph[3])), p1 = html.find(src(ph[0])), p2 = html.find(src(ph[5]));
    REQUIRE(p0 != std::string::npos);
    CHECK(p0 < p1);
    CHECK(p1 < p2);
    CHECK_FALSE(has(html, src(ph[1])));
    CHECK_FALSE(has_empty_block(html));
}

TEST_CASE("render: logo en el pie del flyer, solo logo sin contacto, y sin logo no aparece") {
    DocEnv e("wc_render_logo");
    const auto h = e.house("Casa con logo");
    const auto doc = flyer_of(e, h);
    CHECK_FALSE(has(body_of(render(e, doc)), "class=\"logo\""));
    CHECK_FALSE(has(body_of(render(e, doc)), "class=\"pie contacto\""));

    const Bytes png = alpha_png(800, 100);  // muy ancho
    e.logo->save(png.data(), png.size());
    // solo logo, sin datos de contacto: el pie aparece con el logo
    std::string html = body_of(render(e, doc));
    CHECK(has(html, "class=\"pie contacto\""));
    CHECK(has(html, "<img class=\"logo\" src=\"/media/logo?v="));
    CHECK(has(html, "width=\"800\" height=\"100\""));
    CHECK(count(html, "class=\"pagina ") == 1);

    // con contacto: logo antes del nombre
    e.settings->update(Json{{"contacto", Json{{"nombre", "Ana"}}}});
    html = body_of(render(e, doc));
    CHECK(html.find("class=\"logo\"") < html.find("class=\"nombre\""));
    CHECK(count(html, "class=\"pagina ") == 1);
}

TEST_CASE("render: la portada del catalogo muestra el logo y cada pagina de casa, el suyo en el pie") {
    DocEnv e("wc_render_logo_cat");
    const auto h = e.house("Casa");
    e.settings->update(Json{{"contacto", Json{{"nombre", "Ana"}}}});
    const Bytes png = alpha_png(100, 100);
    e.logo->save(png.data(), png.size());
    const auto cat = e.documents->create(Json{{"tipo", "catalogo"}, {"titulo", "Catalogo"}, {"casas", Json::array({Json{{"casa_id", h}}})}})["id"].get<std::int64_t>();
    const std::vector<std::string> pages = pages_of(body_of(render(e, cat)));
    REQUIRE(pages.size() == 2);
    CHECK(has(pages[0], "<div class=\"panel\">\n<img class=\"logo\""));
    CHECK(has(pages[1], "class=\"logo\""));
}

TEST_CASE("render: pagina de fotos de un catalogo de una casa, sin franja de datos, precio ni badges") {
    DocEnv e("wc_render_cc_fotos");
    const auto h = e.houses->create(Json{{"titulo", "Casa Grande"},
                                         {"precio", 85000},
                                         {"moneda", "USD"},
                                         {"cuartos", 3},
                                         {"descripcion", "Descripcion completa"}})["id"].get<std::int64_t>();
    for (int i = 0; i < 9; ++i) e.photo(h);
    const auto id = e.documents->create(Json{{"tipo", "catalogo_casa"}, {"casa_id", h}})["id"].get<std::int64_t>();
    for (const char* format : {"instagram-4x5", "landscape-16x9", "movil-9x16"}) {
        INFO(format);
        const std::vector<std::string> pages = pages_of(render(e, id, format));
        REQUIRE(pages.size() == 3);  // sin portada: solo las tres paginas de la casa
        // la ficha es completa
        CHECK(has(pages[0], "class=\"pagina casa\""));
        CHECK(has(pages[0], "class=\"datos\""));
        CHECK(has(pages[0], "85,000 USD"));
        CHECK(has(pages[0], "Descripcion completa"));
        // la pagina 2: titulo reducido, fotos y numeracion, sin precio, datos, badges ni descripcion
        CHECK(has(pages[1], "class=\"pagina casa-fotos\""));
        CHECK(has(pages[1], "<h1 class=\"titulo\">Casa Grande</h1>"));
        CHECK(has(pages[1], "data-distribucion=\"principal-3\""));
        CHECK(count(pages[1], "class=\"hueco\"") == 4);
        CHECK_FALSE(has(pages[1], "class=\"datos\""));
        CHECK_FALSE(has(pages[1], "class=\"precio\""));
        CHECK_FALSE(has(pages[1], "class=\"badges\""));
        CHECK_FALSE(has(pages[1], "class=\"descripcion\""));
        CHECK_FALSE(has(pages[1], "85,000"));
        // la ultima usa "Una foto"
        CHECK(has(pages[2], "data-distribucion=\"una\""));
        CHECK(count(pages[2], "class=\"hueco\"") == 1);
    }
}

TEST_CASE("render: catalogo de una casa con portada y tres paginas numera 'X de N' sin contar la portada") {
    DocEnv e("wc_render_cc_num");
    const auto h = e.house("Casa Grande");
    std::vector<std::int64_t> ph;
    for (int i = 0; i < 9; ++i) ph.push_back(e.photo(h));
    const auto id = e.documents->create(Json{{"tipo", "catalogo_casa"}, {"casa_id", h}})["id"].get<std::int64_t>();
    e.documents->set_cover_photo(id, Json{{"foto_id", ph[0]}});
    const std::vector<std::string> pages = pages_of(render(e, id));
    REQUIRE(pages.size() == 4);
    CHECK(has(pages[0], "class=\"pagina portada\""));
    CHECK_FALSE(has(pages[0], "catalogo-pagina"));
    CHECK_FALSE(has(pages[0], "propiedad"));
    CHECK(has(pages[1], "<span class=\"catalogo-pagina\">1 de 3</span>"));
    CHECK(has(pages[2], "<span class=\"catalogo-pagina\">2 de 3</span>"));
    CHECK(has(pages[3], "<span class=\"catalogo-pagina\">3 de 3</span>"));
    // el contexto: cada pagina de casa lleva su tipo
    const Json ctx = e.builder->snapshot(id, RenderMode::Preview).context;
    CHECK(ctx["documento"]["total_paginas"] == 3);
    CHECK(ctx["casas"][0]["tipo_pagina"] == "ficha");
    CHECK(ctx["casas"][2]["tipo_pagina"] == "fotos");
}

TEST_CASE("render: el pie de texto aparece en las paginas de fotos y no en la ficha") {
    DocEnv e("wc_render_cc_pie");
    const auto h = e.houses->create(Json{{"titulo", "Casa Grande"}})["id"].get<std::int64_t>();
    const auto p1 = e.photo(h);
    const auto p2 = e.photo(h);
    const auto id = e.documents->create(Json{{"tipo", "catalogo_casa"}, {"casa_id", h}})["id"].get<std::int64_t>();
    Json a = {{"distribucion", "una"}, {"fotos", Json::array({p1})}, {"pie", "Ficha no lleva pie"}};
    Json b = {{"distribucion", "una"}, {"fotos", Json::array({p2})}, {"pie", "Llame ya <b>"}};
    e.documents->set_pages(id, Json{{"paginas", Json::array({a, b})}});
    const std::vector<std::string> pages = pages_of(render(e, id, "instagram-4x5"));
    REQUIRE(pages.size() == 2);
    CHECK_FALSE(has(pages[0], "class=\"pie-texto\""));
    CHECK(has(pages[1], "<p class=\"pie-texto\">Llame ya &lt;b&gt;</p>"));
}
