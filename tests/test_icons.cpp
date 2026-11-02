#include "doctest.h"

#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>

#include "documents/icon_library.hpp"

namespace fs = std::filesystem;
using namespace wcatalog;

namespace {

const fs::path kIcons = fs::path(WCATALOG_SOURCE_DIR) / "web" / "vendor" / "icons";

std::string read_text(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

bool has(const std::string& s, const std::string& needle) { return s.find(needle) != std::string::npos; }

}  // namespace

TEST_CASE("iconos: cada icono que ofrece la app tiene su archivo en web/vendor/icons") {
    const std::string js = read_text(fs::path(WCATALOG_SOURCE_DIR) / "web" / "js" / "caracteristicas.js");
    std::smatch list;
    REQUIRE(std::regex_search(js, list, std::regex(R"(const ICONS = \[([^\]]*)\])")));
    const std::string items = list[1].str();
    static const std::regex name_re(R"('([a-z0-9-]+)')");
    int n = 0;
    for (std::sregex_iterator it(items.begin(), items.end(), name_re), end; it != end; ++it, ++n) {
        const std::string name = (*it)[1].str();
        CHECK_MESSAGE(fs::is_regular_file(kIcons / (name + ".svg")), name);
    }
    CHECK(n >= 40);
}

TEST_CASE("iconos: la biblioteca limpia el SVG para incrustarlo") {
    const fs::path dir = fs::temp_directory_path() / "wc_icons";
    fs::remove_all(dir);
    fs::create_directories(dir);
    std::ofstream(dir / "prueba.svg", std::ios::binary)
        << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!-- @license lucide-static - ISC -->\n"
           "<svg\n  class=\"lucide lucide-prueba\"\n  xmlns=\"http://www.w3.org/2000/svg\"\n  width=\"24\"\n  height=\"24\"\n"
           "  viewBox=\"0 0 24 24\"\n  stroke=\"currentColor\"\n>\n  <rect width=\"18\" height=\"18\" x=\"3\" y=\"4\" />\n"
           "  <path d=\"M16 2v4\" />\n</svg>\n";
    IconLibrary icons(dir);

    const std::string svg = icons.svg("prueba");
    CHECK(svg.rfind("<svg class=\"icono\" aria-hidden=\"true\" xmlns=\"http://www.w3.org/2000/svg\"", 0) == 0);
    CHECK_FALSE(has(svg, "<?xml"));
    CHECK_FALSE(has(svg, "<!--"));
    CHECK_FALSE(has(svg, "lucide"));
    CHECK_FALSE(has(svg, "width=\"24\""));
    CHECK_FALSE(has(svg, "height=\"24\""));
    CHECK(has(svg, "stroke=\"currentColor\""));
    // los elementos internos conservan sus medidas
    CHECK(has(svg, "<rect width=\"18\" height=\"18\" x=\"3\" y=\"4\"/>"));
    CHECK(svg.substr(svg.size() - 6) == "</svg>");
    CHECK_FALSE(has(svg, "\n"));

    // en memoria: ya no lee el disco
    fs::remove(dir / "prueba.svg");
    CHECK(icons.svg("prueba") == svg);

    // nombre inválido, vacío o inexistente: nada
    std::ofstream(dir.parent_path() / "x.svg", std::ios::binary) << "<svg></svg>";
    CHECK(icons.svg("../x").empty());
    CHECK(icons.svg("..\\x").empty());
    CHECK(icons.svg("").empty());
    CHECK(icons.svg("Piscina").empty());
    CHECK(icons.svg("no-existe").empty());
    CHECK(icons.svg(std::string(41, 'a')).empty());
    std::error_code ec;
    fs::remove(dir.parent_path() / "x.svg", ec);
    fs::remove_all(dir, ec);
}

TEST_CASE("iconos: un archivo sin <svg> no da nada") {
    CHECK(clean_inline_svg("hola").empty());
    CHECK(clean_inline_svg("<svg viewBox=\"0 0 1 1\">").empty());
}

TEST_CASE("iconos: los de Lucide vendorizados salen listos y con su color por currentColor") {
    IconLibrary icons(kIcons);
    for (const char* name : {"bed-double", "bath", "utensils", "layers", "ruler", "land-plot", "phone", "message-circle",
                             "mail", "globe", "at-sign", "thumbs-up", "map-pin", "droplet", "building"}) {
        const std::string svg = icons.svg(name);
        INFO(name);
        CHECK(svg.rfind("<svg class=\"icono\" aria-hidden=\"true\"", 0) == 0);
        CHECK(has(svg, "stroke=\"currentColor\""));
        CHECK_FALSE(has(svg, "width=\"24\""));
    }
}
