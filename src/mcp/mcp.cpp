#include "mcp.h"
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "../../third_party/miniz/miniz.h"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <exception>
#include <mutex>
#include <random>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace pui::mcp {

namespace {

const char* const kProtocolVersions[] = { "2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05" };
constexpr const char* kDefaultProtocol = "2025-06-18";
constexpr std::size_t kMaxHeaderBytes = 64 * 1024;

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}

std::string trim(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) --b;
    return std::string(s.substr(a, b - a));
}

const char* reason(int status) {
    switch (status) {
    case 200: return "OK";
    case 202: return "Accepted";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 413: return "Payload Too Large";
    default: return "Error";
    }
}

HttpResponse text_response(int status, std::string body) {
    HttpResponse r;
    r.status = status;
    r.contentType = "text/plain; charset=utf-8";
    r.body = std::move(body);
    return r;
}

HttpResponse json_response(int status, const Json& body) {
    HttpResponse r;
    r.status = status;
    r.contentType = "application/json";
    r.body = body.dump();
    return r;
}

Json rpc_error(const Json& id, int code, const std::string& message) {
    return Json::object().set("jsonrpc", "2.0").set("id", id).set("error", Json::object().set("code", code).set("message", message));
}

Json rpc_result(const Json& id, Json result) { return Json::object().set("jsonrpc", "2.0").set("id", id).set("result", std::move(result)); }

bool local_host(std::string_view host) {
    const std::size_t colon = host.rfind(':');
    if (colon != std::string_view::npos && host.find(']', colon) == std::string_view::npos) {
        const std::string_view port = host.substr(colon + 1);
        if (port.empty() || port.find_first_not_of("0123456789") != std::string_view::npos) return false;
        host = host.substr(0, colon);
    }
    return host == "127.0.0.1" || host == "localhost" || host == "[::1]";
}

bool local_origin(std::string_view origin) {
    for (const char* prefix : { "http://127.0.0.1", "http://localhost" }) {
        const std::size_t n = std::strlen(prefix);
        if (origin.substr(0, n) == prefix && (origin.size() == n || origin[n] == ':')) return true;
    }
    return false;
}

bool same_secret(std::string_view a, std::string_view b) {
    unsigned diff = (unsigned)(a.size() ^ b.size());
    for (std::size_t i = 0; i < a.size(); ++i) diff |= (unsigned char)a[i] ^ (unsigned char)(i < b.size() ? b[i] : 0);
    return diff == 0;
}

Json content_json(const Content& c) {
    Json j = Json::object().set("type", c.type);
    if (c.type == "image") j.set("data", c.data).set("mimeType", c.mimeType);
    else j.set("text", c.text);
    return j;
}

#ifdef _WIN32
using Socket = SOCKET;
constexpr Socket kNoSocket = INVALID_SOCKET;
void close_socket(Socket s) { closesocket(s); }
constexpr int kSendFlags = 0;
#else
using Socket = int;
constexpr Socket kNoSocket = -1;
void close_socket(Socket s) { ::close(s); }
#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif
#endif

Socket to_socket(long long s) { return (Socket)s; }

void set_timeout(Socket s, int ms) {
#ifdef _WIN32
    DWORD t = (DWORD)ms;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&t, sizeof t);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&t, sizeof t);
#else
    timeval t{ ms / 1000, (ms % 1000) * 1000 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
#endif
#ifdef SO_NOSIGPIPE
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
}

}

Parse parse_http_request(std::string_view data, HttpRequest& out, std::size_t maxBytes) {
    const std::size_t end = data.find("\r\n\r\n");
    if (end == std::string_view::npos) return data.size() > kMaxHeaderBytes ? Parse::TooLarge : Parse::Incomplete;
    HttpRequest req;
    std::string_view head = data.substr(0, end);
    std::size_t lineEnd = head.find("\r\n");
    const std::string_view first = head.substr(0, lineEnd);
    const std::size_t sp1 = first.find(' '), sp2 = first.rfind(' ');
    if (sp1 == std::string_view::npos || sp2 == sp1 || first.substr(sp2 + 1, 5) != "HTTP/") return Parse::Bad;
    req.method = std::string(first.substr(0, sp1));
    req.target = std::string(first.substr(sp1 + 1, sp2 - sp1 - 1));
    while (lineEnd != std::string_view::npos) {
        const std::size_t start = lineEnd + 2;
        lineEnd = head.find("\r\n", start);
        const std::string_view line = head.substr(start, lineEnd == std::string_view::npos ? std::string_view::npos : lineEnd - start);
        const std::size_t colon = line.find(':');
        if (colon == std::string_view::npos || colon == 0) return Parse::Bad;
        req.headers[lower(std::string(line.substr(0, colon)))] = trim(line.substr(colon + 1));
    }
    if (req.headers.count("transfer-encoding")) return Parse::Bad;
    std::size_t length = 0;
    if (auto it = req.headers.find("content-length"); it != req.headers.end()) {
        if (it->second.empty() || it->second.size() > 12 || it->second.find_first_not_of("0123456789") != std::string::npos) return Parse::Bad;
        length = (std::size_t)std::stoull(it->second);
    }
    if (length > maxBytes) return Parse::TooLarge;
    if (data.size() - (end + 4) < length) return Parse::Incomplete;
    req.body = std::string(data.substr(end + 4, length));
    out = std::move(req);
    return Parse::Done;
}

