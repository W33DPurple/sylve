// How the menus of the application look and move, in every machine and every page: one letter, one amber mark on
// what is chosen, a title that stays, a list that slides under it, a word typed to find a row. Drawn and placed by
// app/ui/Menus.cpp, called by our versions of Rack's Menu, MenuItem and MenuLabel (app/outils/generer.py).
#pragma once
#include <ui/Menu.hpp>
#include <ui/MenuItem.hpp>
#include <ui/MenuLabel.hpp>

namespace menulook {
using namespace rack;

constexpr float kRow = 26.f;

void layout(ui::Menu* m);                                               // after its rows' step
void draw(ui::Menu* m, const widget::Widget::DrawArgs& a);
void wheel(ui::Menu* m, const widget::Widget::HoverScrollEvent& e);
void gone(ui::Menu* m);
float top(ui::Menu* m);                                                 // where its first row is
void row(NVGcontext* vg, ui::MenuItem* i, float offset);
float rowWidth(const ui::MenuItem* i);
void label(NVGcontext* vg, ui::MenuLabel* l);
float labelWidth(const ui::MenuLabel* l);
bool key(const widget::Widget::HoverKeyEvent& e);                       // the arrows, Enter, a word typed, while a menu is open
void open(ui::MenuItem* i, ui::Menu* m, ui::Menu* child);               // MenuItem.cpp: beside its row, and it stays
void theme();                                                           // the fields and the tooltips in the same colours
}  // namespace menulook
