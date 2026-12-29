# Panels UI (reborn)

A user interface for [foobar2000](https://www.foobar2000.org/) v2 on **Windows** (x64, ARM64,
32-bit) and **macOS**. It replaces the player's window with a **skin**: a folder with a small
script and its images that decides where every cover, button, list and text goes.

It brings back the original Panels UI, which stopped at foobar2000 0.9.5.2, so classic skins such
as **fooAvA** work again, and it runs modern themes such as **Eole** too.

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santirod)

| Album browser | Now playing |
|---|---|
| ![The Album browser layout](res/wizard/albums.png) | ![The Now playing layout](res/wizard/now-playing.png) |

## Start here

- **foobar2000** is the music player. A *user interface module* decides what its window looks
  like: the Default UI ships with it, and Panels UI can replace it.
- **Panels UI** (this component) draws whatever the active skin says. Change the skin and the
  whole player looks different.
- **[JS Panel](https://github.com/santiagorod92/foo_js_panel)** (optional) adds panels written
  in JavaScript. Themes such as Eole and CaTRoX are made of them, so they need it too.
- **[foo_navidrome](https://github.com/santiagorod92/foo_navidrome)** (optional) plays the music
  on your own Navidrome server, and Panels UI shows it like local files.

| I want to… | Install | Follow |
|---|---|---|
| Try Panels UI with a ready-made look | Panels UI | [Install](#install) below: the layout wizard opens by itself |
| Bring back **fooAvA**, the classic skin | Panels UI | [Setting up fooAvA](docs/skins.md#setting-up-fooava) |
| Use **Eole**, **CaTRoX** or another Columns UI theme | Panels UI + JS Panel | [Setting up Eole](docs/skins.md#setting-up-eole-or-another-columns-ui-theme) |
| Use a skin folder someone gave me | Panels UI | Pick its folder in *Preferences › Display › Panels UI (reborn)* |
| Have an AI assistant build or change a skin | Panels UI | [AI assistants](docs/ai-assistants.md) |

Guides written for the original Panels UI (foobar2000 0.9 forum or wiki pages) don't apply here.

## Install

1. Download `foo_ui_panels_<version>.fb2k-component` from the
   [Releases](https://github.com/santiagorod92/foo_ui_panels/releases) page. The one file works on
   every platform.
2. Double-click it (or drag it onto foobar2000) and restart foobar2000.
3. In **Preferences › Display**, pick **Panels UI (reborn)** as the *User interface module* and
   restart foobar2000 again.
4. The **layout wizard** opens: pick a ready-made layout, or **Use my own skin folder…** to load
   one you already have.

You can open the wizard again any time from **View › Panels UI › Layout wizard…**. Every setting
is in **Preferences › Display › Panels UI (reborn)**. On Linux, the Windows build runs under Wine.
The [user guide](docs/user-guide.md) has the details for each platform.

### Updates

Panels UI checks for new versions once a day and asks before installing them. To check right away,
use **View › Panels UI › Check for updates...**.

## Reporting a problem

Open an [issue](https://github.com/santiagorod92/foo_ui_panels/issues/new/choose): the form walks
you through it. In **Preferences › Display › Panels UI (reborn) › Diagnostics**, turn on
**Verbose logging**, make the problem happen again, then click **Copy Diagnostics** and paste the
result into the issue. Personal details such as your user name are removed.

## Documentation

| Guide | What's in it |
|---|---|
| [User guide](docs/user-guide.md) | Installing on each platform, the layout wizard, updates, logs and diagnostics |
| [Setting up skins and themes](docs/skins.md) | fooAvA, other `.pui` skins, Eole and other Columns UI themes |
| [Customizing a skin](docs/customizing-skins.md) | Changing colours, fonts and the layout of a skin |
| [Skin configuration reference](docs/skin-configuration.md) | Every `foo_ui_panels.ini` setting |
| [Script functions](docs/SCRIPT_FUNCTIONS.md) | Every `$function` a skin script can use |
| [What Panels UI supports](docs/features.md) | The full feature list |
| [With JS Panel and foo_navidrome](docs/js-panel-and-navidrome.md) | Scripted panels, Columns UI layouts and your Navidrome music |
| [AI assistants (MCP)](docs/ai-assistants.md) | Letting Claude, Cursor, VS Code and others work on your skins |
| [About](docs/about.md) | Why this project exists, thanks and roadmap |
| [Development](docs/development.md) | Building from source, tests and contributing |

## Thanks

To **Terrestrial**, author of the original Panels UI, and to **dawxxx666**, author of the fooAvA
skin, the reason this project exists. More in [About](docs/about.md).

## Support

Panels UI is free and open source, and I build it in my spare time. If it's useful to you,
you can buy me a coffee on [Ko-fi](https://ko-fi.com/santirod): it helps me keep testing on every
platform, follow foobar2000 SDK updates and add what the community asks for.

## License

The component's source code is released under the [MIT License](LICENSE). It includes
[miniz](https://github.com/richgel999/miniz) 3.1.2 (MIT, `third_party/miniz/LICENSE`) and
[bzip2](https://sourceware.org/bzip2/) 1.0.8 (BSD-style, `third_party/bzip2/LICENSE`).
fooAvA and its artwork belong to dawxxx666, who licenses them under CC BY-NC-SA 3.0.
