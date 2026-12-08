#include "mcp_files.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace pui::mcp {

namespace {

namespace fs = std::filesystem;

constexpr std::size_t kMaxFileBytes = 20u * 1024 * 1024;
constexpr std::size_t kMaxSearchBytes = 5u * 1024 * 1024;
constexpr int kMaxListed = 1000;
constexpr int kMaxMatches = 200;
constexpr int kDefaultLines = 2000;

fs::path to_path(const std::string& utf8) { return fs::path(std::u8string(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size())); }

std::string to_utf8(const fs::path& p) {
    const std::u8string s = p.u8string();
    return std::string(reinterpret_cast<const char*>(s.data()), s.size());
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}

bool same_part(const std::string& a, const std::string& b) {
#ifdef _WIN32
    return lower(a) == lower(b);
#else
    return a == b;
#endif
}

fs::path canonical_path(const fs::path& p) {
    std::error_code ec;
    fs::path c = fs::weakly_canonical(p, ec);
    return (ec ? p.lexically_normal() : c).make_preferred();
}

bool inside(const fs::path& path, const fs::path& root) {
    auto r = root.begin(), p = path.begin();
    for (; r != root.end(); ++r, ++p) {
        if (r->empty()) continue;
        if (p == path.end() || !same_part(to_utf8(*r), to_utf8(*p))) return false;
    }
    return true;
}

bool read_bytes(const std::string& path, std::string& out) {
    std::error_code ec;
    const auto size = fs::file_size(to_path(path), ec);
    if (ec) return false;
    if (size > kMaxFileBytes) throw ToolError(path + " is larger than 20 MB");
    std::ifstream in(to_path(path), std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

void write_bytes(const std::string& path, const std::string& data) {
    std::error_code ec;
    fs::create_directories(to_path(path).parent_path(), ec);
    std::ofstream out(to_path(path), std::ios::binary | std::ios::trunc);
    if (!out) throw ToolError("Couldn't write " + path);
    out.write(data.data(), (std::streamsize)data.size());
    if (!out) throw ToolError("Couldn't write " + path);
}

void append_utf8(std::string& out, unsigned cp) {
    if (cp < 0x80) out += (char)cp;
    else if (cp < 0x800) {
        out += (char)(0xC0 | (cp >> 6));
        out += (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += (char)(0xE0 | (cp >> 12));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    } else {
        out += (char)(0xF0 | (cp >> 18));
        out += (char)(0x80 | ((cp >> 12) & 0x3F));
        out += (char)(0x80 | ((cp >> 6) & 0x3F));
        out += (char)(0x80 | (cp & 0x3F));
    }
}

bool binary(const std::string& text) { return text.find('\0', 0) != std::string::npos; }

std::string text_of(const std::string& path, bool forSearch = false) {
    std::string bytes;
    if (!read_bytes(path, bytes)) throw ToolError("Couldn't read " + path);
    bool utf16 = false;
    std::string text = decode_file_text(bytes, utf16);
    if (binary(text)) {
        if (forSearch) return {};
        throw ToolError(path + " is a binary file");
    }
    return text;
}

std::vector<std::string> split_lines(const std::string& text) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t nl = text.find('\n', start);
        if (nl == std::string::npos) {
            if (start < text.size()) lines.push_back(text.substr(start));
            break;
        }
        lines.push_back(text.substr(start, nl - start));
        start = nl + 1;
    }
    for (auto& l : lines)
        if (!l.empty() && l.back() == '\r') l.pop_back();
    return lines;
}

std::size_t count_of(const std::string& text, const std::string& what) {
    std::size_t n = 0;
    for (std::size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size())) ++n;
    return n;
}

std::string replace_all(std::string text, const std::string& from, const std::string& to) {
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) text.replace(at, from.size(), to);
    return text;
}

std::string crlf(const std::string& s) { return replace_all(replace_all(s, "\r\n", "\n"), "\n", "\r\n"); }

std::string rel_path(const fs::path& p, const fs::path& base) {
    std::error_code ec;
    const fs::path r = fs::relative(p, base, ec);
    return to_utf8(ec || r.empty() ? p : r);
}

