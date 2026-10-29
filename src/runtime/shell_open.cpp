#include "runtime/shell_open.hpp"

#include <windows.h>

#include <shellapi.h>

#include <algorithm>
#include <cwctype>
#include <string>

#include "runtime/log.hpp"

namespace fs = std::filesystem;

namespace wcatalog {

namespace {

// El primer plano lo tiene la ventana de la app (Edge), no este proceso, así que Windows dejaría detrás de ella
// lo que se abra. Solo puede ceder el primer plano el proceso que dio la última entrada: una entrada de ratón
// nula (sin movimiento ni clic) convierte a este proceso en ese, y entonces cede el primer plano a cualquiera
// (no se sabe qué proceso abrirá la ruta). El permiso dura hasta la siguiente entrada del usuario.
void let_opened_window_come_forward() {
    INPUT input{};
    input.type = INPUT_MOUSE;
    SendInput(1, &input, sizeof(input));
    if (AllowSetForegroundWindow(ASFW_ANY)) {
        log().info("Abrir ruta: primer plano cedido");
    } else {
        log().warn("Abrir ruta: no se pudo ceder el primer plano (error " + std::to_string(GetLastError()) + ")");
    }
}

}  // namespace

bool open_path_in_shell(const fs::path& path) {
    std::error_code ec;
    const bool dir = fs::is_directory(path, ec);
    let_opened_window_come_forward();
    HINSTANCE rc = ShellExecuteW(nullptr, dir ? L"explore" : L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(rc) > 32;
}

bool is_path_within(const fs::path& base, const fs::path& path) {
    std::error_code ec;
    const fs::path b = fs::canonical(base, ec);
    if (ec) return false;
    const fs::path p = fs::canonical(path, ec);
    if (ec) return false;

    auto lower = [](std::wstring s) {
        std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
        return s;
    };
    auto bi = b.begin();
    auto pi = p.begin();
    for (; bi != b.end(); ++bi, ++pi) {
        if (pi == p.end() || lower(bi->wstring()) != lower(pi->wstring())) return false;
    }
    return true;
}

}  // namespace wcatalog
