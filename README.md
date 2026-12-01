# A Call from Tomorrow

A short sci-fi puzzle game about shifting through time, made for [Game Off 2026](https://itch.io/jam/game-off-2026). The theme is **SHIFT**.

## Story

In 2089, Captain Hale and her crew, 34 people in all, disappear from Meridian Station. Her last message to her six-year-old son, Rin, is: "We will see each other again."

Thirty years later, Rin is an investigator, and he's finally allowed to go to the station and look for answers. Then an unknown voice calls.

## Screenshots

| | |
|---|---|
| ![Rin's red rocket flying toward Meridian Station in 2119](docs/screenshots/arrival.png) | ![A glitching sound wave above a message from an unknown voice](docs/screenshots/unknown_voice.png) |
| ![Rin in the Entry Chamber in the Future, with glowing purple cracks](docs/screenshots/entry_chamber_future.png) | ![Rin in the Research Laboratory in the Past, with warm lights](docs/screenshots/laboratory_past.png) |

## Play the game

### In your browser

You don't need to install anything, but you do need a computer with a keyboard.

1. Open **[A Call from Tomorrow on itch.io](https://neelarghya.itch.io/a-call-from-tomorrow)**.
2. Click **Run game** and wait for it to load.
3. Click the game once so it can use your keyboard. Turn your sound on if you can.
4. Press **E** to start.

To play in fullscreen, use the button in the bottom-right corner of the game. If the keys stop working, click the game again. If the game doesn't load, refresh the page or try an up-to-date version of Chrome.

### On Windows

1. Download `ACallFromTomorrow-windows.zip` from the [itch.io page](https://neelarghya.itch.io/a-call-from-tomorrow).
2. Right-click the ZIP and choose **Extract All**. Keep all the extracted files in the same folder.
3. Open `ACallFromTomorrow.exe`, then press **E** to start.

## How to play

Each room exists in the **Past**, the **Present** and the **Future**. Shift between them to find clues and solve puzzles.

| Key | Action |
|---|---|
| WASD or arrow keys | Move |
| E | Use, read and continue |
| Shift or Space | Shift time |
| Q | Go back a page |
| R | Reset the room (crate puzzle only) |

You need a keyboard to play.

## Build the game

The game uses **Godot 4.7.2**, with gameplay written in **C++ using GDExtension**. You need Python, SCons, Git and a C++ compiler. These steps use MinGW on Windows. [CPP_SETUP.md](CPP_SETUP.md) explains the setup in more detail, but some of its code examples are from early in the project.

Run these commands in PowerShell from the project folder. Replace `C:\path\to\godot_console.exe` with the path to your Godot console program.

```powershell
git clone https://github.com/godotengine/godot-cpp.git extension/godot-cpp
git -C extension/godot-cpp checkout 2bb1acf6f8ae1ce96ac7b9ba3a10b499c59c49ec
cd extension
& "C:\path\to\godot_console.exe" --headless --dump-extension-api --quit
```

### Windows

In the same `extension` folder, run:

```powershell
python -m SCons platform=windows target=template_debug arch=x86_64 use_mingw=yes custom_api_file=extension_api.json -j4
```

Then open the project in Godot and press F5. Before exporting the Windows version, run the command again with `target=template_release`. You also need Godot's 4.7.2 export templates.

### Web

> **Use a separate copy of the project for the web build, with its own `godot-cpp` folder.** Web builds create 32-bit files in `godot-cpp/gen`. If a 64-bit Windows build uses those files, it will finish, but the library will crash Godot.

1. In the web copy, follow the setup steps above.
2. Install and activate [Emscripten](https://emscripten.org/docs/getting_started/downloads.html). Godot's 4.7.2 web template reports version 4.0.20. The jam's web build was made with 4.0.11.
3. In the web copy's `extension` folder, run:

   ```powershell
   python -m SCons platform=web target=template_release arch=wasm32 threads=no custom_api_file=extension_api.json -j4
   ```

4. Copy the Windows `.dll` files from the Windows copy's `bin` folder to the web copy's `bin` folder. The Godot editor needs the debug library to open the project.
5. Install Godot's 4.7.2 export templates, and create a `build/web` folder in the web copy. Open the web copy in Godot and export the **Web** preset as a release, with **Export With Debug** off. The preset has Extensions Support on and Thread Support off, so the game doesn't need special cross-origin isolation headers.
6. To upload it to itch.io, put everything inside `build/web` in a ZIP, with `index.html` at the top level.

## Project folders

| Folder | Contents |
|---|---|
| `extension/src` | C++ gameplay code, including art drawn in code |
| `scenes` | Rooms, settings and story text |
| `assets` | Sounds, handwriting, fonts and early concept art |
| `tools` | Python scripts for sounds, handwriting fonts and checking crate puzzles |
| `docs` | Design document and development notes (**contains story and puzzle spoilers**) |

## Credits

- **Game:** [NeelarghyaK](https://github.com/NeelarghyaK)
- **Sound:** a mix of original recordings and sounds generated with Python scripts
- **Handwritten notes:** fonts made from photos of real handwriting
- **Made with:** [Godot Engine](https://godotengine.org) and [godot-cpp](https://github.com/godotengine/godot-cpp)