std::string format_http_response(const HttpResponse& r) {
    std::string out = "HTTP/1.1 " + std::to_string(r.status) + " " + reason(r.status) + "\r\n";
    if (!r.contentType.empty()) out += "Content-Type: " + r.contentType + "\r\n";
    out += "Content-Length: " + std::to_string(r.body.size()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n";
    for (const auto& [k, v] : r.headers) out += k + ": " + v + "\r\n";
    out += "\r\n";
    out += r.body;
    return out;
}

std::string base64(std::string_view bytes) {
    static const char* table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((bytes.size() + 2) / 3 * 4);
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        const unsigned a = (unsigned char)bytes[i], b = i + 1 < bytes.size() ? (unsigned char)bytes[i + 1] : 0,
                       c = i + 2 < bytes.size() ? (unsigned char)bytes[i + 2] : 0;
        const unsigned n = (a << 16) | (b << 8) | c;
        out += table[(n >> 18) & 63];
        out += table[(n >> 12) & 63];
        out += i + 1 < bytes.size() ? table[(n >> 6) & 63] : '=';
        out += i + 2 < bytes.size() ? table[n & 63] : '=';
    }
    return out;
}

const std::string& arg_string(const Json& args, std::string_view key) {
    const Json& v = args[key];
    if (!v.is_string()) throw ToolError("`" + std::string(key) + "` (a string) is required");
    return v.as_string();
}

Json schema(std::vector<std::pair<std::string, Json>> properties, std::vector<std::string> required) {
    Json props = Json::object();
    for (auto& [k, v] : properties) props.set(k, std::move(v));
    Json s = Json::object().set("type", "object").set("properties", std::move(props));
    if (!required.empty()) {
        Json r = Json::array();
        for (auto& k : required) r.push(std::move(k));
        s.set("required", std::move(r));
    }
    return s;
}

Json prop(const char* type, const char* description) { return Json::object().set("type", type).set("description", description); }

HttpResponse Server::handle(const HttpRequest& req) const {
    const std::string path = req.target.substr(0, req.target.find('?'));
    if (path != "/mcp") return text_response(404, "JS Panel's MCP endpoint is /mcp\n");
    const auto header = [&](const char* name) -> std::string {
        const auto it = req.headers.find(name);
        return it == req.headers.end() ? std::string() : it->second;
    };
    if (!local_host(header("host"))) return text_response(403, "Host must be 127.0.0.1 or localhost\n");
    if (req.headers.count("origin") && !local_origin(header("origin"))) return text_response(403, "Origin not allowed\n");
    const std::string auth = header("authorization");
    if (m_info.token.empty() || lower(auth.substr(0, 7)) != "bearer " || !same_secret(trim(auth.substr(7)), m_info.token)) {
        HttpResponse r = text_response(401, "A Bearer token is required: View > JS Panel > MCP server > Copy client setup\n");
        r.headers.emplace_back("WWW-Authenticate", "Bearer");
        return r;
    }
    if (req.method != "POST") {
        HttpResponse r = text_response(405, "Use POST\n");
        r.headers.emplace_back("Allow", "POST");
        return r;
    }
    Json message;
    if (!Json::parse(req.body, message)) return json_response(400, rpc_error(Json(), -32700, "Parse error"));
    if (message.is_array()) return json_response(400, rpc_error(Json(), -32600, "Batches are not supported"));
    const Json reply = rpc(message);
    if (reply.is_null()) {
        HttpResponse r;
        r.status = 202;
        return r;
    }
    return json_response(200, reply);
}

