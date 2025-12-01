#include "nado/http_client.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <sstream>

namespace nado {

namespace {

// Helper to parse URL: https://host:port/path
struct UrlParts {
    std::string host;
    std::string port;
    std::string path;
    bool is_https;
};

UrlParts parseUrl(const std::string& url) {
    UrlParts parts;
    std::string u = url;
    parts.is_https = false;
    parts.port = "80";

    if (u.find("https://") == 0) {
        parts.is_https = true;
        parts.port = "443";
        u = u.substr(8);
    } else if (u.find("http://") == 0) {
        u = u.substr(7);
    }

    size_t path_pos = u.find('/');
    if (path_pos != std::string::npos) {
        parts.host = u.substr(0, path_pos);
        parts.path = u.substr(path_pos);
    } else {
        parts.host = u;
        parts.path = "/";
    }

    size_t port_pos = parts.host.find(':');
    if (port_pos != std::string::npos) {
        parts.port = parts.host.substr(port_pos + 1);
        parts.host = parts.host.substr(0, port_pos);
    }

    return parts;
}

} // namespace

class HttpClientImpl {
public:
    HttpClientImpl() {
        SSL_library_init();
        OpenSSL_add_all_algorithms();
        SSL_load_error_strings();
        ctx = SSL_CTX_new(TLS_client_method());
        if (!ctx) throw std::runtime_error("Failed to create SSL context");
    }

    ~HttpClientImpl() {
        if (ctx) SSL_CTX_free(ctx);
    }

    std::string request(const std::string& method, const std::string& url, const std::string& body) {
        UrlParts parts = parseUrl(url);

        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) throw std::runtime_error("Socket creation failed");

        struct hostent* host = gethostbyname(parts.host.c_str());
        if (!host) {
            close(sock);
            throw std::runtime_error("Hostname resolution failed: " + parts.host);
        }

        struct sockaddr_in server_addr;
        std::memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(std::stoi(parts.port));
        std::memcpy(&server_addr.sin_addr.s_addr, host->h_addr, host->h_length);

        if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            close(sock);
            throw std::runtime_error("Connection failed");
        }

        SSL* ssl = nullptr;
        if (parts.is_https) {
            ssl = SSL_new(ctx);
            SSL_set_fd(ssl, sock);
            // SNI
            SSL_set_tlsext_host_name(ssl, parts.host.c_str());

            if (SSL_connect(ssl) != 1) {
                SSL_free(ssl);
                close(sock);
                throw std::runtime_error("SSL handshake failed");
            }
        }

        std::stringstream req;
        req << method << " " << parts.path << " HTTP/1.1\r\n";
        req << "Host: " << parts.host << "\r\n";
        req << "Connection: close\r\n";
        if (!body.empty()) {
            req << "Content-Type: application/json\r\n";
            req << "Content-Length: " << body.length() << "\r\n";
        }
        req << "\r\n";
        if (!body.empty()) {
            req << body;
        }

        std::string req_str = req.str();
        int written = 0;
        if (ssl) {
            written = SSL_write(ssl, req_str.c_str(), req_str.length());
        } else {
            written = send(sock, req_str.c_str(), req_str.length(), 0);
        }

        if (written <= 0) {
            if(ssl) SSL_free(ssl);
            close(sock);
            throw std::runtime_error("Send failed");
        }

        std::string response;
        char buffer[4096];
        while (true) {
            int bytes = 0;
            if (ssl) {
                bytes = SSL_read(ssl, buffer, sizeof(buffer));
            } else {
                bytes = recv(sock, buffer, sizeof(buffer), 0);
            }
            if (bytes <= 0) break;
            response.append(buffer, bytes);
        }

        if (ssl) {
            SSL_shutdown(ssl);
            SSL_free(ssl);
        }
        close(sock);

        // Parse HTTP response (Minimal)
        size_t header_end = response.find("\r\n\r\n");
        if (header_end != std::string::npos) {
            return response.substr(header_end + 4);
        }
        return response; // Return full if no header separator (error?)
    }

private:
    SSL_CTX* ctx;
};

HttpClient::HttpClient() {
    // Pimpl or just instantiate
}

HttpClient::~HttpClient() {
}

std::string HttpClient::get(const std::string& url) {
    HttpClientImpl client;
    return client.request("GET", url, "");
}

std::string HttpClient::post(const std::string& url, const std::string& jsonBody) {
    HttpClientImpl client;
    return client.request("POST", url, jsonBody);
}

} // namespace nado
