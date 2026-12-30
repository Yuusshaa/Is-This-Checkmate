#pragma once
#include "engine.h"

enum Mode { Computer, Local, Analysis, Challenge, Puzzle, Lesson };

struct Clocks {
    double white = 0, black = 0;
};

struct Match {
    int mode = Computer;
    int depth = 3;
    int minutes = 0;
    int level = 0;
    bool humanWhite = true;
    bool flipped = false;
    Position initial = startPosition();
    std::vector<Move> moves;
    std::vector<Clocks> times;
    Clocks remaining;
    std::string outcome;
};

struct Player {
    std::string name = "Player";
    int avatar = 3;
    int speed = 1, theme = 0;
    bool bar = true, dots = true, memes = true;
    int challenges = 0;
    bool solved[6] = {};
    bool knightSecret = false;
};

bool validBoard(Position pos);
bool sameMove(Move first, Move second);
void saveMatch(const Match& match, bool finished);
std::vector<Match> readMatches(bool finished);
void clearSave();
void savePlayer(const Player& player);
void loadPlayer(Player& player);
Position exercise(int index);
Move solution(Position pos, int turns);
struct Grade {
    int loss = 0;
    Move best = {};
};
Grade assess(Position before, Move move);
std::string rating(int loss);
