#include "settings/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>

namespace wcatalog {

namespace {

// ---- colores ----
// Las operaciones siguen el mismo orden que web/js/contraste.js para que los dos den el mismo resultado.

using Rgb = std::array<int, 3>;

constexpr const char* kLight = "#FFFFFF";
constexpr const char* kDark = "#1B1B1F";
constexpr const char* kBlack = "#000000";
constexpr double kMinText = 4.5;    // texto normal
constexpr double kMinAccent = 3.0;  // texto grande (títulos, precio, valores de datos)
constexpr int kSearchSteps = 16;

Rgb parse_hex(const std::string& hex) {
    Rgb rgb{0, 0, 0};
    if (hex.size() != 7 || hex[0] != '#') return rgb;
    for (int i = 0; i < 3; ++i) rgb[i] = static_cast<int>(std::strtol(hex.substr(1 + 2 * i, 2).c_str(), nullptr, 16));
    return rgb;
}

std::string to_hex(const Rgb& rgb) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "#%02X%02X%02X", rgb[0], rgb[1], rgb[2]);
    return buf;
}

double linear(int channel) {
    const double c = channel / 255.0;
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

struct Hsl {
    double h, s, l;
};

Hsl to_hsl(const Rgb& rgb) {
    const double r = rgb[0] / 255.0, g = rgb[1] / 255.0, b = rgb[2] / 255.0;
    const double max = std::max({r, g, b}), min = std::min({r, g, b}), d = max - min, l = (max + min) / 2;
    if (d == 0) return {0, 0, l};
    const double s = d / (1 - std::fabs(2 * l - 1));
    double h;
    if (max == r) h = 60 * std::fmod((g - b) / d, 6.0);
    else if (max == g) h = 60 * ((b - r) / d + 2);
    else h = 60 * ((r - g) / d + 4);
    if (h < 0) h += 360;
    return {h, s, l};
}

std::string from_hsl(double h, double s, double l) {
    const double c = (1 - std::fabs(2 * l - 1)) * s, hp = h / 60, x = c * (1 - std::fabs(std::fmod(hp, 2.0) - 1)),
                 m = l - c / 2;
    std::array<double, 3> v;
    if (hp < 1) v = {c, x, 0};
    else if (hp < 2) v = {x, c, 0};
    else if (hp < 3) v = {0, c, x};
    else if (hp < 4) v = {0, x, c};
    else if (hp < 5) v = {x, 0, c};
    else v = {c, 0, x};
    Rgb rgb;
    for (int i = 0; i < 3; ++i) rgb[i] = static_cast<int>(std::min(255.0, std::max(0.0, std::round((v[i] + m) * 255))));
    return to_hex(rgb);
}

std::string css_escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        if (c == '\n' || c == '\r') continue;
        out += c;
    }
    return out;
}

// Familia vigente para un rol: la elegida si existe; si no, la de por defecto.
std::string resolve_family(const SettingsService& settings, const FontLibrary& fonts, const char* key) {
    std::string family = settings.value(key);
    if (!fonts.family_exists(family)) family = SettingsService::default_value(key);
    return family;
}

std::string generic_for(const FontLibrary& fonts, const std::string& family) {
    auto vs = fonts.family_variants(family);
    return vs.empty() ? "sans-serif" : vs.front().generic;
}

}  // namespace

double luminance(const std::string& hex) {
    const Rgb rgb = parse_hex(hex);
    return 0.2126 * linear(rgb[0]) + 0.7152 * linear(rgb[1]) + 0.0722 * linear(rgb[2]);
}

