#pragma once
#include "../fb2k.h"
#include "../gfx/canvas.h"
#include "../ui/view.h"
#include "builtin_skin.h"
#include "i18n.h"
#include "js_panel_api.h"
#include "log.h"
#include "button.h"
#include "pvars.h"
#include "script_runtime.h"
#include "script_util.h"
#include "skin_config.h"
#include "ui_logic.h"
#include <vector>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <memory>
#include <optional>

namespace pui {

PvarMap load_all_pvars();
void save_all_pvars(const PvarMap& pvars);

class PopupView;
class PrefsModel;
struct DiagnosticsInfo;

class SkinEngine {
public:
    SkinEngine();
    ~SkinEngine();

    void set_main_window(ui::MainWindow* w);
    ui::MainWindow* main_window() const { return m_main; }
    void set_base_dir(const std::string& dir) { m_st.base = dir; }
    bool load(const char* script);

    bool load_skin(const std::string& dir);
    void check_skin_changes();
    const SkinConfig& config() const { return m_st.cfg; }

    void draw_script(gfx::Canvas& cv, int w, int h,
                     const service_ptr_t<titleformat_object>& script,
                     const metadb_handle_ptr& track,
                     std::vector<Button>* capture = nullptr,
                     int hoverX = -1, int hoverY = -1,
                     std::vector<Placement>* placementsOut = nullptr);

    void host_child_panel(const Placement& p, int offsetX, int offsetY);

    void hide_child_panel(const std::string& name);

    bool panel_command(const std::string& args);
    std::string panel_name(const void* native) const;
    bool panel_rect(const std::string& name, gfx::Rect& out) const;
    bool panel_transparent(const std::string& name) const;
    bool panel_backdrop(const std::string& name, uint32_t* pargb, int w, int h) const;
    bool panel_ui_colour(const std::string& name, int kind, gfx::Color& out) const;
    bool panel_ui_font(const std::string& name, int kind, ConfigFont& out, bool or_default = true) const;
    bool panel_font(const std::string& name, const std::string& kind, ConfigFont& out) const;
    bool dark_appearance() const { return m_dark; }

    void render(gfx::Canvas& cv, int width, int height);
    std::string eval_text(const std::string& expr);

    void save_pvars();

    static const std::vector<SkinEngine*>& live();
    void reload_skin();
    static void reload_all();

    void show_layout_wizard();
    void close_layout_wizard();
    bool in_layout_wizard() const { return m_wizard; }

    bool mini_mode_available() const;
    bool in_mini_mode() const;
    void toggle_mini_mode();

    std::vector<std::pair<std::string, std::string>> skin_commands() const;
    bool run_actions(const std::string& actions);

    void focus_next_panel(const std::string& from, bool back);

    bool handle_click(int x, int y);

    bool windowless_mouse(int kind, int x, int y, unsigned mask);
    bool windowless_wheel(int x, int y, int step);
    bool windowless_key(const void* native_event);
    int windowless_drag(int kind, int x, int y, unsigned keys, int effects, const void* native_data);
    int windowless_cursor() const;

    bool update_hover(int x, int y);
    bool over_button(int x, int y) const;
    bool press(int x, int y);
    bool release_press();

    bool run_button_action(const std::string& action);

    void set_rating(const metadb_handle_ptr& track, int stars);

    void repaint_all();

    static bool playback_ticking();

    void show_tray_menu();

    static void add_files(const std::vector<std::string>& paths, t_size at = pfc_infinite, const GUID& into = pfc::guid_null);

    t_size selected_playlist() const;
    t_size shown_playlist() const;
    void select_playlist(t_size index, const void* owner);
    bool owns_selection(const void* owner) const { return m_selectedPlaylist && m_selectionOwner == owner; }
    void follow_active_playlist() { m_selectedPlaylist.reset(); }
    void activate_playlist(t_size index);
    void activate_shown_playlist();
    void refresh_playlist_follow();
    bool following_playlist_visible() const;

    bool theme_color(gfx::Color& out) const;

    void complete_onboarding();

