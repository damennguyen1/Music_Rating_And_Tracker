# Music Rating and Tracker

COP 3003, Team 1: Nate Haas, Damen Nguyen, Sid Dcosta

A Qt desktop app for keeping your own 1–10 ratings of the songs, albums, and
artists you listen to, and seeing them ranked. Nothing is streamed or pulled from
an online service; everything in the library is something the user added.

## Three user tasks

1. **Add and rate music.** Click **Add Song**, **Add Album**, or **Add Artist** and
   enter the title (or name), the artist (songs and albums), the track count
   (albums), or the genre (artists), plus a rating from 1 to 10. The new item
   appears in the table.
2. **Browse the library by type.** Use the **Show:** dropdown to list All, Song,
   Album, or Artist items.
3. **See items ranked.** Click **Top Songs**, **Top Albums**, or **Top Artists**
   to see that type ordered from highest to lowest rating. Items with the same
   rating stay in the order they were added.

**Save** and **Load** keep the library between runs:

- **Save** asks for a profile name the first time, then writes
  `profiles/<name>.json`.
- **Load** lists saved profiles and can create or delete one.
- When the app starts, it opens the first saved profile. If there is none, it
  shows sample music.

## Build environment

These are the tools the current version was built and checked with:

| | |
|---|---|
| Operating system | Windows 11 (64-bit) |
| Compiler | MinGW-w64 g++ 13.1.0 (`mingw1310_64`, installed with Qt) |
| C++ standard | C++20 |
| Framework | Qt 6.12.0, `mingw_64` kit, Qt Widgets module |
| Build tools | CMake 3.30.5 and Ninja 1.12.1 (both installed with Qt) |
| Other dependencies | None. Saving uses Qt's built-in JSON classes. |

To install, run the Qt Online Installer and select **Qt 6.12.0 → MinGW 13.1.0
64-bit**, plus **Developer and Designer Tools → MinGW 13.1.0 64-bit, CMake,
Ninja**. The steps below assume Qt is installed at `C:\Qt`. If it is somewhere
else, change the paths.

## Build and run

### Command line (PowerShell)

From the repository folder:

```powershell
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.12.0\mingw_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:PATH"
cmake -S . -B out/build/mingw-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build out/build/mingw-debug
cd out/build/mingw-debug
.\MusicTracker.exe
```

After each build, CMake runs `windeployqt` to copy the Qt DLLs next to
`MusicTracker.exe`, so you can also start it by double-clicking.

### Qt Creator

1. Open `CMakeLists.txt` with **File → Open File or Project**.
2. Select the **Desktop Qt 6.12.0 MinGW 64-bit** kit and click **Configure
   Project**.
3. Press **Run** (Ctrl+R).

`CMakeUserPresets.json` holds one developer's local Qt paths. If it doesn't match
your setup, ignore it and pick the kit in Qt Creator, or use the command line
above.

## Files

| File | Purpose |
|---|---|
| `MusicItem.h` | Abstract base class `MusicItem` (title, rating, 1–10 check), the `MusicLibrary` type, the `addUniqueItem` template, and ranking helpers |
| `Song.h`, `Album.h`, `Artist.h` | Derived classes and their `addSong`, `addAlbum`, `addArtist` overloads (one takes values, one reads console input, one opens Qt dialogs) |
| `MusicPersistence.h` | Saving and loading profiles as JSON |
| `MusicTracker.cpp` | `MainWindow` (the GUI) and `main` |
| `MusicTracker.ui` | Qt Designer layout for the main window |
| `CMakeLists.txt`, `CMakePresets.json` | Build configuration |

## Error handling

- The constructors reject an empty title, artist, or genre, a rating outside
  1–10, and a track count below 1. They do this by throwing
  `std::invalid_argument`.
- Adding a duplicate throws before the library changes. A duplicate has the same
  type, title, and artist; capitalization is ignored.
- The GUI catches these errors and shows a warning. The table keeps its rows.
- Loading is all-or-nothing. If any item in a save file is invalid, Load shows the
  error and keeps the current library.

## Known limitations

- Nothing is saved automatically. Click **Save** before closing or changes are lost.
- The `profiles` folder is created in the folder the app is run from. If you start
  the app from a different folder, it won't see profiles saved earlier.
- You can't edit or delete an item from the table. To change a rating, edit the
  save file or rebuild the profile.
- There is no search or sorting by title.
- If the saved profile can't be loaded when the app starts, it shows sample music
  without an error message.
- `MusicItem.h`, `Song.h`, and `Album.h` still contain helper functions from the
  earlier console version (`printMenu`, `showTopSongs`, the console `addSong`
  overload). The GUI does not use them.
- Only built and tested on Windows with the MinGW kit. MSVC builds were used
  earlier in the project but haven't been rechecked for this version.
