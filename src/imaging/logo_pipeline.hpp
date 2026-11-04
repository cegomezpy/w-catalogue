#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "imaging/photo_pipeline.hpp"

namespace wcatalog {

constexpr std::size_t kLogoMaxBytes = 5u * 1024 * 1024;
constexpr int kLogoMaxSide = 800;

struct ProcessedLogo {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> png;  // RGBA, lado mayor <= 800 px, conserva la transparencia
};

// Valida (PNG o JPEG, hasta 5 MB), decodifica y reduce el logo sin ampliarlo, conservando el alfa.
// Siempre devuelve PNG. Lanza PhotoRejected (mensaje para el usuario) si no es admisible.
ProcessedLogo process_logo(const std::uint8_t* data, std::size_t size);

}  // namespace wcatalog
