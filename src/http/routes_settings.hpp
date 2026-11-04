#pragma once

#include <httplib.h>

#include "settings/logo_service.hpp"
#include "settings/settings_service.hpp"

namespace wcatalog {

// GET/PUT /api/ajustes
void register_settings_routes(httplib::Server& server, SettingsService& settings);

// GET/POST/DELETE /api/ajustes/logo y GET /media/logo
void register_logo_routes(httplib::Server& server, LogoService& logo);

}  // namespace wcatalog
