#pragma once

#include "command_matcher.hpp"
#include <istream>

class ConfigLoader {
public:
    static void Load(std::istream& input, CommandMatcher& matcher);

private:

};