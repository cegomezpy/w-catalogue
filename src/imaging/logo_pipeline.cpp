#include "imaging/logo_pipeline.hpp"

#include <cstring>
#include <memory>

#include "stb_image.h"
#include "stb_image_resize2.h"
#include "stb_image_write.h"

namespace wcatalog {

namespace {

bool is_jpeg(const std::uint8_t* d, std::size_t n) { return n >= 3 && d[0] == 0xFF && d[1] == 0xD8 && d[2] == 0xFF; }

bool is_png(const std::uint8_t* d, std::size_t n) {
    static const std::uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    return n >= 8 && std::memcmp(d, sig, 8) == 0;
}

struct StbiFree {
    void operator()(unsigned char* p) const { stbi_image_free(p); }
};

const char* const kDamaged = "El archivo está dañado o incompleto y no se pudo leer.";

}  // namespace

ProcessedLogo process_logo(const std::uint8_t* data, std::size_t size) {
    if (!data || size == 0) throw PhotoRejected("El archivo está vacío.");
    if (size > kLogoMaxBytes) throw PhotoRejected("El logo supera el máximo de 5 MB.");
    if (!is_jpeg(data, size) && !is_png(data, size)) {
        throw PhotoRejected("Formato no admitido: el logo debe ser una imagen PNG o JPEG.");
    }

    int w = 0, h = 0, comp = 0;
    if (!stbi_info_from_memory(data, static_cast<int>(size), &w, &h, &comp) || w <= 0 || h <= 0) {
        throw PhotoRejected(kDamaged);
    }
    if (static_cast<long long>(w) * h > kPhotoMaxPixels) throw PhotoRejected("El logo supera el máximo de 60 megapíxeles.");

    std::unique_ptr<unsigned char, StbiFree> px(
        stbi_load_from_memory(data, static_cast<int>(size), &w, &h, &comp, 4));
    if (!px) throw PhotoRejected(kDamaged);

    int out_w = 0, out_h = 0;
    fit_within(w, h, kLogoMaxSide, out_w, out_h);

    std::vector<std::uint8_t> rgba;
    const unsigned char* src = px.get();
    if (out_w != w || out_h != h) {
        rgba.resize(std::size_t(out_w) * out_h * 4);
        if (!stbir_resize_uint8_linear(src, w, h, w * 4, rgba.data(), out_w, out_h, out_w * 4, STBIR_RGBA)) {
            throw std::runtime_error("No se pudo redimensionar el logo");
        }
        src = rgba.data();
    }

    ProcessedLogo result;
    result.width = out_w;
    result.height = out_h;
    auto sink = [](void* ctx, void* d, int n) {
        auto* b = static_cast<std::vector<std::uint8_t>*>(ctx);
        b->insert(b->end(), static_cast<std::uint8_t*>(d), static_cast<std::uint8_t*>(d) + n);
    };
    if (!stbi_write_png_to_func(sink, &result.png, out_w, out_h, 4, src, out_w * 4) || result.png.empty()) {
        throw std::runtime_error("No se pudo codificar el logo a PNG");
    }
    return result;
}

}  // namespace wcatalog
