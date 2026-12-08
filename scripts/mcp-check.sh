#!/usr/bin/env bash
usage() {
  cat <<'USAGE'
Usage: scripts/mcp-check.sh URL TOKEN [PNG]
Drives Panels UI's MCP server (View > Panels UI > MCP server) with curl, as an AI client would,
against the tests/skins/mcp skin as the active skin: refuses a request without the token,
initialize, tools/list, get_skin, read_file, search_files, edit_file (a colour; the skin reloads with no
script problems), lint_skin, set_variable / get_variables / eval_titleformat, click (the skin's button
sets a pvar), get_script_reference, a write outside the allowed folders (refused), read_log and
screenshot_window (written to PNG). MCP_CHECK_VERBOSE=1 prints each answer. Prints one line per step
and exits non-zero on the first failure.
USAGE
}
case "${1:-}" in -h|--help|'') usage; exit 0 ;; esac

set -euo pipefail
URL="$1" TOKEN="${2:?TOKEN}" PNG="${3:-}"
ID=0

post() {
  curl -sS -m 40 -H "Authorization: Bearer $TOKEN" -H 'Content-Type: application/json' -H 'Accept: application/json, text/event-stream' --data-binary "$1" "$URL"
}
call() {
  ID=$((ID + 1))
  post "{\"jsonrpc\":\"2.0\",\"id\":$ID,\"method\":\"tools/call\",\"params\":{\"name\":\"$1\",\"arguments\":$2}}"
}
expect() {
  local what="$1" out="$2" re="$3"
  [ "${MCP_CHECK_VERBOSE:-0}" = 1 ] && printf '  <<   %s\n' "$(head -c 600 <<<"$out")"
  if grep -aEq "$re" <<<"$out"; then echo "  ok   mcp $what"; else echo "  FAIL mcp $what: $(head -c 400 <<<"$out")"; exit 1; fi
}

status="$(curl -s -o /dev/null -w '%{http_code}' -m 10 -H 'Content-Type: application/json' --data-binary '{"jsonrpc":"2.0","id":0,"method":"ping"}' "$URL")"
expect "refuses no token" "$status" '^401$'
expect initialize "$(post '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"mcp-check","version":"1"}}}')" '"protocolVersion":"2025-06-18".*"name":"foo_ui_panels"'
expect tools/list "$(post '{"jsonrpc":"2.0","id":2,"method":"tools/list"}')" '"name":"get_skin".*"name":"screenshot_window".*"name":"edit_file"'
expect get_skin "$(call get_skin '{}')" '\\"skin\\":\\"pui-mcp-test\\".*\\"problems\\":\{\}'
expect read_file "$(call read_file '{"path":"main.txt"}')" 'MCPTEST clicks'
expect search_files "$(call search_files '{"query":"textbutton"}')" 'main[.]txt:5: '
expect edit_file "$(call edit_file '{"path":"main.txt","old_text":"brushcolor-200-120-40","new_text":"brushcolor-40-200-90"}')" 'replaced 1 occurrence.*skin reloaded.*script problems: none.*"isError":false'
expect "edit_file needs a unique match" "$(call edit_file '{"path":"main.txt","old_text":"drawrect","new_text":"x"}')" 'appears 2 times.*"isError":true'
expect lint_skin "$(call lint_skin '{}')" '"isError":false'
expect set_variable "$(call set_variable '{"name":"mcp.test","value":"42"}')" 'mcp.test = 42'
expect get_variables "$(call get_variables '{"prefix":"mcp."}')" '\\"mcp.test\\":\\"42\\"'
expect eval_titleformat "$(call eval_titleformat '{"expression":"$getpvar(mcp.test)-$add(1,2)"}')" '"text":"42-3"'
expect click "$(call click '{"x":60,"y":175}')" 'ran the button'
expect "button set the pvar" "$(call eval_titleformat '{"expression":"$getpvar(mcp.clicks)"}')" '"text":"1"'
expect "click on nothing" "$(call click '{"x":5,"y":5}')" 'no skin button'
expect get_script_reference "$(call get_script_reference '{"topic":"functions"}')" 'panel\(name,type,x,y,w,h\)'
expect "write_file refuses a path outside" "$(call write_file '{"path":"../../../../../../../../../../mcp-outside.txt","content":"x"}')" 'outside the folders.*"isError":true'
expect read_log "$(call read_log '{"lines":20}')" 'log: .*foo_ui_panels'
shot="$(call screenshot_window '{}')"
expect screenshot_window "$shot" '"type":"image","data":"iVBOR[^"]+","mimeType":"image/png".*[0-9]+x[0-9]+'
if [ -n "$PNG" ]; then
  sed -E 's/.*"data":"([^"]+)".*/\1/' <<<"$shot" | base64 --decode > "$PNG"
  echo "  ok   mcp screenshot written to $PNG"
fi
echo "mcp: all checks passed"
