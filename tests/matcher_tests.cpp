#undef NDEBUG  // keep assertions active in Release builds as well
#include "../src/command_matcher.hpp"
#include "../src/config_loader.hpp"
#include <cassert>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>

void LoadConfigToMatcher(std::vector<std::string> str_array, CommandMatcher& matcher) {
    std::stringstream config;
    for (auto& str : str_array) {
        config << std::move(str) << '\n';
    }
    ConfigLoader::Load(config, matcher);
}


void TestExactMatch() {
    CommandMatcher matcher;
    LoadConfigToMatcher({
        "AT=OK",
        "ATI=Modem v1.0"
        },matcher);
    assert(matcher.Match("AT") == "OK");
    assert(matcher.Match("ATI") == "Modem v1.0");
    assert(matcher.Match("ATB") == CommandMatcher::default_error);

    std::clog << "[ OK ] Exact match passed" << std::endl;
}
void TestDotWildcard() {
    CommandMatcher matcher;
    LoadConfigToMatcher({
        "ATE.=OK_ECHOMODE"
        },matcher);
    assert(matcher.Match("ATE0") == "OK_ECHOMODE");
    assert(matcher.Match("ATE1") == "OK_ECHOMODE");
    assert(matcher.Match("ATE12") == CommandMatcher::default_error);
    assert(matcher.Match("ATE") == CommandMatcher::default_error);

    std::clog << "[ OK ] Dot template passed" << std::endl;
}
void TestAstericsWildcard() {
    CommandMatcher matcher;
    LoadConfigToMatcher({
        "A*E=WILDCARD_MATCH",
        "AT+C*=PIN_OR_COPS"
        },matcher);
    assert(matcher.Match("AE") == "WILDCARD_MATCH");
    assert(matcher.Match("AaE") == "WILDCARD_MATCH");
    assert(matcher.Match("AabcE") == "WILDCARD_MATCH");
    assert(matcher.Match("A0123456789abcdefghE") == "WILDCARD_MATCH");
    assert(matcher.Match("Aabc") == CommandMatcher::default_error);

    assert(matcher.Match("AT+CPIN") == "PIN_OR_COPS");
    assert(matcher.Match("AT+COPS") == "PIN_OR_COPS");

    std::clog << "[ OK ] Asterics template passed" << std::endl;
}
void TestCharacterClass() {
    CommandMatcher matcher;
    LoadConfigToMatcher({
        "ATE[01]=OK",
        },matcher);
    assert(matcher.Match("ATE0") == "OK");
    assert(matcher.Match("ATE1") == "OK");
    assert(matcher.Match("ATE2") == CommandMatcher::default_error);

    std::cout << "[ OK ] Template '[...]' passed" << std::endl; 
}
void TestPriorityAndOrder() {
    CommandMatcher matcher;
    LoadConfigToMatcher({
        "AT+CPIN=READY",
        "AT+C*=GENERIC_C"
        },matcher);
    assert(matcher.Match("AT+CPIN") == "READY");
    assert(matcher.Match("AT+COPS") == "GENERIC_C");

    std::cout << "[ OK ] Priority rule passed" << std::endl; 
}

int main() {
    std::clog << "=== Unit tests starts ===" << std::endl;

    TestExactMatch();
    TestDotWildcard();
    TestAstericsWildcard();
    TestCharacterClass();
    TestPriorityAndOrder();

    std::clog << "=== Unit tests passed! ===" << std::endl;
    return 0;
}