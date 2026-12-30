#pragma once
#include "moves.h"

int evaluate(Position pos);
Move bestMove(Position pos, int depth);
Move chooseMove(std::vector<Position> history, int depth, bool prune = true);
bool rookOffer(Position before, Move move, Position after);
int stageScore(Position pos, int stage);
int tacticalScore(Position pos, int depth);
