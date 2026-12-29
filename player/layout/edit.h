// Changing a layout: what the settings of an item are called, and changes that can be undone. Knows nothing about windows.
#pragma once
#include "layout.h"
#include <utility>
enum class What { NUMBER, YES, COLOUR, WINDOW_COLOUR, TEXT, PICTURE, FONT, LAMP, KEY, LEFT, TOP, WIDTH, HEIGHT, ITEM_NUMBER, BLOCK };      // COLOUR is 0xAARRGGBB, WINDOW_COLOUR 0xBBGGRR or 0xFF0000nn
struct Property { std::string name; What what; bool own; int tag; uint32_t usual; };    // LAMP: tag is which of its lamps. usual: what a number is when the item does not have it
const char *kind_name(Kind kind);
const std::vector<Kind> &kinds_to_add();
Item new_item(Kind kind, const Layout &layout);                                         // the next free number for a reel
std::vector<Property> properties(const Item &item);                                     // in the order to show them
uint32_t property_value(const Item &item, const Property &p); void set_property(Item &item, const Property &p, uint32_t value);      // those with numbers
std::vector<int> connections(const Item &item, int count);                              // the numbers of the lamps or digits. -1: always on, -2: none
void connect(Item &item, const std::vector<int> &numbers);
// Every change goes through here. Between begin and the next one is one step to undo.
class Editing {
public:
    explicit Editing(Layout &l) : layout(l) {}
    void begin() { fresh = true; }
    Item &change(size_t i);                                                             // the item, to change anything in it
    void place(size_t i, int left, int top, int width, int height);
    void add(size_t at, Item item); void remove(size_t i); void move(size_t from, size_t to);       // later items are in front
    bool undo() { return back(done, undone); } bool redo() { return back(undone, done); }
    bool changed() const { return done.size() != saved; } void now_saved() { saved = done.size(); }
private:
    struct Step { enum { CHANGED, PLACED, ADDED, REMOVED, MOVED } what; size_t at, to; Item item; };
    using Steps = std::vector<Step>; static constexpr size_t MOST = 200;
    void keep(Step s); static void turn_round(Layout &l, Step &s); bool back(std::vector<Steps> &from, std::vector<Steps> &to);
    Layout &layout; std::vector<Steps> done, undone; size_t saved = 0; bool fresh = true;
};
