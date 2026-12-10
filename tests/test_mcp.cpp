#include "test.h"
#include "mcp/json.h"
#include "mcp/mcp.h"
#include "mcp/mcp_files.h"
#include <filesystem>
#include <fstream>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

using namespace pui::mcp;

namespace {

Server make_server() {
    std::vector<Tool> tools;
    tools.push_back({ "echo", "Echoes `text`.", schema({ { "text", prop("string", "Text") } }, { "text" }),
                      [](const Json& args) { return Result{ { Content::of_text(arg_string(args, "text")) }, false }; } });
    tools.push_back({ "boom", "Throws.", schema({}), [](const Json&) -> Result { throw std::runtime_error("kaput"); } });
    return Server({ "test", "1.0", "Use echo.", "secret-token" }, std::move(tools));
}

HttpRequest post(const std::string& body, const std::string& auth = "Bearer secret-token") {
    HttpRequest r;
    r.method = "POST";
    r.target = "/mcp";
    r.body = body;
    r.headers["host"] = "127.0.0.1:4000";
    if (!auth.empty()) r.headers["authorization"] = auth;
    return r;
}

Json rpc(const Server& s, const std::string& body) {
    const HttpResponse r = s.handle(post(body));
    Json j;
    Json::parse(r.body, j);
    return j;
}

}

TEST("json: parses and dumps objects, arrays, numbers, escapes and surrogate pairs") {
    Json j;
    CHECK(Json::parse(R"( {"a": [1, -2.5, true, null, "x\"\n\u00e9\ud83d\ude00"], "b": {}} )", j));
    CHECK(j.is_object());
    CHECK_EQ(j["a"].items().size(), (size_t)5);
    CHECK_EQ(j["a"].items()[1].as_number(), -2.5);
    CHECK_EQ(j["a"].items()[4].as_string(), std::string("x\"\n\xC3\xA9\xF0\x9F\x98\x80"));
    CHECK_EQ(j.dump(), std::string("{\"a\":[1,-2.5,true,null,\"x\\\"\\n\xC3\xA9\xF0\x9F\x98\x80\"],\"b\":{}}"));
    CHECK(j["missing"].is_null());
    CHECK(!Json::parse("{\"a\":1,}", j));
    CHECK(!Json::parse("[1] x", j));
    CHECK(!Json::parse("\"\\ud800\"", j));
    CHECK(!Json::parse(std::string(500, '['), j));
}

TEST("json: invalid UTF-8 and control characters are escaped or replaced on dump") {
    CHECK_EQ(json_quote(std::string("a\x01\xFF" "b")), std::string("\"a\\u0001\xEF\xBF\xBD" "b\""));
    CHECK_EQ(Json(12345678901.0).dump(), std::string("12345678901"));
}

TEST("mcp: HTTP requests parse with headers and a body, and wait for the whole body") {
    HttpRequest r;
    const std::string head = "POST /mcp HTTP/1.1\r\nHost: 127.0.0.1:1\r\nContent-Length: 4\r\nAuthorization:Bearer x\r\n\r\n";
    CHECK(parse_http_request(head + "ab", r) == Parse::Incomplete);
    CHECK(parse_http_request(head + "abcd", r) == Parse::Done);
    CHECK_EQ(r.method, std::string("POST"));
    CHECK_EQ(r.headers["authorization"], std::string("Bearer x"));
    CHECK_EQ(r.body, std::string("abcd"));
    CHECK(parse_http_request("POST /mcp HTTP/1.1\r\nContent-Length: 99999999\r\n\r\n", r, 1000) == Parse::TooLarge);
    CHECK(parse_http_request("garbage\r\n\r\n", r) == Parse::Bad);
    CHECK(parse_http_request("POST /mcp HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n", r) == Parse::Bad);
}

TEST("mcp: requests need the token, a local Host, a local Origin, POST and /mcp") {
    const Server s = make_server();
    const std::string ping = R"({"jsonrpc":"2.0","id":1,"method":"ping"})";
    CHECK_EQ(s.handle(post(ping)).status, 200);
    CHECK_EQ(s.handle(post(ping, "")).status, 401);
    CHECK_EQ(s.handle(post(ping, "Bearer wrong-token!")).status, 401);
    auto r = post(ping);
    r.headers["host"] = "evil.example:4000";
    CHECK_EQ(s.handle(r).status, 403);
    r.headers["host"] = "localhost.evil.example";
    CHECK_EQ(s.handle(r).status, 403);
    r.headers["host"] = "127.0.0.1:x";
    CHECK_EQ(s.handle(r).status, 403);
    r.headers["host"] = "localhost:41760";
    CHECK_EQ(s.handle(r).status, 200);
    r = post(ping);
    r.headers["origin"] = "https://evil.example";
    CHECK_EQ(s.handle(r).status, 403);
    r.headers["origin"] = "http://localhost:6274";
    CHECK_EQ(s.handle(r).status, 200);
    r = post(ping);
    r.method = "GET";
    CHECK_EQ(s.handle(r).status, 405);
    r = post(ping);
    r.target = "/other";
    CHECK_EQ(s.handle(r).status, 404);
    CHECK_EQ(s.handle(post("{nope")).status, 400);
    CHECK_EQ(s.handle(post(R"({"jsonrpc":"2.0","method":"notifications/initialized"})")).status, 202);
}

