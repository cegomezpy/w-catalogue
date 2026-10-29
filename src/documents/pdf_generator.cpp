#include "documents/pdf_generator.hpp"

#include <windows.h>

#include <chrono>
#include <cstdio>
#include <cwchar>
#include <fstream>
#include <mutex>

#include "runtime/edge_launcher.hpp"
#include "runtime/log.hpp"
#include "runtime/paths.hpp"

namespace fs = std::filesystem;

namespace wcatalog {

namespace {

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

bool starts_with_pdf_header(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    char head[4] = {};
    in.read(head, 4);
    return in.gcount() == 4 && head[0] == '%' && head[1] == 'P' && head[2] == 'D' && head[3] == 'F';
}

bool is_valid_pdf(const fs::path& file) {
    std::error_code ec;
    return fs::is_regular_file(file, ec) && fs::file_size(file, ec) > 0 && starts_with_pdf_header(file);
}

// Código con el que sale Edge cuando otro proceso de Edge ya usa el mismo perfil: le pasa el trabajo y sale.
constexpr DWORD kEdgeProfileInUse = 21;

// Trabajo de Windows con Edge y todos los procesos que lance. Edge puede relanzarse a sí mismo: el primer
// proceso sale enseguida y el que imprime sigue vivo, así que se espera a que el trabajo quede vacío,
// avisado por el puerto de finalización. Al cerrarse, mata lo que quede (KILL_ON_JOB_CLOSE).
struct EdgeJob {
    HANDLE job = nullptr;
    HANDLE port = nullptr;

    ~EdgeJob() {
        if (job) CloseHandle(job);
        if (port) CloseHandle(port);
    }

    // false si no se pudo crear el trabajo o su puerto; GetLastError() dice por qué
    bool create() {
        job = CreateJobObjectW(nullptr, nullptr);
        if (!job) return false;
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) return false;
        port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 1);
        if (!port) return false;
        JOBOBJECT_ASSOCIATE_COMPLETION_PORT assoc{};
        assoc.CompletionKey = job;
        assoc.CompletionPort = port;
        return SetInformationJobObject(job, JobObjectAssociateCompletionPortInformation, &assoc, sizeof(assoc));
    }

    // true cuando ya no queda ningún proceso en el trabajo; false si se agota el tiempo.
    bool wait_empty(DWORD ms) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        for (;;) {
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
            DWORD message = 0;
            ULONG_PTR key = 0;
            LPOVERLAPPED data = nullptr;
            if (!GetQueuedCompletionStatus(port, &message, &key, &data, left > 0 ? static_cast<DWORD>(left) : 0)) return false;
            if (key == reinterpret_cast<ULONG_PTR>(job) && message == JOB_OBJECT_MSG_ACTIVE_PROCESS_ZERO) return true;
        }
    }

    // Procesos que han pasado por el trabajo; más de uno indica que Edge se relanzó o abrió procesos hijos.
    DWORD total_processes() const {
        JOBOBJECT_BASIC_ACCOUNTING_INFORMATION info{};
        if (!QueryInformationJobObject(job, JobObjectBasicAccountingInformation, &info, sizeof(info), nullptr)) return 0;
        return info.TotalProcesses;
    }
};

// Copia del entorno actual sin la variable `name` (sin distinguir mayúsculas), en el formato de
// CreateProcessW con CREATE_UNICODE_ENVIRONMENT. Vacía si no se pudo leer el entorno.
std::wstring environment_without(const std::wstring& name, std::wstring& removed_value) {
    wchar_t* env = GetEnvironmentStringsW();
    if (!env) return {};
    std::wstring block;
    for (const wchar_t* p = env; *p; p += wcslen(p) + 1) {
        const std::wstring entry(p);
        if (entry.size() > name.size() && entry[name.size()] == L'=' &&
            CompareStringOrdinal(entry.c_str(), static_cast<int>(name.size()), name.c_str(), static_cast<int>(name.size()),
                                 TRUE) == CSTR_EQUAL) {
            removed_value = entry.substr(name.size() + 1);
            continue;
        }
        block += entry;
        block += L'\0';
    }
    FreeEnvironmentStringsW(env);
    if (block.empty()) block += L'\0';
    block += L'\0';
    return block;
}

// Una línea por intento: PDF <formato>: <ok|motivo> en <ms> ms, salida=<código>, procesos=<n>, html=<ruta>
void log_attempt(const fs::path& html, const PdfResult& r, std::chrono::steady_clock::time_point start,
                 const std::string& exit_code, DWORD processes) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    const std::string line = "PDF " + to_utf8(html.stem()) + ": " + (r.ok ? std::string("ok") : r.reason) + " en " +
                             std::to_string(ms) + " ms, salida=" + exit_code + ", procesos=" + std::to_string(processes) +
                             ", html=" + to_utf8(html);
    if (r.ok) log().info(line);
    else log().warn(line);
}

}  // namespace

std::string path_to_file_url(const fs::path& path) {
    const std::string utf8 = to_utf8(path.lexically_normal());
    std::string url = "file:///";
    for (unsigned char c : utf8) {
        if (c == '\\') {
            url += '/';
        } else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.' ||
                   c == '_' || c == '~' || c == '/' || c == ':') {
            url += static_cast<char>(c);
        } else {
            char buf[4];
            std::snprintf(buf, sizeof buf, "%%%02X", c);
            url += buf;
        }
    }
    return url;
}

