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
enum class Action { None, Locked, LanguageChanged, Opened, Back, Closed, Simulated };
struct Rect { int x,y,w,h; };
struct Color { int r,g,b,a; };
enum class Kind { Fill, Outline, Text, Image, Circle, Line };
struct Draw { Kind kind; Rect rect; Color color; int detail; std::string text; bool centered=false; bool bold=false; };
struct Tile { Rect rect; Label title, subtitle; };
inline constexpr std::array<Tile,16> tiles = {{
 {{882,22,83,32},{"DE","DE"},{"",""}},{{970,22,83,32},{"EN","EN"},{"",""}},
 {{24,82,506,64},{"Spieler","Player"},{"Spielerfähigkeiten","Player abilities"}},
 {{550,82,506,64},{"Ausrüstung & Kampf","Equipment & Combat"},{"Inventar und Kampfeffekte","Inventory and combat"}},
 {{24,156,506,64},{"Zeitsteuerung","Time Control"},{"4 Tageszeiten","4 times of day"}},
 {{550,156,506,64},{"Alterswechsel","Switch Age"},{"Kind / Erwachsen","Child / Adult"}},
 {{24,230,506,64},{"Easy Mode","Easy Mode"},{"Nicht bestätigt","Not confirmed"}},
 {{550,230,506,64},{"Teleportation","Teleportation"},{"31 Reiseziele","31 destinations"}},
 {{24,339,336,88},songs_labels[0],{"X: Auswählen","X: Select"}},{{372,339,336,88},songs_labels[1],{"X: Auswählen","X: Select"}},{{720,339,336,88},songs_labels[2],{"X: Auswählen","X: Select"}},
 {{24,438,336,88},songs_labels[3],{"X: Auswählen","X: Select"}},{{372,438,336,88},songs_labels[4],{"X: Auswählen","X: Select"}},{{720,438,336,88},songs_labels[5],{"X: Auswählen","X: Select"}},
 {{25,530,80,62},{"Shop","Shop"},{"",""}},{{975,530,80,62},{"Epona","Epona"},{"",""}}
}};
enum class Request { None, Age, EasyMode, Zelda, Scarecrow, Saria, Sun, TimeSong, Storms, Epona, Entry, Shop };
enum class Age { Unknown, Child, Adult };
enum class Confirmed { Unknown, Off, On };
struct Input { bool up=false, down=false, left=false, right=false, r3=false, cross=false, circle=false; };
struct State {
 Language language=Language::German;
 Page page=Page::Home;
 int focus=2, parent=2, row=0;
 bool visible=true;
 Action last=Action::None;
 Request request=Request::None;
 Page requested_page=Page::Home;
 int requested_row=-1;
 Age age=Age::Unknown;
 Confirmed easy=Confirmed::Unknown;
 // Only the future backend may supply confirmed active identifiers.
 std::vector<std::string> confirmed_active;
 std::string language_path;
 bool persistence_failed=false;
 Input previous_input;

};
Request request_for(int focus);
Action simulate_song(State&); // Explicit host-only simulation, never gameplay.
void input(State&,Input);
bool configure_language(State&, const std::string& path);
Rect row_rect(int row);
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
