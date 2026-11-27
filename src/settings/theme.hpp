#pragma once

#include <string>
#include <vector>

#include "fonts/font_library.hpp"
#include "settings/settings_service.hpp"

namespace wcatalog {

// Genera la hoja CSS del tema a partir de los ajustes vigentes: variables de color y de
// fuente, y un @font-face por cada variante de las familias elegidas.
//
// font_base_url: prefijo de las URL de los archivos de fuente (p. ej. "/media/fuentes/" para
// la vista previa o "assets/fuentes/" para la exportación).
// origin_subdirs: true -> {base}incluidas/{archivo} y {base}importadas/{archivo};
//                 false -> {base}{archivo}.
// Si una familia elegida ya no existe, se usa la fuente por defecto.
// Variantes de fuente que usa el tema (las familias elegidas para títulos y texto, sin repetir).
std::vector<FontVariant> theme_font_variants(const SettingsService& settings, const FontLibrary& fonts);

std::string build_theme_css(const SettingsService& settings, const FontLibrary& fonts,
                            const std::string& font_base_url, bool origin_subdirs = true);

// Contraste de color según WCAG 2.x. Los colores son "#RRGGBB" y los resultados se devuelven en
// mayúsculas. web/js/contraste.js repite este cálculo para la vista previa de Ajustes; los dos se
// comprueban con tests/fixtures/contraste.json.
double luminance(const std::string& hex);
double contrast(const std::string& a, const std::string& b);

// Color de texto legible sobre `background`: el de más contraste entre #FFFFFF y #1B1B1F o, si ninguno
// llega a 4.5:1, #000000 (que en ese caso siempre llega).
std::string on_color(const std::string& background);

// Color con el que se escribe `accent` como texto grande sobre `background`: el propio acento si llega a
// 3:1; si no, el mismo tono y saturación con la luminosidad más cercana a la original que llegue a 3:1
// (más oscura sobre un fondo claro, más clara sobre uno oscuro). Si no se encuentra, on_color(background).
std::string accent_text(const std::string& accent, const std::string& background);

}  // namespace wcatalog
