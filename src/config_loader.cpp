#include "config_loader.hpp"

void ConfigLoader::Load(std::istream& input, CommandMatcher& matcher) {
    matcher.ClearRules();

    std::string line;
    while (std::getline(input, line)) {
        if (line.empty() || line.front() == '#') { continue; }
        size_t sep { line.find('=') };
        if (sep != std::string::npos) {
            auto pattern { line.substr(0, sep) };
            auto answer { line.substr(sep + 1) };
            matcher.AddRule(std::move(pattern), std::move(answer));
        }
    }
}