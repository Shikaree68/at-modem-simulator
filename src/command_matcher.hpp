#pragma once

#include <string_view>
#include <vector>
#include <string>

class CommandMatcher {
public:
    static constexpr std::string_view default_error { "ERROR\r\n" };

public:
    void AddRule(std::string pattern, std::string answer);
    void ClearRules();
    std::string Match(const std::string& incoming) const;

private:
    std::vector<std::pair<std::string, std::string>> rules_;

private:
    bool MatchPattern(std::string_view str, std::string_view pattern) const;
    bool MatchCharClass(char c, std::string_view class_content) const;
}; 