TEST("mcp: initialize, tools/list and tools/call follow the protocol") {
    const Server s = make_server();
    Json init = rpc(s, R"({"jsonrpc":"2.0","id":"a","method":"initialize","params":{"protocolVersion":"2025-03-26"}})");
    CHECK_EQ(init["id"].as_string(), std::string("a"));
    CHECK_EQ(init["result"]["protocolVersion"].as_string(), std::string("2025-03-26"));
    CHECK_EQ(init["result"]["serverInfo"]["name"].as_string(), std::string("test"));
    CHECK_EQ(init["result"]["instructions"].as_string(), std::string("Use echo."));
    CHECK(init["result"]["capabilities"]["tools"].is_object());
    const Json old = rpc(s, R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"1999-01-01"}})");
    CHECK_EQ(old["result"]["protocolVersion"].as_string(), std::string("2025-06-18"));
    Json list = rpc(s, R"({"jsonrpc":"2.0","id":2,"method":"tools/list"})");
    CHECK_EQ(list["result"]["tools"].items().size(), (size_t)2);
    CHECK_EQ(list["result"]["tools"].items()[0]["inputSchema"]["required"].items()[0].as_string(), std::string("text"));
    Json call = rpc(s, R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"echo","arguments":{"text":"hi"}}})");
    CHECK_EQ(call["result"]["content"].items()[0]["text"].as_string(), std::string("hi"));
    CHECK(!call["result"]["isError"].as_bool(true));
    Json missing = rpc(s, R"({"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"echo","arguments":{}}})");
    CHECK(missing["result"]["isError"].as_bool());
    Json boom = rpc(s, R"({"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"boom"}})");
    CHECK(boom["result"]["isError"].as_bool());
    CHECK_EQ(boom["result"]["content"].items()[0]["text"].as_string(), std::string("internal error: kaput"));
    const Json unknown = rpc(s, R"({"jsonrpc":"2.0","id":6,"method":"tools/call","params":{"name":"nope"}})");
    CHECK_EQ(unknown["error"]["code"].as_number(), -32602.0);
    const Json method = rpc(s, R"({"jsonrpc":"2.0","id":7,"method":"resources/list"})");
    CHECK_EQ(method["error"]["code"].as_number(), -32601.0);
}

TEST("mcp: the listener serves a request over a loopback socket") {
    const Server s = make_server();
    Listener l;
    std::string error;
    CHECK(l.start(0, 1, [&](const HttpRequest& req) { return s.handle(req); }, error));
    CHECK(l.port() > 0);
    const int port = l.port();
#ifdef _WIN32
    SOCKET c = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
#else
    int c = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
#endif
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons((unsigned short)port);
    CHECK(connect(c, (const sockaddr*)&addr, sizeof addr) == 0);
    const std::string body = R"({"jsonrpc":"2.0","id":9,"method":"tools/call","params":{"name":"echo","arguments":{"text":"over the wire"}}})";
    const std::string req = "POST /mcp HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port) + "\r\nAuthorization: Bearer secret-token\r\nContent-Type: application/json\r\nContent-Length: " +
                            std::to_string(body.size()) + "\r\n\r\n" + body;
    send(c, req.data(), (int)req.size(), 0);
    std::string reply;
    char buf[4096];
    int n;
    while ((n = (int)recv(c, buf, sizeof buf, 0)) > 0) reply.append(buf, (size_t)n);
#ifdef _WIN32
    closesocket(c);
#else
    close(c);
#endif
    l.stop();
    CHECK(reply.rfind("HTTP/1.1 200 OK\r\n", 0) == 0);
    CHECK(reply.find("over the wire") != std::string::npos);
    CHECK(!l.running());
}

