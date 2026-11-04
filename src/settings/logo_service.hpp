#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>

#include "http/json_response.hpp"
#include "imaging/logo_pipeline.hpp"

namespace wcatalog {

// Logo único del negocio: un PNG en data/logo/logo.png.
class LogoService {
public:
    explicit LogoService(std::filesystem::path logo_dir);

    // Procesa y guarda el logo, sustituyendo al anterior. PhotoRejected si no es admisible
    // (en ese caso el logo anterior se conserva). Devuelve el estado.
    Json save(const std::uint8_t* data, std::size_t size);

    // Borra el archivo. No falla si no hay logo.
    void remove();

    // {existe, ancho, alto, version}; sin logo: {existe: false}.
    Json state() const;

    // Ruta del archivo, o vacía si no hay logo.
    std::filesystem::path file() const;

    static constexpr const char* kFileName = "logo.png";

private:
    std::filesystem::path dir_;
};

}  // namespace wcatalog
