#include "CountryRequest.h"
#include "CountryData.h"

// The Windows openFrameworks distribution links libcurl statically.
#if defined(_WIN32) && !defined(CURL_STATICLIB)
#define CURL_STATICLIB
#endif
#include <curl/curl.h>
#include <memory>

namespace {
struct CurlRuntime {
    CURLcode status = curl_global_init(CURL_GLOBAL_DEFAULT);

    ~CurlRuntime() {
        if (status == CURLE_OK) {
            curl_global_cleanup();
        }
    }
};

size_t appendBody(char* bytes, size_t size, size_t count, void* destination) {
    const auto length = size * count;
    try {
        static_cast<std::string*>(destination)->append(bytes, length);
        return length;
    } catch (...) {
        return 0;
    }
}
}

// REST Countries v5 exact lookup and bearer authentication.
// https://restcountries.com/docs/countries
// libcurl certificate verification and CA bundle configuration.
// https://curl.se/libcurl/c/CURLOPT_CAINFO.html
CountryResponse fetchCountry(const std::string& name, const std::string& apiKey,
                             const std::string& caBundle) {
    static const CurlRuntime runtime;
    if (runtime.status != CURLE_OK || apiKey.find_first_of("\r\n") != std::string::npos) {
        return {};
    }

    const auto authorization = "Authorization: Bearer " + apiKey;
    const std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(
        curl_slist_append(nullptr, authorization.c_str()), curl_slist_free_all);
    const std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> request(
        curl_easy_init(), curl_easy_cleanup);
    if (!request || !headers) {
        return {};
    }

    const auto url = "https://api.restcountries.com/countries/v5/names.common/" +
        encodePath(name) + "?response_fields=names.common,capitals,population,currencies";
    CountryResponse response;
    auto* handle = request.get();
    if (curl_easy_setopt(handle, CURLOPT_URL, url.c_str()) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers.get()) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_TIMEOUT, 10L) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 0L) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 1L) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 2L) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_CAINFO, caBundle.c_str()) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, appendBody) != CURLE_OK ||
        curl_easy_setopt(handle, CURLOPT_WRITEDATA, &response.body) != CURLE_OK) {
        return {};
    }
    if (curl_easy_perform(handle) != CURLE_OK) {
        return {};
    }
    long status = 0;
    curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
    response.status = static_cast<int>(status);
    return response;
}
