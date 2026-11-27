#pragma once

#include <httplib.h>

#include "houses/house_draft_service.hpp"
#include "houses/house_service.hpp"

namespace wcatalog {

// GET/POST /api/casas, GET/PUT/DELETE /api/casas/{id}, POST /api/casas/previsualizar-badges
void register_house_routes(httplib::Server& server, HouseService& houses);

// GET /api/casas/borradores, GET/PUT/DELETE /api/casas/borrador/{clave}, con clave `nueva` o `casa:<id>`.
// Se registran antes que las rutas /api/casas/{id}.
void register_house_draft_routes(httplib::Server& server, HouseDraftService& drafts);

}  // namespace wcatalog