double contrast(const std::string& a, const std::string& b) {
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

std::string on_color(const std::string& background) {
    const double light = contrast(background, kLight), dark = contrast(background, kDark);
    if (light >= dark) return light >= kMinText ? kLight : kBlack;
    return dark >= kMinText ? kDark : kBlack;
}

std::string accent_text(const std::string& accent, const std::string& background) {
    const std::string own = to_hex(parse_hex(accent));
    if (contrast(own, background) >= kMinAccent) return own;
    // Con H y S fijos, la luminancia crece con L: la bisección busca el primer L que llega a 3:1 camino
    // del extremo (blanco o negro) que más contrasta con el fondo. Se evalúa el color ya redondeado.
    const Hsl hsl = to_hsl(parse_hex(own));
    const bool dark_background = contrast(background, kLight) > contrast(background, kBlack);
    double fails = hsl.l, passes = dark_background ? 1 : 0;
    for (int i = 0; i < kSearchSteps; ++i) {
        const double mid = (fails + passes) / 2;
        if (contrast(from_hsl(hsl.h, hsl.s, mid), background) >= kMinAccent) passes = mid;
        else fails = mid;
    }
    const std::string adjusted = from_hsl(hsl.h, hsl.s, passes);
    return contrast(adjusted, background) >= kMinAccent ? adjusted : on_color(background);
}

std::vector<FontVariant> theme_font_variants(const SettingsService& settings, const FontLibrary& fonts) {
    const std::string titles = resolve_family(settings, fonts, SettingsService::kFuenteTitulos);
    const std::string text = resolve_family(settings, fonts, SettingsService::kFuenteTexto);
    std::vector<FontVariant> out;
    std::set<std::string> done;
    for (const std::string& family : {titles, text}) {
        if (!done.insert(family).second) continue;
        for (const FontVariant& v : fonts.family_variants(family)) out.push_back(v);
    }
    return out;
}

std::string build_theme_css(const SettingsService& settings, const FontLibrary& fonts,
                            const std::string& font_base_url, bool origin_subdirs) {
    const std::string titles = resolve_family(settings, fonts, SettingsService::kFuenteTitulos);
    const std::string text = resolve_family(settings, fonts, SettingsService::kFuenteTexto);

    std::ostringstream css;
    css << "/* Tema de WCatalog (generado) */\n";

    std::set<std::string> done;
    for (const std::string& family : {titles, text}) {
        if (!done.insert(family).second) continue;
        for (const FontVariant& v : fonts.family_variants(family)) {
            std::string url = font_base_url;
            if (origin_subdirs) url += v.origin == "incluida" ? "incluidas/" : "importadas/";
            url += v.file;
            css << "@font-face {\n"
                << "  font-family: \"" << css_escape(family) << "\";\n"
                << "  src: url(\"" << css_escape(url) << "\") format(\"" << (v.format == "otf" ? "opentype" : "truetype")
                << "\");\n"
                << "  font-weight: " << v.weight << ";\n"
                << "  font-style: " << v.style << ";\n"
                << "  font-display: block;\n"
                << "}\n";
        }
    }

    const std::string primary = settings.value("tema.colorPrimario");
    const std::string secondary = settings.value("tema.colorSecundario");
    const std::string tertiary = settings.value("tema.colorTerciario");
    css << ":root {\n"
        << "  --color-primario: " << primary << ";\n"
        << "  --color-secundario: " << secondary << ";\n"
        << "  --color-terciario: " << tertiary << ";\n"
        << "  --color-sobre-primario: " << on_color(primary) << ";\n"
        << "  --color-sobre-secundario: " << on_color(secondary) << ";\n"
        << "  --color-sobre-terciario: " << on_color(tertiary) << ";\n"
        << "  --color-primario-texto: " << accent_text(primary, tertiary) << ";\n"
        << "  --color-secundario-texto: " << accent_text(secondary, tertiary) << ";\n"
        << "  --fuente-titulos: \"" << css_escape(titles) << "\", " << generic_for(fonts, titles) << ";\n"
        << "  --fuente-texto: \"" << css_escape(text) << "\", " << generic_for(fonts, text) << ";\n"
        << "}\n";
    return css.str();
}

}  // namespace wcatalog
