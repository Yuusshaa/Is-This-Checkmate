#pragma once
#include "position.h"
#include <vector>
#include <string>

std::vector<Move> legalMoves(Position pos);
bool isAttacked(Position pos, int row, int col, bool byWhite);
bool inCheck(const Position& pos, bool white);
bool insufficient(const Position& pos);
bool repeated(const std::vector<Position>& history);
std::string result(const std::vector<Position>& history, const std::vector<Move>& moves);
int mobility(Position pos);