    const std::string& base_dir() const { return m_st.base; }
    int theme_index() const;
    std::string asset(const std::string& key, int n = 0) const;
    gfx::Color color(const char* panel, const char* role, gfx::Color def) const;
    bool configured_color(const char* panel, const char* role, gfx::Color& out) const;
    Placement remap_panel(const Placement& p) const;
    bool is_lyrics_panel(const std::string& name) const;
    const PvarMap& pvars() const { return m_st.pvars; }
    std::string get_pvar(const std::string& k) const { auto it = m_st.pvars.find(k); return it == m_st.pvars.end() ? std::string() : it->second; }

    std::string background_path() const;
    int background_alpha() const;
    bool draw_canvas_background(gfx::Canvas& cv, const ui::ViewHost& host) const;

    void snapshot_canvas(gfx::Canvas& cv, int w, int h);
    bool draw_canvas_snapshot(gfx::Canvas& cv, const ui::ViewHost& host) const;
    void refresh_overlays();

    void store_panel_frame(const std::string& name, gfx::ImagePtr frame, const gfx::Rect& bounds);
    gfx::ImagePtr backdrop_for(const gfx::Rect& r, int& originX, int& originY) const;

    std::string view_state(const std::string& key) { return pvar_str("_view." + key); }
    void set_view_state(const std::string& key, const std::string& value) {
        if (!m_pvars_loaded) { load_pvars(); m_pvars_loaded = true; }
        m_st.pvars["_view." + key] = value;
    }
    void request_scroll_to_track(const metadb_handle_ptr& track) { m_scrollToTrack = track; }
    metadb_handle_ptr take_scroll_to_track() {
        metadb_handle_ptr t = m_scrollToTrack;
        m_scrollToTrack.release();
        return t;
    }

    int pvar_int(const std::string& key, int def);
    std::string pvar_str(const std::string& key);
    void set_pvar(const std::string& key, const std::string& value);
    std::string published_value(const std::string& key) const;
    void publish_value(const std::string& key, const std::string& value);

    std::string read_panel_script(const std::string& name);
    std::string read_panel_script_raw(const std::string& name);
    bool save_panel_script(const std::string& name, const std::string& text);

    struct ScriptProblem {
        std::string msg;
        bool serious;
        std::string detail;
        std::string text() const { return detail.empty() ? msg : msg + ": " + detail; }
        std::string shown() const { return detail.empty() ? std::string(tr(msg)) : std::string(tr(msg)) + ": " + detail; }
    };
    const std::vector<ScriptProblem>& script_problems(const std::string& label) const;
    void add_script_problem(const std::string& label, const std::string& msg, bool serious = true);
    std::string panel_script_label(const std::string& name) const { return script_label(panels_dir() + "/" + name + ".txt"); }
    std::string main_script_label() const { return m_mainPath.empty() ? std::string() : script_label(m_mainPath); }
    gfx::Rect draw_problem_marker(gfx::Canvas& cv, int w, int h, const std::string& label, bool bottom = false);
    std::string problem_tooltip(const std::string& label) const;
    void open_main_script_editor();

    void destroy_panels();

    void describe(DiagnosticsInfo& d) const;

private:
    friend class SkinHook;
    void diagnose_script(const std::string& where, const std::string& text);
    void report_once(const std::string& msg);
    std::set<std::string> m_reported;
    std::map<std::string, std::vector<ScriptProblem>> m_problems;
    gfx::Rect m_problemMarker;

    using FileTimes = std::map<std::string, std::filesystem::file_time_type>;
    FileTimes scan_skin_files() const;
    bool load_main_script();
    std::string panels_dir() const { return m_st.base + "/" + m_st.cfg.str("panels", "panels"); }
    std::string panel_script(const std::string& panel, const char* key = "script") const;
    std::string script_label(const std::string& path) const;
    void seed_pvars();
    void apply_skin_size();
    std::string m_mainPath;
    FileTimes m_fileTimes;
    unsigned long long m_nextScan = 0;
    bool m_dark = true;
    std::string m_popupFile;
    unsigned long long m_previewAt = 0, m_previewBy = 0;
    void save_preview();

    void load_pvars();
    void hide_unrequested_panels();
    void notify_state();
    PvarMap m_stateNotified;
    void dispatch_placement(const Placement& p, int offsetX, int offsetY);

