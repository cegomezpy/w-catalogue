#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <string>

#include "db/database.hpp"
#include "http/json_response.hpp"
#include "settings/settings_service.hpp"

namespace wcatalog {

// Borrador del formulario de casa: uno para la casa nueva (`nueva`) y uno por casa (`casa:<id>`).
// Caduca a las 24 h de su última modificación; la caducidad se aplica al leer y al guardar.
class HouseDraftService {
public:
    using Clock = std::function<std::chrono::system_clock::time_point()>;

    static constexpr std::size_t kMaxBytes = 64 * 1024;
    static constexpr int kDefaultHours = 24;

    // `settings` (opcional) fija la vigencia con `general.borradorHoras`; sin él, 24 h.
    explicit HouseDraftService(Database& db, SettingsService* settings = nullptr, Clock clock = {});

    // Borradores vigentes, del más reciente al más antiguo: [{clave, titulo, modificado}].
    Json list();

    // {datos, modificado}, o null si no existe o caducó (en ese caso lo elimina).
    Json get(const std::string& key);

    // Guarda y renueva el plazo. ValidationFailed si la clave no es válida, `datos` no es un objeto o pesa más de 64 KB.
    void put(const std::string& key, const Json& datos);

    // Idempotente.
    void remove(const std::string& key);

    // Elimina todos los vencidos y devuelve cuántos.
    int purge_expired();

    static bool valid_key(const std::string& key);

private:
    std::string now_iso() const;
    std::string cutoff_iso() const;
    std::chrono::hours lifetime() const;

    Database& db_;
    SettingsService* settings_;
    Clock clock_;
};

}  // namespace wcatalog
