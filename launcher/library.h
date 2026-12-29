/* The user's games: finding them, remembering favourites and what was played, and starting them. Knows nothing about the window. */
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <ctime>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

struct Game {
    std::wstring file;                  /* path of the .gam file inside the games folder. Everything remembered about a game uses this */
    std::wstring name, machine;         /* machine: as written in the .gam file, such as MPU4 */
    bool favourite = false;
    int64_t played = 0;                 /* when it was last played, in seconds since 1970. 0: never */
    int seconds = 0;                    /* how long it was played in total */
};

std::wstring data_folder();                                     /* %LOCALAPPDATA%\OpenFruit, or the folder in OPENFRUIT_DATA */
std::wstring program_folder();
std::wstring cover_path(const std::wstring &file);              /* the picture on the card of a game */
std::wstring machine_name(const std::wstring &machine);         /* MPU4 -> Barcrest MPU4 */
bool exists(const std::wstring &path);
std::string to_utf8(const std::wstring &s);
std::wstring from_utf8(const std::string &s);

struct Library {
    std::wstring folder;                /* where the user keeps the games. It is only read, never written */
    std::vector<Game> games;
    void load();                        /* settings, and the games found last time */
    void save() const;
    void replace(std::vector<Game> found);      /* the result of scan(). Keeps what is remembered */
private:
    std::map<std::wstring, Game> remembered;    /* also games that are not in the folder now, such as when a drive is not connected */
};
/* Looks through the folder. This can take seconds on a slow drive, so call it from another thread. False if the folder cannot be read. */
bool scan(const std::wstring &folder, std::vector<Game> &found);

struct Session { std::wstring file, name; HANDLE process; DWORD id; };
/* Plays a copy of the game, kept in the data folder, so the originals stay as they are. Progress is saved in the copy. edit: opens the layout of the copy in the editor instead.
   Returns an empty text, or what went wrong. This can take seconds too. */
std::wstring play(const std::wstring &folder, const Game &game, bool edit, Session &session);
/* Takes a picture of the running game for its card. False if there is nothing to see yet. */
bool take_cover(const Session &session);

