#pragma once
#include "mcp.h"
#include <functional>
#include <string>
#include <vector>

namespace pui::mcp {

struct FilePolicy {
    std::function<std::vector<std::string>()> roots;
    std::function<std::string(const std::string& path, const std::string& text)> check;
    std::function<std::string(const std::string& path)> after_write;
    std::string backupDir;
    std::string where;
};

std::vector<Tool> file_tools(FilePolicy policy);

std::string resolve_path(const std::string& path, const std::vector<std::string>& roots);
std::string decode_file_text(const std::string& bytes, bool& utf16);
bool wildcard_match(const std::string& pattern, const std::string& name);

}