    using Kind = PanelKind;
    class WindowlessHost final : public js_panel::js_panel_windowless_host {
    public:
        WindowlessHost(SkinEngine* e, std::string name) : m_e(e), m_name(std::move(name)) {}
        void* native_window() override;
        void to_native(int& x, int& y) override;
        bool visible() override;
        void invalidate(int x, int y, int w, int h) override;
        void set_cursor(int idc) override;
        void set_tooltip(const char* text) override;
        void capture_mouse(bool) override {}
        void take_focus() override;

    private:
        SkinEngine* m_e;
        std::string m_name;
    };
    struct Windowless {
        std::unique_ptr<WindowlessHost> host;
        service_ptr_t<js_panel::js_panel_windowless> panel;
        ~Windowless() { if (panel.is_valid()) panel->detach(); }
    };
    struct Slot {
        Kind kind = Kind::Embedded;
        std::unique_ptr<ui::View> view;
        std::unique_ptr<ui::ViewHost> host;
        std::unique_ptr<ui::EmbeddedPanel> embedded;
        std::unique_ptr<Windowless> windowless;
        gfx::Rect rect;
        bool shown = false;
        void show(bool v) { shown = v; if (host) host->show(v); if (embedded) embedded->show(v); }
        void place(const gfx::Rect& r, bool top) { rect = r; if (host) host->set_bounds(r, top); if (embedded) embedded->set_bounds(r, top); }
    };
    Slot* ensure_slot(const std::string& name, Kind kind, const Placement& p);
    bool panel_windowless(const std::string& name, const std::string& type) const;
    std::unique_ptr<Windowless> create_windowless(const std::string& name);
    void paint_windowless(gfx::Canvas& cv, const Placement& p);
    Slot* windowless_slot(const std::string& name);
    std::string windowless_at(int x, int y) const;
    void focus_windowless(const std::string& name);
    std::vector<std::string> m_wlOrder;
    std::string m_wlHover, m_wlCapture, m_wlFocus, m_wlDrag;
    int m_wlCursor = 0;
    bool m_rendering = false;

    bool m_pvars_loaded = false;
    PvarMap m_pvarsNotified;
    bool m_wizard = false;
    bool m_sizeDue = false;
    std::string first_run_setup(const std::string& dir);
    void apply_skin_choice(PrefsModel& prefs);
    ui::MainWindow* m_main = nullptr;
    std::optional<GUID> m_selectedPlaylist;
    const void* m_selectionOwner = nullptr;
    service_ptr_t<titleformat_object> m_script;
    ScriptState m_st;
    std::map<std::string, service_ptr_t<titleformat_object>> m_evalcache;
    gfx::ImagePtr m_snapshot;
    struct PanelFrame { gfx::ImagePtr img; gfx::Rect bounds; };
    std::map<std::string, PanelFrame> m_frames; mutable std::mutex m_framesMx;
    int m_hoverX = -1, m_hoverY = -1;
    int m_pressX = -1, m_pressY = -1;
    void draw_button_feedback(gfx::Canvas& cv) const;
    std::map<std::string, service_ptr_t<titleformat_object>> m_subcache;
    std::map<std::string, Slot> m_panels;
    std::set<std::string> m_childShown;
    PanelOverrides m_panelOverrides;
    std::string m_creatingPanel;
    metadb_handle_ptr m_scrollToTrack;
    std::unique_ptr<PopupView> m_popup;
    std::unique_ptr<ui::ViewHost> m_popupHost;

    struct PlayEvents : play_callback_impl_base {
        explicit PlayEvents(SkinEngine* e);
        SkinEngine* m_e;
        void on_playback_new_track(metadb_handle_ptr) override {
            log::info("playback", "new track");
            m_e->repaint_all();
        }
        void on_playback_stop(play_control::t_stop_reason) override { m_e->repaint_all(); }
        void on_playback_seek(double) override { m_e->repaint_all(); }
        void on_playback_pause(bool) override { m_e->repaint_all(); }
        void on_playback_edited(metadb_handle_ptr) override { m_e->repaint_all(); }
        void on_playback_dynamic_info_track(const file_info&) override { m_e->repaint_all(); }
        void on_volume_change(float) override { m_e->repaint_all(); }
    };
    std::unique_ptr<PlayEvents> m_playEvents;
};

}
