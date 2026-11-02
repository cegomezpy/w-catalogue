#pragma once

#include <filesystem>
#include <map>
#include <mutex>
#include <string>

namespace wcatalog {

// Iconos SVG (Lucide, web/vendor/icons/) listos para incrustar en línea en los documentos. Se leen bajo demanda y
// se guardan en memoria. Cada SVG sale sin prólogo XML ni comentarios, sin width/height en la raíz (el tamaño lo
// pone el CSS: 1em) y con class="icono" aria-hidden="true"; el color llega por stroke="currentColor".
class IconLibrary {
public:
    explicit IconLibrary(std::filesystem::path icons_dir);

    // SVG del icono `name`, o "" si el nombre no es válido (ver icon_name_ok), está vacío o no existe el archivo.
    // El nombre solo elige un archivo de la carpeta: nunca llega al HTML texto del usuario.
    std::string svg(const std::string& name) const;

private:
    std::filesystem::path dir_;
    mutable std::mutex mutex_;
    mutable std::map<std::string, std::string> cache_;  // también guarda los "" de los que no existen
};

// Limpia el texto de un archivo SVG para incrustarlo (ver IconLibrary). "" si no contiene un <svg>.
std::string clean_inline_svg(const std::string& file_text);

}  // namespace wcatalog
