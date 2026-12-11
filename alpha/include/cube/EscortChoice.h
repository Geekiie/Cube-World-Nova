#pragma once
namespace cube { class GameController; namespace dialog_menu {struct Menu;}
namespace escort_choice {
dialog_menu::Menu question();
bool open(GameController &,long long patient);
int read(GameController &,long long patient);
void close();
bool isOpen();
bool key(GameController &,unsigned char);
void click(GameController &);
void draw(GameController &);
}}