Json Server::rpc(const Json& message) const {
    const Json& id = message["id"];
    const bool request = message.is_object() && message.has("id") && message["method"].is_string();
    if (!request) {
        if (message.is_object() && (message.has("method") || message.has("result") || message.has("error"))) return Json();
        return rpc_error(Json(), -32600, "Invalid request");
    }
    const std::string& method = message["method"].as_string();
    const Json& params = message["params"];
    if (method == "initialize") {
        std::string version = kDefaultProtocol;
        for (const char* v : kProtocolVersions)
            if (params["protocolVersion"].as_string() == v) version = v;
        Json result = Json::object()
                          .set("protocolVersion", version)
                          .set("capabilities", Json::object().set("tools", Json::object().set("listChanged", false)))
                          .set("serverInfo", Json::object().set("name", m_info.name).set("version", m_info.version));
        if (!m_info.instructions.empty()) result.set("instructions", m_info.instructions);
        return rpc_result(id, std::move(result));
    }
    if (method == "ping") return rpc_result(id, Json::object());
    if (method == "tools/list") {
        Json tools = Json::array();
        for (const Tool& t : m_tools) tools.push(Json::object().set("name", t.name).set("description", t.description).set("inputSchema", t.inputSchema));
        return rpc_result(id, Json::object().set("tools", std::move(tools)));
    }
    if (method == "tools/call") {
        const std::string& name = params["name"].as_string();
        const auto it = std::find_if(m_tools.begin(), m_tools.end(), [&](const Tool& t) { return t.name == name; });
        if (it == m_tools.end()) return rpc_error(id, -32602, "Unknown tool: " + name);
        const Json& args = params["arguments"];
        const Result r = call(*it, args.is_object() ? args : Json::object());
        Json content = Json::array();
        for (const Content& c : r.content) content.push(content_json(c));
        return rpc_result(id, Json::object().set("content", std::move(content)).set("isError", r.error));
    }
    return rpc_error(id, -32601, "Method not found: " + method);
}

Result Server::call(const Tool& tool, const Json& args) const {
    try {
        return tool.run(args);
    } catch (const ToolError& e) {
        return { { Content::of_text(e.what()) }, true };
    } catch (const std::exception& e) {
        return { { Content::of_text(std::string("internal error: ") + e.what()) }, true };
    }
}

Listener::~Listener() { stop(); }

bool Listener::start(int firstPort, int tries, Handler handler, std::string& error) {
    stop();
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        error = "WSAStartup failed";
        return false;
    }
#endif
    Socket s = kNoSocket;
    for (int n = 0; n < std::max(tries, 1) && s == kNoSocket; ++n) {
        s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == kNoSocket) break;
        int one = 1;
#ifdef _WIN32
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&one, sizeof one);
#else
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
#endif
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons((unsigned short)(firstPort ? firstPort + n : 0));
        if (bind(s, (const sockaddr*)&addr, sizeof addr) != 0 || listen(s, 8) != 0) {
            close_socket(s);
            s = kNoSocket;
        }
    }
    if (s == kNoSocket) {
        error = "no free port from " + std::to_string(firstPort) + " to " + std::to_string(firstPort + std::max(tries, 1) - 1);
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }
    sockaddr_in bound{};
    socklen_t len = sizeof bound;
    getsockname(s, (sockaddr*)&bound, &len);
    m_port = ntohs(bound.sin_port);
    m_socket = (long long)s;
    m_handler = std::move(handler);
    m_stop = false;
    m_thread = std::thread([this] { loop(); });
    return true;
}

void Listener::stop() {
    if (!m_thread.joinable()) return;
    m_stop = true;
    m_thread.join();
    close_socket(to_socket(m_socket));
    m_socket = -1;
#ifdef _WIN32
    WSACleanup();
#endif
}

void Listener::loop() {
    const Socket listener = to_socket(m_socket);
    while (!m_stop) {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(listener, &set);
        timeval tv{ 0, 200 * 1000 };
        if (select((int)listener + 1, &set, nullptr, nullptr, &tv) <= 0) continue;
        const Socket client = accept(listener, nullptr, nullptr);
        if (client == kNoSocket) continue;
        serve((long long)client);
        close_socket(client);
    }
}

void Listener::serve(long long handle) {
    const Socket client = to_socket(handle);
    set_timeout(client, 5000);
    std::string data;
    HttpRequest req;
    Parse state = Parse::Incomplete;
    char buf[16384];
    while (state == Parse::Incomplete && !m_stop) {
        const int n = (int)recv(client, buf, sizeof buf, 0);
        if (n <= 0) return;
        data.append(buf, (std::size_t)n);
        state = parse_http_request(data, req);
    }
    HttpResponse resp;
    if (state == Parse::Done) {
        try {
            resp = m_handler(req);
        } catch (const std::exception& e) {
            resp = text_response(500, e.what());
        }
    } else if (state == Parse::TooLarge) resp = text_response(413, "Request too large\n");
    else if (state == Parse::Bad) resp = text_response(400, "Bad request\n");
    else return;
    const std::string out = format_http_response(resp);
    for (std::size_t sent = 0; sent < out.size();) {
        const int n = (int)send(client, out.data() + sent, (int)std::min<std::size_t>(out.size() - sent, 1 << 20), kSendFlags);
        if (n <= 0) return;
        sent += (std::size_t)n;
    }
}

