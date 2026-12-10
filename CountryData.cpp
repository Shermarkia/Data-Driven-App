#include "CountryData.h"

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

std::string encodePath(const std::string& value) {
    const char hex[] = "0123456789ABCDEF";
    std::string encoded;
    for (const unsigned char byte : value) {
        if ((byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') ||
            (byte >= '0' && byte <= '9') || byte == '-' || byte == '_' || byte == '~') {
            encoded += static_cast<char>(byte);
        } else {
            encoded += '%';
            encoded += hex[byte >> 4];
            encoded += hex[byte & 15];
        }
    }
    return encoded;
}

namespace {
std::string readText(const ofJson& object, const char* key) {
    const auto field = object.find(key);
    if (field != object.end() && field->is_string()) {
        return field->get<std::string>();
    }
    return "";
}

std::string listNames(const ofJson& object, const char* key, bool includeCode) {
    const auto list = object.find(key);
    std::string result;
    if (list != object.end() && list->is_array()) {
        for (const auto& item : *list) {
            std::string name = readText(item, "name");
            const std::string code = includeCode ? readText(item, "code") : "";
            if (!code.empty()) {
                name = name.empty() ? code : name + " (" + code + ")";
            }
            if (!name.empty()) {
                if (!result.empty()) {
                    result += ", ";
                }
                result += name;
            }
        }
    }
    return result.empty() ? "Unavailable" : result;
}
std::string errorMessage(int status, const std::string& body) {
    const auto response = ofJson::parse(body, nullptr, false);
    const auto errors = response.find("errors");
    if (errors != response.end() && errors->is_array()) {
        for (const auto& error : *errors) {
            const auto code = readText(error, "code");
            if (code == "general.auth_key_missing" || code == "general.auth_key_not_found") {
                return "REST Countries rejected the API key. Check your Windows setup.";
            }
            if (code == "general.limit_out_of_range") {
                return "REST Countries rejected the requested result limit.";
            }
        }
    }
    switch (status) {
        case 400: return "REST Countries rejected the search request.";
        case 401: return "REST Countries rejected the API key. Check your Windows setup.";
        case 403: return "Access denied. Check your REST Countries account and quota.";
        case 404: return "The REST Countries lookup endpoint was not found.";
        case 410: return "This REST Countries API version is unavailable.";
        default: return "REST Countries returned HTTP " + std::to_string(status) + ".";
    }
}
}

// Response fields and envelope from the REST Countries API docs.
// https://restcountries.com/docs/countries
SearchResult parseResponse(int status, const std::string& body) {
    if (status == 429) {
        // The edge rate limiter sends a plain-text response.
        return {SearchState::Error, "Too many requests. Wait 10 seconds and try again."};
    }
    if (status <= 0) {
        return {SearchState::Error, "Could not connect securely to REST Countries. Try again."};
    }
    if (status != 200) {
        return {SearchState::Error, errorMessage(status, body)};
    }

    try {
        const auto response = ofJson::parse(body);
        const auto& data = response.at("data");
        const auto& countries = data.at("objects");
        if (countries.is_array() && countries.empty()) {
            return {SearchState::NotFound, "Country not found. Check the spelling and try again."};
        }
        if (countries.is_array()) {
            const auto& country = countries.front();
            CountryData details;
            details.name = readText(country.at("names"), "common");
            details.capitals = listNames(country, "capitals", false);
            details.currencies = listNames(country, "currencies", true);
            details.population = "Unavailable";

            const auto population = country.find("population");
            if (population != country.end() && population->is_number_integer()) {
                details.population = population->dump();
                for (int position = static_cast<int>(details.population.size()) - 3;
                     position > 0; position -= 3) {
                    details.population.insert(position, ",");
                }
            }

            if (!details.name.empty()) {
                const std::string notice = data.contains("_demo")
                    ? "Demo sample. Use your own API key for live searches."
                    : "";
                return {SearchState::Found, notice, details};
            }
        }
    } catch (const ofJson::exception&) {
        // An invalid or unexpected response should leave the search usable.
    }
    return {SearchState::Error, "REST Countries returned data the app could not read."};
}
