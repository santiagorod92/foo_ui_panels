#pragma once
#include <string>

namespace pui {

bool mcp_enabled();
void set_mcp_enabled(bool on);
void mcp_new_token();
bool mcp_listening();
std::string mcp_status();
std::string mcp_url();
std::string mcp_token();
std::string mcp_setup_text();

}
