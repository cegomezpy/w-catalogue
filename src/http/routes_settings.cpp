#include "http/routes_settings.hpp"

#include <fstream>
#include <sstream>

#include "http/guarded.hpp"
#include "http/json_response.hpp"

namespace wcatalog {

void register_settings_routes(httplib::Server& server, SettingsService& settings) {
    server.Get("/api/ajustes", [&settings](const httplib::Request&, httplib::Response& res) {
        send_json(res, settings.get());
    });

    server.Put("/api/ajustes", [&settings](const httplib::Request& req, httplib::Response& res) {
        Json body = Json::parse(req.body, nullptr, false);
        if (body.is_discarded()) {
            send_bad_request(res, "El cuerpo no es un JSON válido");
            return;
        }
        try {
            send_json(res, settings.update(body));
        } catch (const ValidationFailed& e) {
            send_validation_error(res, e.what(), e.fields);
        }
    });
}

void register_logo_routes(httplib::Server& server, LogoService& logo) {
    server.Get("/api/ajustes/logo", [&logo](const httplib::Request&, httplib::Response& res) {
        run_guarded(res, [&] { send_json(res, logo.state()); });
    });

    server.Post("/api/ajustes/logo", [&logo](const httplib::Request& req, httplib::Response& res) {
        if (!req.form.has_file("archivo")) {
            send_bad_request(res, "Falta el logo (campo \"archivo\")");
            return;
        }
        const httplib::FormData file = req.form.get_file("archivo");
        run_guarded(res, [&] {
            send_json(res, logo.save(reinterpret_cast<const std::uint8_t*>(file.content.data()), file.content.size()));
        });
    });

    server.Delete("/api/ajustes/logo", [&logo](const httplib::Request&, httplib::Response& res) {
        run_guarded(res, [&] {
            logo.remove();
            send_json(res, logo.state());
        });
    });

    server.Get("/media/logo", [&logo](const httplib::Request&, httplib::Response& res) {
        const std::filesystem::path p = logo.file();
        if (p.empty()) {
            res.status = 404;
            return;
        }
        std::ifstream in(p, std::ios::binary);
        std::ostringstream os;
        os << in.rdbuf();
        res.set_header("Cache-Control", "no-cache");
        res.set_content(os.str(), "image/png");
    });
}

}  // namespace wcatalog
