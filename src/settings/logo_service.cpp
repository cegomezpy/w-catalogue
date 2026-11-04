#include "settings/logo_service.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

#include "runtime/paths.hpp"
#include "stb_image.h"

namespace fs = std::filesystem;

namespace wcatalog {

LogoService::LogoService(fs::path logo_dir) : dir_(std::move(logo_dir)) {}

fs::path LogoService::file() const {
    std::error_code ec;
    const fs::path p = dir_ / kFileName;
    return fs::is_regular_file(p, ec) ? p : fs::path();
}

Json LogoService::save(const std::uint8_t* data, std::size_t size) {
    const ProcessedLogo processed = process_logo(data, size);  // lanza antes de tocar nada

    std::error_code ec;
    fs::create_directories(dir_, ec);
    const fs::path tmp = dir_ / "logo.tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(processed.png.data()),
                  static_cast<std::streamsize>(processed.png.size()));
        if (!out) {
            fs::remove(tmp, ec);
            throw std::runtime_error("No se pudo guardar el logo en " + to_utf8(dir_));
        }
    }
    fs::rename(tmp, dir_ / kFileName, ec);  // reemplaza el anterior
    if (ec) {
        fs::remove(tmp, ec);
        throw std::runtime_error("No se pudo guardar el logo en " + to_utf8(dir_));
    }
    return state();
}

void LogoService::remove() {
    std::error_code ec;
    fs::remove(dir_ / kFileName, ec);
    fs::remove(dir_ / "logo.tmp", ec);
}

Json LogoService::state() const {
    const fs::path p = file();
    if (p.empty()) return Json{{"existe", false}};

    std::ifstream in(p, std::ios::binary);
    const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    int w = 0, h = 0, comp = 0;
    if (bytes.empty() ||
        !stbi_info_from_memory(reinterpret_cast<const unsigned char*>(bytes.data()), static_cast<int>(bytes.size()), &w,
                               &h, &comp)) {
        return Json{{"existe", false}};
    }
    std::error_code ec;
    const auto stamp = fs::last_write_time(p, ec).time_since_epoch().count();
    return Json{{"existe", true}, {"ancho", w}, {"alto", h}, {"version", std::to_string(stamp)}};
}

}  // namespace wcatalog
