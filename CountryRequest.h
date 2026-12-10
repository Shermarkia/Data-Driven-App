#pragma once

#include <string>

struct CountryResponse {
    int status = 0;
    std::string body;
};

CountryResponse fetchCountry(const std::string& name, const std::string& apiKey,
                             const std::string& caBundle);
