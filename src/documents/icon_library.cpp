#include "documents/icon_library.hpp"

#include <fstream>
#include <regex>
#include <sstream>

#include "houses/feature.hpp"

namespace fs = std::filesystem;

namespace wcatalog {

std::string clean_inline_svg(const std::string& file_text) {
    static const std::regex comment(R"(<!--[\s\S]*?-->)");
    static const std::regex root_attrs(R"re(\s(?:width|height|class|aria-hidden)="[^"]*")re");
    static const std::regex spaces(R"(\s+)");
    static const std::regex between_tags(R"(>\s+<)");
    static const std::regex before_close(R"(\s+(/?>))");

    const std::string text = std::regex_replace(file_text, comment, "");
    const std::size_t start = text.find("<svg");
    const std::size_t end = text.rfind("</svg>");
    if (start == std::string::npos || end == std::string::npos || end < start) return "";
    const std::size_t open_end = text.find('>', start);
    if (open_end == std::string::npos || open_end > end) return "";

    // solo la etiqueta raíz pierde width/height: dentro hay elementos (rect...) que los necesitan
    std::string open = std::regex_replace(text.substr(start + 4, open_end - start - 4), root_attrs, "");
    std::string svg = "<svg class=\"icono\" aria-hidden=\"true\"" + open + text.substr(open_end, end + 6 - open_end);
    svg = std::regex_replace(svg, spaces, " ");
    svg = std::regex_replace(svg, before_close, "$1");
    return std::regex_replace(svg, between_tags, "><");
}

IconLibrary::IconLibrary(fs::path icons_dir) : dir_(std::move(icons_dir)) {}

std::string IconLibrary::svg(const std::string& name) const {
    if (name.empty() || !icon_name_ok(name)) return "";
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = cache_.find(name);
    if (it != cache_.end()) return it->second;

    std::string out;
    std::ifstream in(dir_ / fs::u8path(name + ".svg"), std::ios::binary);
    if (in) {
        std::ostringstream os;
        os << in.rdbuf();
        out = clean_inline_svg(os.str());
    }
    cache_.emplace(name, out);
    return out;
}

}  // namespace wcatalog
