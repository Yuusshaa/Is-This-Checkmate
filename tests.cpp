#include "engine.h"
#include <cassert>
#include <cstdio>
using std::vector;

static int countMoves(Position pos, int depth) {
    vector<Move> moves = legalMoves(pos);
    if (depth == 1) return int(moves.size());
    int total = 0;
    for (Move move : moves) total += countMoves(makeMove(pos,move),depth-1);
    return total;
}

static Move findMove(Position pos, const char* text) {
    for (Move move : legalMoves(pos))
        if (move.fromCol == text[0]-'a' && move.fromRow == '8'-text[1] &&
            move.toCol == text[2]-'a' && move.toRow == '8'-text[3] &&
            move.promotion == text[4]) return move;
    return {-1,-1,-1,-1};
}

static void play(vector<Position>& history, const char* text) {
    Move move = findMove(history.back(),text);
    assert(move.fromRow >= 0);
    history.push_back(makeMove(history.back(),move));
}

static Position sparse() {
    Position pos;
    for (auto& rank : pos.board)
        for (char& piece : rank) piece = '.';
    pos.board[7][4] = 'K';
    pos.board[0][4] = 'k';
    return pos;
}

int main() {
    Position start = startPosition();
    for (auto& rank : start.board) std::printf("%.8s\n",rank);
    int expected[] = {0,20,400,8902,197281};
    for (int depth = 1; depth <= 4; depth++) {
        int count = countMoves(start,depth);
        std::printf("Depth %d = %d\n",depth,count);
        assert(count == expected[depth]);
    }
    Position pos = sparse();
    assert(insufficient(pos));
    pos.board[7][7] = 'R';
    Move castle = findMove(pos,"e1g1");
    assert(castle.fromRow == 7 && makeMove(pos,castle).board[7][5] == 'R');
    pos.board[0][5] = 'r';
    assert(findMove(pos,"e1g1").fromRow == -1);
    pos.board[1][0] = 'P';
    for (const char* text : {"a7a8q","a7a8r","a7a8b","a7a8n"})
        assert(findMove(pos,text).promotion == text[4]);
    vector<Position> history = {start};
    for (const char* text : {"e2e4","a7a6","e4e5","d7d5","e5d6"}) play(history,text);
    assert(history.back().board[3][3] == '.');
    history = {start};
    for (int cycle = 0; cycle < 2; cycle++)
        for (const char* text : {"g1f3","g8f6","f3g1","f6g8"}) play(history,text);
    assert(repeated(history));
    pos = start;
    pos.quietMoves = 100;
    assert(result({pos},legalMoves(pos)) == "Draw - 50 moves");
    pos = sparse();
    pos.board[0][4] = '.';
    pos.board[0][0] = 'k';
    pos.board[2][1] = 'Q';
    pos.whiteToMove = false;
    assert(result({pos},legalMoves(pos)) == "Stalemate");
    history = {start};
    for (const char* text : {"f2f3","e7e5","g2g4"}) play(history,text);
    Move mate = bestMove(history.back(),2);
    Move full = chooseMove(history,2,false);
    assert(mate.fromRow == full.fromRow && mate.fromCol == full.fromCol &&
           mate.toRow == full.toRow && mate.toCol == full.toCol);
    history.push_back(makeMove(history.back(),mate));
    assert(result(history,legalMoves(history.back())) == "Black wins by mate");
    std::puts("All tests passed.");
}