std::string png(const std::uint32_t* pargb, int width, int height) {
    if (!pargb || width <= 0 || height <= 0) return {};
    std::vector<unsigned char> rgba((std::size_t)width * height * 4);
    for (std::size_t i = 0; i < (std::size_t)width * height; ++i) {
        const std::uint32_t p = pargb[i];
        const unsigned a = p >> 24;
        auto un = [a](unsigned c) { return a == 0 ? 0u : a == 255 ? c : std::min(255u, (c * 255 + a / 2) / a); };
        rgba[i * 4] = (unsigned char)un((p >> 16) & 0xFF);
        rgba[i * 4 + 1] = (unsigned char)un((p >> 8) & 0xFF);
        rgba[i * 4 + 2] = (unsigned char)un(p & 0xFF);
        rgba[i * 4 + 3] = (unsigned char)a;
    }
    std::size_t size = 0;
    void* data = tdefl_write_image_to_png_file_in_memory_ex(rgba.data(), width, height, 4, &size, MZ_DEFAULT_LEVEL, MZ_FALSE);
    if (!data) return {};
    std::string out(static_cast<const char*>(data), size);
    mz_free(data);
    return out;
}

std::vector<Tool> on_thread(std::vector<Tool> tools, Post post, const std::atomic<bool>& quitting, std::function<void(const std::string&)> trace) {
    for (Tool& tool : tools)
        tool.run = [name = tool.name, run = tool.run, post, &quitting, trace](const Json& args) {
            if (trace) trace("tool " + name);
            struct State {
                std::mutex mu;
                std::condition_variable cv;
                bool done = false;
                Result result;
                std::exception_ptr error;
            };
            auto st = std::make_shared<State>();
            post([st, run, args]() {
                Result r;
                std::exception_ptr e;
                try {
                    r = run(args);
                } catch (...) {
                    e = std::current_exception();
                }
                std::lock_guard<std::mutex> lock(st->mu);
                st->result = std::move(r);
                st->error = e;
                st->done = true;
                st->cv.notify_all();
            });
            std::unique_lock<std::mutex> lock(st->mu);
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
            while (!st->done) {
                if (quitting) throw ToolError("foobar2000 is closing");
                if (std::chrono::steady_clock::now() > deadline) throw ToolError("foobar2000 didn't answer in 30 s (a menu or dialog may be open)");
                st->cv.wait_for(lock, std::chrono::milliseconds(100));
            }
            if (st->error) std::rethrow_exception(st->error);
            return std::move(st->result);
        };
    return tools;
}

std::string random_token() {
    std::random_device rd;
    std::string out;
    char buf[9];
    for (int i = 0; i < 4; ++i) {
        std::snprintf(buf, sizeof buf, "%08x", (unsigned)rd());
        out += buf;
    }
    return out;
}

std::vector<ClientSetup> client_setups(const std::string& server, const std::string& url, const std::string& token) {
    const std::string bearer = "Bearer " + token;
    const std::string headers = "\"headers\": { \"Authorization\": \"" + bearer + "\" }";
    return {
        { "Claude Code", "claude mcp add --transport http " + server + " " + url + " --header \"Authorization: " + bearer + "\"" },
        { "Codex (~/.codex/config.toml)", "[mcp_servers." + server + "]\nurl = \"" + url + "\"\nhttp_headers = { \"Authorization\" = \"" + bearer + "\" }" },
        { "Gemini CLI", "gemini mcp add --transport http " + server + " " + url + " --header \"Authorization: " + bearer + "\"" },
        { "Cursor (~/.cursor/mcp.json)", "{ \"mcpServers\": { \"" + server + "\": { \"url\": \"" + url + "\", " + headers + " } } }" },
        { "VS Code (mcp.json)", "{ \"servers\": { \"" + server + "\": { \"type\": \"http\", \"url\": \"" + url + "\", " + headers + " } } }" },
        { "Claude Desktop (claude_desktop_config.json, needs Node.js)",
          "{ \"mcpServers\": { \"" + server + "\": { \"command\": \"npx\", \"args\": [\"-y\", \"mcp-remote\", \"" + url +
              "\", \"--header\", \"Authorization:${AUTH_HEADER}\"], \"env\": { \"AUTH_HEADER\": \"" + bearer + "\" } } } }" },
    };
}

std::string setup_text(const std::string& server, const std::string& url, const std::string& token) {
    std::string out = server + " MCP server\nURL: " + url + "\nToken: " + token + "\n";
    for (const ClientSetup& c : client_setups(server, url, token)) out += "\n" + c.name + ":\n" + c.text + "\n";
    return out;
}

std::string mask_token(const std::string& text, const std::string& token) {
    if (token.empty()) return text;
    const std::string dots(token.size() < 12 ? token.size() : 12, '*');
    std::string out = text;
    for (std::size_t at = out.find(token); at != std::string::npos; at = out.find(token, at + dots.size())) out.replace(at, token.size(), dots);
    return out;
}


}
