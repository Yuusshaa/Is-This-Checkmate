#pragma once
#include "raylib.h"
#include "moves.h"
void beginScene(Position pos, Move lastMove, Texture2D pieces, Font font, bool demo);
bool sceneFrame(Position pos);
void victory(Texture2D pieces, bool winner, bool won, float time);
void fadeVictory(float time);