unsigned long long fnv1a(const std::string& s) {
    unsigned long long h = 1469598103934665603ull;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

Result text_result(std::string s, bool error = false) { return { { Content::of_text(std::move(s)) }, error }; }

}

std::string decode_file_text(const std::string& bytes, bool& utf16) {
    utf16 = false;
    if (bytes.size() >= 3 && bytes.compare(0, 3, "\xEF\xBB\xBF") == 0) return bytes.substr(3);
    if (bytes.size() >= 2 && (((unsigned char)bytes[0] == 0xFF && (unsigned char)bytes[1] == 0xFE) || ((unsigned char)bytes[0] == 0xFE && (unsigned char)bytes[1] == 0xFF))) {
        utf16 = true;
        const bool le = (unsigned char)bytes[0] == 0xFF;
        std::string out;
        for (std::size_t i = 2; i + 1 < bytes.size(); i += 2) {
            unsigned u = le ? (unsigned char)bytes[i] | ((unsigned char)bytes[i + 1] << 8) : ((unsigned char)bytes[i] << 8) | (unsigned char)bytes[i + 1];
            if (u >= 0xD800 && u < 0xDC00 && i + 3 < bytes.size()) {
                const unsigned lo = le ? (unsigned char)bytes[i + 2] | ((unsigned char)bytes[i + 3] << 8) : ((unsigned char)bytes[i + 2] << 8) | (unsigned char)bytes[i + 3];
                if (lo >= 0xDC00 && lo < 0xE000) {
                    u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
                    i += 2;
                }
            }
            append_utf8(out, u);
        }
        return out;
    }
    return bytes;
}

bool wildcard_match(const std::string& pattern, const std::string& name) {
    const std::string p = lower(pattern), n = lower(name);
    std::size_t pi = 0, ni = 0, star = std::string::npos, mark = 0;
    while (ni < n.size()) {
        if (pi < p.size() && (p[pi] == '?' || p[pi] == n[ni])) {
            ++pi;
            ++ni;
        } else if (pi < p.size() && p[pi] == '*') {
            star = pi++;
            mark = ni;
        } else if (star != std::string::npos) {
            pi = star + 1;
            ni = ++mark;
        } else return false;
    }
    while (pi < p.size() && p[pi] == '*') ++pi;
    return pi == p.size();
}

std::string resolve_path(const std::string& path, const std::vector<std::string>& roots) {
    if (roots.empty()) throw ToolError("No folder is open for file access");
    fs::path p = to_path(path.empty() ? roots.front() : path);
    if (p.is_relative()) p = to_path(roots.front()) / p;
    p = canonical_path(p);
    for (const std::string& r : roots)
        if (!r.empty() && inside(p, canonical_path(to_path(r)))) return to_utf8(p);
    std::string allowed;
    for (const std::string& r : roots) allowed += "\n  " + r;
    throw ToolError(to_utf8(p) + " is outside the folders this server may touch:" + allowed);
}

