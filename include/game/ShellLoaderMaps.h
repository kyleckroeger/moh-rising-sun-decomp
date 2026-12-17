// AI-assisted scoped reconstruction from GR8E69. See docs/Frontend.md.
#ifndef GAME_SHELL_LOADER_MAPS_H
#define GAME_SHELL_LOADER_MAPS_H
#include "profile.h"
#include <map>
#include <string>
class CFont;
class CSprite;
typedef _STL::map<_STL::string, CFont *> ShellFontMap;
typedef _STL::map<_STL::string, CSprite *> ShellSpriteMap;
#include "ShellManager.h"
#endif
