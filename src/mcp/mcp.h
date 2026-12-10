#pragma once
#include "json.h"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace pui::mcp {

struct HttpRequest {
    std::string method, target, body;
    std::map<std::string, std::string> headers;
};

struct HttpResponse {
    int status = 200;
    std::string contentType, body;
    std::vector<std::pair<std::string, std::string>> headers;
};

constexpr std::size_t kMaxRequestBytes = 16u * 1024 * 1024;

enum class Parse { Incomplete, Done, Bad, TooLarge };
Parse parse_http_request(std::string_view data, HttpRequest& out, std::size_t maxBytes = kMaxRequestBytes);
std::string format_http_response(const HttpResponse& r);

std::string base64(std::string_view bytes);

struct Content {
    std::string type, text, data, mimeType;
    static Content of_text(std::string text) { return { "text", std::move(text), {}, {} }; }
    static Content of_image(std::string png) { return { "image", {}, base64(png), "image/png" }; }
};

struct Result {
    std::vector<Content> content;
    bool error = false;
};

struct ToolError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Tool {
    std::string name, description;
    Json inputSchema;
    std::function<Result(const Json& args)> run;
};

struct ServerInfo {
    std::string name, version, instructions, token;
};

class Server {
public:
    Server(ServerInfo info, std::vector<Tool> tools) : m_info(std::move(info)), m_tools(std::move(tools)) {}
    HttpResponse handle(const HttpRequest& req) const;
    Json rpc(const Json& message) const;

private:
    Result call(const Tool& tool, const Json& args) const;
    ServerInfo m_info;
    std::vector<Tool> m_tools;
};

class Listener {
public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;
    ~Listener();
    bool start(int firstPort, int tries, Handler handler, std::string& error);
    void stop();
    int port() const { return m_port; }
    bool running() const { return m_thread.joinable(); }

private:
    void loop();
    void serve(long long client);
    Handler m_handler;
    std::thread m_thread;
    std::atomic<bool> m_stop{ false };
    long long m_socket = -1;
    int m_port = 0;
};

const std::string& arg_string(const Json& args, std::string_view key);
Json schema(std::vector<std::pair<std::string, Json>> properties, std::vector<std::string> required = {});
Json prop(const char* type, const char* description);

std::string png(const std::uint32_t* pargb, int width, int height);

using Post = std::function<void(std::function<void()>)>;
std::vector<Tool> on_thread(std::vector<Tool> tools, Post post, const std::atomic<bool>& quitting, std::function<void(const std::string&)> trace);

std::string random_token();
struct ClientSetup {
    std::string name;
    std::string text;
};

std::vector<ClientSetup> client_setups(const std::string& server, const std::string& url, const std::string& token);
std::string setup_text(const std::string& server, const std::string& url, const std::string& token);
std::string mask_token(const std::string& text, const std::string& token);

}
