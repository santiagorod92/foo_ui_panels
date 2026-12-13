#pragma once
#include "../ui/view.h"
#include "../core/playlist_manager_logic.h"
#include <memory>
#include <string>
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
    void on_mouse_leave() override;
    bool on_key_down(int key, unsigned mods) override;
    void on_timer(int id) override;
    void on_visibility(bool shown) override;
    void on_destroy() override;

private:
    struct Row {
        std::string name;
        size_t items = 0;
        double seconds = 0;
        bool autoplaylist = false, rename_locked = false, remove_locked = false;
    };
    enum class EditEnd { None, Commit, Cancel };

    struct Events;

    void on_enter() override { end_edit_later(EditEnd::Commit); }
    void on_escape() override { end_edit_later(EditEnd::Cancel); }

    gfx::Color col(const char* role, gfx::Color def) const;
    gfx::FontSpec font(bool bold) const;
    void schedule_refresh();
    void refresh();
    int  row_at(int y) const;
    gfx::Rect row_rect(int index) const;
    void clamp_scroll();
    void select(int index, bool activate);
    void move_selection(int to);
    void play_selected();
    void new_playlist();
    void new_autoplaylist();
    void edit_autoplaylist(int index);
    void remove_selected();
    void begin_rename(int index);
    void end_edit_later(EditEnd how);
    void finish_edit(EditEnd how);
    void plus_menu(int x, int y);
    void more_menu(int x, int y);
    ui::Menu build_menu() const;
    void run_command(int id);
    ManagerMenuState menu_state() const;
    void save_selected();

    SkinEngine* m_engine = nullptr;
    std::string m_name;
    std::unique_ptr<Events> m_events;
    std::unique_ptr<ui::TextField> m_edit;
    std::vector<Row> m_rows;
    int m_sel = -1, m_scroll = 0, m_editIndex = -1;
    int m_hover = -1;
    EditEnd m_pendingEnd = EditEnd::None;
    bool m_refreshQueued = false;
};

}
