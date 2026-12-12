#pragma once
#include "labels.hpp"
#include <array>
#include <string_view>
#include <vector>
#include <string>
#include <cstddef>
namespace ui040 {
enum class Language { German, English };
enum class Direction { Up, Down, Left, Right };
enum class Page { Home, Player, Equipment, Time, Travel, Shop };
enum class Action { None, Locked, LanguageChanged, Opened, Back, Closed };
struct Rect { int x,y,w,h; };
struct Color { int r,g,b,a; };
enum class Kind { Fill, Outline, Text, Image, Circle, Line };
struct Draw { Kind kind; Rect rect; Color color; int detail; std::string text; bool centered=false; };
struct Tile { Rect rect; Label title, subtitle; };
inline constexpr std::array<Tile,16> tiles = {{
 {{882,22,83,32},{"DE","DE"},{"",""}},{{970,22,83,32},{"EN","EN"},{"",""}},
 {{24,82,506,64},{"Spieler","Player"},{"Spielerfähigkeiten","Player abilities"}},
 {{550,82,506,64},{"Ausrüstung & Kampf","Equipment & Combat"},{"Inventar und Kampfeffekte","Inventory and combat"}},
 {{24,156,506,64},{"Tageszeit","Time Control"},{"4 Tageszeiten","4 times of day"}},
 {{550,156,506,64},{"Alter wechseln","Switch Age"},{"Kind / Erwachsen","Child / Adult"}},
 {{24,230,506,64},{"Easy Mode","Easy Mode"},{"AUS · Gesperrt","OFF · Locked"}},
 {{550,230,506,64},{"Teleportation","Teleportation"},{"31 Reiseziele","31 destinations"}},
 {{24,339,336,88},songs_labels[0],{"X: Gesperrt","X: Locked"}},{{372,339,336,88},songs_labels[1],{"X: Gesperrt","X: Locked"}},{{720,339,336,88},songs_labels[2],{"X: Gesperrt","X: Locked"}},
 {{24,438,336,88},songs_labels[3],{"X: Gesperrt","X: Locked"}},{{372,438,336,88},songs_labels[4],{"X: Gesperrt","X: Locked"}},{{720,438,336,88},songs_labels[5],{"X: Gesperrt","X: Locked"}},
 {{25,530,80,62},{"Shop","Shop"},{"",""}},{{975,530,80,62},{"Epona","Epona"},{"",""}}
}};
struct State {
 Language language=Language::German;
 Page page=Page::Home;
 int focus=2, parent=2, row=0;
 bool visible=true;
 Action last=Action::None;
};
int next_focus(int id, Direction direction);
int count(Page page);
Label row_label(Page page,int index);
void move(State&,Direction);
Action activate(State&);
Action back(State&);
void toggle(State&);
bool load_language(State&, const std::string& path);
bool save_language(const State&, const std::string& path);
std::vector<Draw> render(const State&);
}
