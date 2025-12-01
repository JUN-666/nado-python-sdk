#ifndef NADO_HTTP_CLIENT_HPP
#define NADO_HTTP_CLIENT_HPP

#include <string>
#include <map>

namespace nado {

class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    // Sends HTTP GET request
    std::string get(const std::string& url);

    // Sends HTTP POST request with JSON body
    std::string post(const std::string& url, const std::string& jsonBody);
};

} // namespace nado

#endif // NADO_HTTP_CLIENT_HPP
