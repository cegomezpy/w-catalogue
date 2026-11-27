#include "houses/house_draft_service.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>

#include "domain/errors.hpp"

namespace wcatalog {

namespace {

std::string iso_utc(std::chrono::system_clock::time_point tp) {
    const std::time_t t = std::chrono::system_clock::to_time_t(tp);
    std::tm tm{};
    gmtime_s(&tm, &t);
    std::ostringstream os;
    os << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return os.str();
}

}  // namespace

HouseDraftService::HouseDraftService(Database& db, SettingsService* settings, Clock clock)
    : db_(db), settings_(settings), clock_(std::move(clock)) {
    if (!clock_) clock_ = [] { return std::chrono::system_clock::now(); };
}

bool HouseDraftService::valid_key(const std::string& key) {
    if (key == "nueva") return true;
    if (key.rfind("casa:", 0) != 0 || key.size() == 5 || key.size() > 5 + 18) return false;
    for (std::size_t i = 5; i < key.size(); ++i) {
        if (key[i] < '0' || key[i] > '9') return false;
    }
    return true;
}

std::string HouseDraftService::now_iso() const { return iso_utc(clock_()); }

// El formato ISO-8601 en UTC se ordena como texto.
std::string HouseDraftService::cutoff_iso() const { return iso_utc(clock_() - lifetime()); }

std::chrono::hours HouseDraftService::lifetime() const {
    int h = kDefaultHours;
    if (settings_) {
        try {
            h = std::stoi(settings_->value("general.borradorHoras"));
        } catch (const std::exception&) {
            h = kDefaultHours;
        }
    }
    return std::chrono::hours(h < 1 ? kDefaultHours : h);
}

Json HouseDraftService::list() {
    purge_expired();
    Json out = Json::array();
    Statement st = db_.prepare("SELECT clave, datos, modificado FROM casa_borrador ORDER BY modificado DESC, clave");
    while (st.step()) {
        Json datos = Json::parse(st.column_text(1), nullptr, false);
        std::string title;
        if (datos.is_object() && datos.contains("f") && datos["f"].is_object() && datos["f"].contains("titulo") &&
            datos["f"]["titulo"].is_string()) {
            title = datos["f"]["titulo"].get<std::string>();
        }
        out.push_back(Json{{"clave", st.column_text(0)}, {"titulo", title}, {"modificado", st.column_text(2)}});
    }
    return out;
}

Json HouseDraftService::get(const std::string& key) {
    if (!valid_key(key)) throw ValidationFailed({{"clave", "La clave del borrador no es válida"}});
    std::string datos, modificado;
    {
        Statement st = db_.prepare("SELECT datos, modificado FROM casa_borrador WHERE clave = ?");
        st.bind(1, key);
        if (!st.step()) return nullptr;
        datos = st.column_text(0);
        modificado = st.column_text(1);
    }
    if (modificado < cutoff_iso()) {
        remove(key);
        return nullptr;
    }
    Json parsed = Json::parse(datos, nullptr, false);
    if (parsed.is_discarded() || !parsed.is_object()) {
        remove(key);
        return nullptr;
    }
    return Json{{"datos", parsed}, {"modificado", modificado}};
}

void HouseDraftService::put(const std::string& key, const Json& datos) {
    if (!valid_key(key)) throw ValidationFailed({{"clave", "La clave del borrador no es válida"}});
    if (!datos.is_object()) throw ValidationFailed({{"datos", "Los datos del borrador deben ser un objeto"}});
    const std::string text = datos.dump();
    if (text.size() > kMaxBytes) throw ValidationFailed({{"datos", "El borrador es demasiado grande"}});

    purge_expired();
    Statement st = db_.prepare(
        "INSERT INTO casa_borrador (clave, datos, modificado) VALUES (?, ?, ?) "
        "ON CONFLICT (clave) DO UPDATE SET datos = excluded.datos, modificado = excluded.modificado");
    st.bind(1, key).bind(2, text).bind(3, now_iso());
    st.step();
}

void HouseDraftService::remove(const std::string& key) {
    Statement st = db_.prepare("DELETE FROM casa_borrador WHERE clave = ?");
    st.bind(1, key);
    st.step();
}

int HouseDraftService::purge_expired() {
    Statement st = db_.prepare("DELETE FROM casa_borrador WHERE modificado < ?");
    st.bind(1, cutoff_iso());
    st.step();
    return static_cast<int>(db_.changes());
}

}  // namespace wcatalog