TEST("mcp: base64 and PNG encoding") {
    CHECK_EQ(base64("Man"), std::string("TWFu"));
    CHECK_EQ(base64("Ma"), std::string("TWE="));
    CHECK_EQ(base64("M"), std::string("TQ=="));
    const std::uint32_t px[] = { 0xFFFF0000u, 0x80400000u };
    const std::string image = png(px, 2, 1);
    CHECK(image.size() > 8);
    CHECK_EQ(image.substr(1, 3), std::string("PNG"));
    CHECK(png(nullptr, 0, 0).empty());
}

namespace {

namespace fs = std::filesystem;

struct TempDir {
    fs::path dir;
    TempDir() {
        dir = fs::temp_directory_path() / ("pui-mcp-" + std::to_string((unsigned long long)std::hash<std::string>{}(std::to_string((long long)&dir))));
        fs::remove_all(dir);
        fs::create_directories(dir / "skin" / "js");
    }
    ~TempDir() { std::error_code ec; fs::remove_all(dir, ec); }
    std::string str(const char* rel = "") const { return (rel[0] ? dir / rel : dir).string(); }
};

void put(const fs::path& p, const std::string& bytes) { std::ofstream(p, std::ios::binary) << bytes; }

std::string get(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

Result run(const std::vector<Tool>& tools, const char* name, const std::string& json) {
    Json args;
    Json::parse(json, args);
    for (const Tool& t : tools)
        if (t.name == name) {
            try {
                return t.run(args);
            } catch (const ToolError& e) {
                return { { Content::of_text(e.what()) }, true };
            }
        }
    return { { Content::of_text("no tool") }, true };
}

std::string quoted(const std::string& s) { return json_quote(s); }

}

TEST("mcp files: paths resolve inside the allowed folders only") {
    TempDir t;
    const std::vector<std::string> roots = { t.str("skin") };
    CHECK(resolve_path("js/a.js", roots).find("a.js") != std::string::npos);
    bool refused = false;
    try {
        resolve_path("../outside.txt", roots);
    } catch (const ToolError&) {
        refused = true;
    }
    CHECK(refused);
    refused = false;
    try {
        resolve_path(t.str(), roots);
    } catch (const ToolError&) {
        refused = true;
    }
    CHECK(refused);
    CHECK(wildcard_match("*.JS", "main.js"));
    CHECK(!wildcard_match("*.txt", "main.js"));
    CHECK(wildcard_match("pa?el*", "panel.txt"));
}

TEST("mcp files: UTF-16 and BOM text decodes to UTF-8") {
    bool utf16 = false;
    CHECK_EQ(decode_file_text("\xEF\xBB\xBFhi", utf16), std::string("hi"));
    CHECK(!utf16);
    CHECK_EQ(decode_file_text(std::string("\xFF\xFEh\0\xE9\0", 6), utf16), std::string("h\xC3\xA9"));
    CHECK(utf16);
}

TEST("mcp files: list, read, search, write and edit with checks, CRLF, backups and the after-write report") {
    TempDir t;
    put(t.dir / "skin" / "main.txt", "line one\r\n$panel(A,JS Panel,0,0,10,10)\r\nline three\r\n");
    put(t.dir / "skin" / "js" / "a.js", "var x = 1;\n");
    std::vector<std::string> written;
    FilePolicy p;
    p.roots = [&] { return std::vector<std::string>{ t.str("skin") }; };
    p.check = [](const std::string& path, const std::string& text) { return path.size() > 3 && path.substr(path.size() - 3) == ".js" && text.find("syntax error") != std::string::npos ? std::string("bad js") : std::string(); };
    p.after_write = [&](const std::string& path) { written.push_back(path); return std::string("reloaded\n"); };
    p.backupDir = t.str("backups");
    p.where = "the skin";
    const auto tools = file_tools(p);

    Result r = run(tools, "list_files", "{}");
    CHECK(!r.error);
    CHECK(r.content[0].text.find("main.txt") != std::string::npos);
    CHECK(r.content[0].text.find("js/") != std::string::npos || r.content[0].text.find("js\\") != std::string::npos);
    r = run(tools, "list_files", "{\"pattern\":\"*.js\"}");
    CHECK(r.content[0].text.find("main.txt") == std::string::npos);

    r = run(tools, "read_file", "{\"path\":\"main.txt\",\"offset\":2,\"limit\":1}");
    CHECK(!r.error);
    CHECK(r.content[0].text.find("3 lines, CRLF") != std::string::npos);
    CHECK(r.content[0].text.find("$panel(A") != std::string::npos);
    CHECK(r.content[0].text.find("line one") == std::string::npos);

    r = run(tools, "search_files", "{\"query\":\"PANEL(\",\"ignore_case\":true}");
    CHECK(r.content[0].text.find("main.txt:2:") != std::string::npos);

    r = run(tools, "edit_file", "{\"path\":\"main.txt\",\"old_text\":\"line one\\n$panel(A\",\"new_text\":\"first\\n$panel(B\"}");
    CHECK(!r.error);
    CHECK_EQ(get(t.dir / "skin" / "main.txt"), std::string("first\r\n$panel(B,JS Panel,0,0,10,10)\r\nline three\r\n"));
    CHECK(r.content[0].text.find("reloaded") != std::string::npos);
    CHECK_EQ(written.size(), (size_t)1);

    r = run(tools, "edit_file", "{\"path\":\"main.txt\",\"old_text\":\"line\",\"new_text\":\"x\"}");
    CHECK(!r.error);
    r = run(tools, "edit_file", "{\"path\":\"main.txt\",\"old_text\":\"nope\",\"new_text\":\"x\"}");
    CHECK(r.error);
    put(t.dir / "skin" / "dup.txt", "a a a");
    r = run(tools, "edit_file", "{\"path\":\"dup.txt\",\"old_text\":\"a\",\"new_text\":\"b\"}");
    CHECK(r.error);
    CHECK(r.content[0].text.find("3 times") != std::string::npos);
    r = run(tools, "edit_file", "{\"path\":\"dup.txt\",\"old_text\":\"a\",\"new_text\":\"b\",\"replace_all\":true}");
    CHECK_EQ(get(t.dir / "skin" / "dup.txt"), std::string("b b b"));

    r = run(tools, "write_file", "{\"path\":\"js/a.js\",\"content\":\"syntax error\"}");
    CHECK(r.error);
    CHECK_EQ(get(t.dir / "skin" / "js" / "a.js"), std::string("var x = 1;\n"));
    r = run(tools, "write_file", "{\"path\":\"js/a.js\",\"content\":\"var x = 2;\"}");
    CHECK(!r.error);
    r = run(tools, "write_file", "{\"path\":\"js/a.js\",\"content\":\"var x = 3;\"}");
    r = run(tools, "write_file", "{\"path\":\"new/b.txt\",\"content\":\"new\"}");
    CHECK(!r.error);
    CHECK_EQ(get(t.dir / "skin" / "new" / "b.txt"), std::string("new"));
    r = run(tools, "write_file", "{\"path\":" + quoted(t.str("outside.txt")) + ",\"content\":\"x\"}");
    CHECK(r.error);
    CHECK(!fs::exists(t.dir / "outside.txt"));

    int backups = 0;
    std::string original;
    for (const auto& e : fs::directory_iterator(t.dir / "backups")) {
        ++backups;
        if (e.path().filename().string().rfind("a.js.", 0) == 0) original = get(e.path());
    }
    CHECK_EQ(backups, 3);
    CHECK_EQ(original, std::string("var x = 1;\n"));
}

TEST("mcp setup: every client gets the URL and the bearer token, the setup text lists them all") {
    const auto clients = pui::mcp::client_setups("srv", "http://127.0.0.1:41760/mcp", "abc123");
    CHECK(clients.size() >= 6);
    for (const auto& c : clients) {
        CHECK(!c.name.empty());
        CHECK(c.text.find("http://127.0.0.1:41760/mcp") != std::string::npos);
        CHECK(c.text.find("Bearer abc123") != std::string::npos);
    }
    CHECK_EQ(clients[0].text, std::string("claude mcp add --transport http srv http://127.0.0.1:41760/mcp --header \"Authorization: Bearer abc123\""));
    CHECK_EQ(clients[1].text, std::string("[mcp_servers.srv]\nurl = \"http://127.0.0.1:41760/mcp\"\nhttp_headers = { \"Authorization\" = \"Bearer abc123\" }"));
    for (const auto& c : clients)
        if (c.text[0] == '{') {
            pui::mcp::Json j;
            CHECK(pui::mcp::Json::parse(c.text, j) && j.is_object());
        }
    const std::string all = pui::mcp::setup_text("srv", "http://127.0.0.1:41760/mcp", "abc123");
    CHECK(all.rfind("srv MCP server\nURL: http://127.0.0.1:41760/mcp\nToken: abc123\n", 0) == 0);
    for (const auto& c : clients) CHECK(all.find(c.name + ":\n" + c.text) != std::string::npos);
}

TEST("mcp setup: the token is masked wherever it appears") {
    CHECK_EQ(pui::mcp::mask_token("Bearer 0123456789abcdef0123 and 0123456789abcdef0123", "0123456789abcdef0123"),
             std::string("Bearer ************ and ************"));
    CHECK_EQ(pui::mcp::mask_token("abc", ""), std::string("abc"));
    CHECK_EQ(pui::mcp::mask_token("key k", "k"), std::string("*ey *"));
}