EdgePdfGenerator::EdgePdfGenerator() : EdgePdfGenerator(Options{}) {}

EdgePdfGenerator::EdgePdfGenerator(Options options) : options_(std::move(options)) {
    if (!options_.find_edge) options_.find_edge = [] { return find_edge(); };
    if (options_.profile_dir.empty()) options_.profile_dir = edge_headless_profile_dir();
}

PdfResult EdgePdfGenerator::generate(const fs::path& html, const fs::path& pdf, int pages) {
    const auto start = std::chrono::steady_clock::now();
    PdfResult result;
    const std::optional<fs::path> edge = options_.find_edge();
    if (!edge) {
        result.reason = "edge_no_encontrado";
        result.message = "No se encontró Microsoft Edge en este equipo";
        log_attempt(html, result, start, "-", 0);
        return result;
    }

    std::error_code ec;
    fs::remove(pdf, ec);
    fs::create_directories(options_.profile_dir, ec);
    fs::create_directories(pdf.parent_path(), ec);

    std::wstring cmd;
    if (options_.command_override) {
        cmd = options_.command_override(*edge, html, pdf);
    } else {
        // --edge-skip-compat-layer-relaunch: que Edge no se relance para quitarse una capa de compatibilidad
        cmd = L"\"" + edge->wstring() + L"\" --headless --disable-gpu --no-first-run --no-default-browser-check "
              L"--no-pdf-header-footer --edge-skip-compat-layer-relaunch \"--user-data-dir=" +
              options_.profile_dir.wstring() + L"\" \"--print-to-pdf=" + pdf.wstring() + L"\" " +
              widen(path_to_file_url(html));
    }

    // Sin __COMPAT_LAYER (p. ej. DetectorsAppHealth al abrir la app desde el Explorador), que hace que Edge se relance
    std::wstring compat_layer;
    std::wstring env = environment_without(L"__COMPAT_LAYER", compat_layer);
    if (!compat_layer.empty()) {
        static std::once_flag logged;
        std::call_once(logged, [&] {
            log().info("PDF: se quita __COMPAT_LAYER=" + to_utf8(fs::path(compat_layer)) + " del entorno de Edge");
        });
    }

    EdgeJob job;
    bool in_job = job.create();
    if (!in_job) {
        log().warn("PDF: no se pudo crear el trabajo de Windows (error " + std::to_string(GetLastError()) +
                   "); se espera solo al primer proceso de Edge");
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    // suspendido hasta asignarlo al trabajo, para que sus procesos hijos queden dentro y no se pierda el aviso
    // de trabajo vacío
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT, env.empty() ? nullptr : env.data(),
                        nullptr, &si, &pi)) {
        result.reason = "fallo_edge";
        result.message = "No se pudo iniciar Edge (error " + std::to_string(GetLastError()) + ")";
        log_attempt(html, result, start, "-", 0);
        return result;
    }
    if (in_job && !AssignProcessToJobObject(job.job, pi.hProcess)) {
        log().warn("PDF: no se pudo asignar Edge al trabajo de Windows (error " + std::to_string(GetLastError()) +
                   "); se espera solo al primer proceso");
        in_job = false;
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);

    // El tiempo máximo cuenta para todo el árbol de procesos de Edge
    const int seconds = options_.base_timeout_seconds + options_.per_page_seconds * (pages > 0 ? pages : 1);
    const DWORD limit = static_cast<DWORD>(seconds) * 1000;
    const bool finished = in_job ? job.wait_empty(limit) : WaitForSingleObject(pi.hProcess, limit) != WAIT_TIMEOUT;
    const DWORD processes = in_job ? job.total_processes() : 1;  // fuera del trabajo solo se conoce el proceso lanzado
    if (!finished) {
        if (in_job) {
            TerminateJobObject(job.job, 1);
            job.wait_empty(5000);
        } else {
            TerminateProcess(pi.hProcess, 1);
            WaitForSingleObject(pi.hProcess, 5000);
        }
        CloseHandle(pi.hProcess);
        fs::remove(pdf, ec);
        result.reason = "tiempo_agotado";
        result.message = "Edge tardó más de " + std::to_string(seconds) + " segundos en generar el PDF";
        log_attempt(html, result, start, "-", processes);
        return result;
    }

    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    // El resultado lo decide el archivo; el código de salida solo explica un fallo
    if (is_valid_pdf(pdf)) {
        result.ok = true;
        if (code != 0) {
            log().warn("PDF " + to_utf8(html.stem()) + ": Edge terminó con el código " + std::to_string(code) +
                       ", pero el PDF es válido");
        }
    } else {
        fs::remove(pdf, ec);
        if (code == kEdgeProfileInUse) {
            result.reason = "perfil_en_uso";
            result.message = "Edge ya está en uso con el perfil de exportación; cierre otras exportaciones o reinicie la aplicación";
        } else if (code != 0) {
            result.reason = "fallo_edge";
            result.message = "Edge terminó con el código " + std::to_string(code);
        } else {
            result.reason = "fallo_edge";
            result.message = "Edge terminó, pero no produjo un PDF válido";
        }
    }
    log_attempt(html, result, start, std::to_string(code), processes);
    return result;
}

}  // namespace wcatalog
