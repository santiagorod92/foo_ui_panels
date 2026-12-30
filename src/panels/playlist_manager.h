#pragma once
#include "../core/ui_logic.h"
#include "../ui/view.h"
#include "../core/playlist_manager_logic.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pui {

class SkinEngine;

class PlaylistManager : public ui::View, private ui::TextFieldDelegate {
public:
    PlaylistManager(SkinEngine* engine, std::string name);
    ~PlaylistManager() override;

    void on_attached() override;
    void paint(gfx::Canvas& cv) override;
    void on_resize(int, int) override;
    void on_wheel(int x, int y, float notches) override;
    void on_mouse_down(const ui::MouseEvent& e) override;
    void on_mouse_move(int x, int y, unsigned mods, bool left) override;
    void on_mouse_up(const ui::MouseEvent& e) override;
    void on_mouse_leave() override;
    bool on_key_down(int key, unsigned mods) override;
    void on_timer(int id) override;
    void on_visibility(bool shown) override;
    void on_destroy() override;

    void show_activated(size_t playlist);

private:
    struct Row {
        std::string name;
        size_t items = 0;
        double seconds = 0;
        unsigned long long bytes = 0;
        bool autoplaylist = false, rename_locked = false, remove_locked = false;
    };
    struct Stats { double seconds = 0; unsigned long long bytes = 0; };
    enum class EditEnd { None, Commit, Cancel };

    struct Events;

    void on_enter() override { end_edit_later(EditEnd::Commit); }
    void on_escape() override { end_edit_later(EditEnd::Cancel); }

    gfx::Color col(const char* role, gfx::Color def) const;
    gfx::FontSpec font(bool bold) const;
    ManagerLayout layout_for(int width) const {
        ManagerLayout l = manager_layout(width, m_widths, m_shown);
        l.header_h = ui_scaled(l.header_h);
        l.row_h = ui_scaled(l.row_h);
        return l;
    }
    std::string widths_key() const { return "manager.widths." + m_name; }
    std::string columns_key() const { return "manager.columns." + m_name; }
    void header_menu(int x, int y);
    void schedule_refresh();
    void mark_dirty(size_t playlist);
    void refresh();
    int  row_at(int y) const;
    gfx::Rect row_rect(int index) const;
    gfx::Rect edit_rect(int index) const;
    void clamp_scroll();
    void select(int index);
    void activate_selected();
    void new_playlist();
    void new_autoplaylist();
    void edit_autoplaylist(int index);
    void remove_row(int index);
    void begin_rename(int index);
    int  edit_target() const;
    void end_edit_later(EditEnd how);
    void finish_edit(EditEnd how);
    void plus_menu(const ToolbarButtons& t);
    void more_menu(int x, int y, int target, bool above);
    ui::Menu build_menu(int target) const;
    void run_command(int id, int target);
    ManagerMenuState menu_state(int index) const;
    void save_row(int index);

    SkinEngine* m_engine = nullptr;
    std::string m_name;
    std::unique_ptr<Events> m_events;
    std::unique_ptr<ui::TextField> m_edit;
    std::vector<Row> m_rows;
    std::unordered_map<std::string, Stats> m_cache;
    std::unordered_set<std::string> m_dirty;
    bool m_dirtyAll = false;
    int m_sel = -1, m_scroll = 0, m_editIndex = -1, m_menuRow = -1;
    GUID m_editGuid{};
    bool m_editHasGuid = false;
    std::string m_editOrigName;
    ToolbarHit m_hover = ToolbarHit::None;
    ManagerWidths m_widths;
    ManagerColumns m_shown;
    ManagerColumn m_rsCol = ManagerColumn::None;
    int m_rsX = 0, m_rsW = 0;
    bool m_resizeCursor = false;
    EditEnd m_pendingEnd = EditEnd::None;
    bool m_refreshQueued = false, m_followActive = false;
};

}