std::vector<Tool> file_tools(FilePolicy policy) {
    auto pol = std::make_shared<FilePolicy>(std::move(policy));
    const auto roots = [pol]() { return pol->roots ? pol->roots() : std::vector<std::string>(); };
    const auto backup = [pol](const std::string& path, const std::string& old) {
        if (pol->backupDir.empty()) return;
        char hash[20];
        std::snprintf(hash, sizeof hash, "%016llx", fnv1a(path));
        const fs::path target = to_path(pol->backupDir) / to_path(to_utf8(to_path(path).filename()) + "." + hash + ".orig");
        std::error_code ec;
        if (fs::exists(target, ec)) return;
        write_bytes(to_utf8(target), old);
    };
    const auto commit = [pol, backup](const std::string& path, const std::string& bytes, const std::string& textForCheck) {
        if (pol->check)
            if (const std::string err = pol->check(path, textForCheck); !err.empty()) return text_result("Not written: " + err, true);
        std::string old;
        std::error_code ec;
        if (fs::exists(to_path(path), ec) && read_bytes(path, old)) backup(path, old);
        write_bytes(path, bytes);
        std::string report = "wrote " + path + " (" + std::to_string(bytes.size()) + " bytes)\n";
        if (pol->after_write) report += pol->after_write(path);
        return text_result(report);
    };
    const std::string rootsHelp = "Paths are absolute or relative to the first allowed folder (" + pol->where + ").";
    std::vector<Tool> t;
    t.push_back({ "list_files", "Lists files under a folder (recursively, hidden ones skipped, 1000 at most). " + rootsHelp,
                  schema({ { "dir", prop("string", "Folder; the first allowed folder when left out") },
                           { "pattern", prop("string", "File name wildcard such as *.js or *.txt") },
                           { "depth", prop("integer", "How deep to go, 6 by default") } }),
                  [roots](const Json& args) {
                      const std::string dir = resolve_path(args["dir"].as_string(), roots());
                      const std::string pattern = args["pattern"].as_string();
                      const int depth = (int)args["depth"].as_number(6);
                      std::error_code ec;
                      if (!fs::is_directory(to_path(dir), ec)) throw ToolError(dir + " is not a folder");
                      std::string out = "folder: " + dir + "\n";
                      int n = 0;
                      fs::recursive_directory_iterator it(to_path(dir), fs::directory_options::skip_permission_denied, ec), end;
                      for (; it != end && n < kMaxListed; it.increment(ec)) {
                          if (ec) break;
                          const std::string name = to_utf8(it->path().filename());
                          if (!name.empty() && name[0] == '.') {
                              if (it->is_directory(ec)) it.disable_recursion_pending();
                              continue;
                          }
                          const bool isDir = it->is_directory(ec);
                          if (isDir && it.depth() + 1 >= depth) it.disable_recursion_pending();
                          if (!isDir && !pattern.empty() && !wildcard_match(pattern, name)) continue;
                          out += rel_path(it->path(), to_path(dir)) + (isDir ? "/" : "  " + std::to_string(it->is_regular_file(ec) ? fs::file_size(it->path(), ec) : 0)) + "\n";
                          ++n;
                      }
                      if (n >= kMaxListed) out += "(stopped at 1000 entries: narrow it with dir or pattern)\n";
                      return text_result(out);
                  } });
    t.push_back({ "read_file",
                  "Reads a text file (UTF-8, or UTF-16 with a BOM) and returns its lines, 2000 at most per call. " + rootsHelp,
                  schema({ { "path", prop("string", "File path") },
                           { "offset", prop("integer", "First line, 1-based") },
                           { "limit", prop("integer", "How many lines") } },
                         { "path" }),
                  [roots](const Json& args) {
                      const std::string path = resolve_path(arg_string(args, "path"), roots());
                      const std::string text = text_of(path);
                      const auto lines = split_lines(text);
                      const int total = (int)lines.size();
                      const int from = std::max(1, (int)args["offset"].as_number(1));
                      const int count = std::max(1, (int)args["limit"].as_number(kDefaultLines));
                      const int to = std::min(total, from + count - 1);
                      std::string out;
                      for (int i = from; i <= to; ++i) out += lines[(std::size_t)i - 1] + "\n";
                      std::string head = "file: " + path + " (" + std::to_string(total) + " lines" + (text.find("\r\n") != std::string::npos ? ", CRLF" : "") + ")";
                      if (from > 1 || to < total) head += ", lines " + std::to_string(from) + "-" + std::to_string(to) + "; pass offset to read more";
                      return text_result(head + "\n" + out);
                  } });
    t.push_back({ "search_files", "Finds lines containing some text in the files under a folder (200 matches at most). " + rootsHelp,
                  schema({ { "query", prop("string", "Text to find") },
                           { "dir", prop("string", "Folder; the first allowed folder when left out") },
                           { "pattern", prop("string", "File name wildcard such as *.js") },
                           { "ignore_case", prop("boolean", "Match regardless of case") } },
                         { "query" }),
                  [roots](const Json& args) {
                      const std::string& query = arg_string(args, "query");
                      if (query.empty()) throw ToolError("query is empty");
                      const std::string dir = resolve_path(args["dir"].as_string(), roots());
                      const std::string pattern = args["pattern"].as_string();
                      const bool fold = args["ignore_case"].as_bool();
                      const std::string needle = fold ? lower(query) : query;
                      std::string out;
                      int matches = 0;
                      std::error_code ec;
                      fs::recursive_directory_iterator it(to_path(dir), fs::directory_options::skip_permission_denied, ec), end;
                      for (; it != end && matches < kMaxMatches; it.increment(ec)) {
                          if (ec) break;
                          const std::string name = to_utf8(it->path().filename());
                          if (!name.empty() && name[0] == '.') {
                              if (it->is_directory(ec)) it.disable_recursion_pending();
                              continue;
                          }
                          if (!it->is_regular_file(ec) || (!pattern.empty() && !wildcard_match(pattern, name))) continue;
                          if (fs::file_size(it->path(), ec) > kMaxSearchBytes) continue;
                          const std::string text = text_of(to_utf8(it->path()), true);
                          const auto lines = split_lines(text);
                          for (std::size_t i = 0; i < lines.size() && matches < kMaxMatches; ++i)
                              if ((fold ? lower(lines[i]) : lines[i]).find(needle) != std::string::npos) {
                                  out += rel_path(it->path(), to_path(dir)) + ":" + std::to_string(i + 1) + ": " + lines[i].substr(0, 240) + "\n";
                                  ++matches;
                              }
                      }
                      if (!matches) return text_result("no matches under " + dir);
                      if (matches >= kMaxMatches) out += "(stopped at 200 matches)\n";
                      return text_result("folder: " + dir + "\n" + out);
                  } });
    t.push_back({ "write_file",
                  "Creates or replaces a whole file (UTF-8). The first time a file is overwritten its original is kept in the backups folder. " + rootsHelp,
                  schema({ { "path", prop("string", "File path") }, { "content", prop("string", "The complete new content") } }, { "path", "content" }),
                  [roots, commit](const Json& args) {
                      const std::string path = resolve_path(arg_string(args, "path"), roots());
                      const std::string& content = arg_string(args, "content");
                      return commit(path, content, content);
                  } });
    t.push_back({ "edit_file",
                  "Replaces old_text with new_text in a file. old_text must appear exactly once (add surrounding lines to make it unique) unless replace_all is set. Line endings follow the file's. Prefer it over write_file for changes to big files. " + rootsHelp,
                  schema({ { "path", prop("string", "File path") },
                           { "old_text", prop("string", "Exact text to replace") },
                           { "new_text", prop("string", "Replacement") },
                           { "replace_all", prop("boolean", "Replace every occurrence") } },
                         { "path", "old_text", "new_text" }),
                  [roots, commit](const Json& args) {
                      const std::string path = resolve_path(arg_string(args, "path"), roots());
                      std::string oldText = arg_string(args, "old_text"), newText = arg_string(args, "new_text");
                      if (oldText.empty()) throw ToolError("old_text is empty");
                      std::string bytes;
                      if (!read_bytes(path, bytes)) throw ToolError("Couldn't read " + path);
                      bool utf16 = false;
                      decode_file_text(bytes, utf16);
                      if (utf16) throw ToolError(path + " is UTF-16: use write_file with the whole content (it is written as UTF-8)");
                      const bool bom = bytes.compare(0, 3, "\xEF\xBB\xBF") == 0;
                      std::string text = bom ? bytes.substr(3) : bytes;
                      if (binary(text)) throw ToolError(path + " is a binary file");
                      if (text.find("\r\n") != std::string::npos && count_of(text, oldText) == 0) {
                          oldText = crlf(oldText);
                          newText = crlf(newText);
                      }
                      const std::size_t n = count_of(text, oldText);
                      if (n == 0) throw ToolError("old_text was not found in " + path + " (it must match exactly, spaces and line breaks included)");
                      if (n > 1 && !args["replace_all"].as_bool()) throw ToolError("old_text appears " + std::to_string(n) + " times in " + path + ": include more context or set replace_all");
                      if (n > 1) text = replace_all(text, oldText, newText);
                      else text.replace(text.find(oldText), oldText.size(), newText);
                      Result r = commit(path, (bom ? "\xEF\xBB\xBF" : "") + text, text);
                      if (!r.error) r.content.front().text = "replaced " + std::to_string(n) + " occurrence" + (n == 1 ? "" : "s") + "; " + r.content.front().text;
                      return r;
                  } });
    return t;
}

}
