#pragma once

#include "ofJson.h"
#include <string>

struct CountryData {
    std::string name;
    std::string capitals;
    std::string population;
    std::string currencies;
};

enum class SearchState { Idle, Loading, Found, NotFound, Error };

struct SearchResult {
    SearchState state;
    std::string message;
    CountryData country{};
};

std::string trim(const std::string& value);
std::string encodePath(const std::string& value);
SearchResult parseResponse(int status, const std::string& body);
