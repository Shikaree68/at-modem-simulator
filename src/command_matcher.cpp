#include "command_matcher.hpp"
#include <string>
#include <string_view>

void CommandMatcher::AddRule(std::string pattern, std::string answer) {
    rules_.emplace_back(std::move(pattern), std::move(answer));
}
void CommandMatcher::ClearRules() {
    rules_.clear();
}
std::string CommandMatcher::Match(const std::string& incoming) const {
    for (const auto& [pattern, answer] : rules_) {
        if (MatchPattern(incoming, pattern)) {
            return answer;
        }
    }
    return std::string(default_error);
}
bool CommandMatcher::MatchPattern(std::string_view str, std::string_view pattern) const {
    if (pattern.empty()) {
        return str.empty();
    } 
    if (pattern.front() == '[') {
        auto close_idx { pattern.find(']') };
        if (close_idx == std::string::npos) {
            return false;
        }
        auto class_content { pattern.substr(1, close_idx - 1) };
        auto remaining_pattern { pattern.substr(close_idx + 1) };
        if (!str.empty() && MatchCharClass(str.front(), class_content)) {
            return MatchPattern(str.substr(1), remaining_pattern);
        }
        return false;
    }
    if (pattern.front() == '*') {
        if (MatchPattern(str, pattern.substr(1))) {
            return true;
        }
        if (!str.empty() && MatchPattern(str.substr(1), pattern)) {
            return true;
        }
        return false;
    }
    if (!str.empty() && (pattern[0] == '.' || pattern[0] == str[0])) {
        return MatchPattern(str.substr(1), pattern.substr(1));
    }
    return false;
}
bool CommandMatcher::MatchCharClass(char c, std::string_view class_content) const {
    return class_content.find(c) != std::string_view::npos;
}
