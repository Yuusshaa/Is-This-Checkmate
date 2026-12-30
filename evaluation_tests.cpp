#include "engine.h"
#include <cstdio>
#include <cassert>
#include <cctype>
#include <chrono>

// Read the board section of FEN. These examples have no castling rights.
static Position board(const char* text, bool white) {
    Position pos;
    pos.whiteToMove = white;
    pos.whiteCastleShort = pos.whiteCastleLong = false;
    pos.blackCastleShort = pos.blackCastleLong = false;
    int row=0, col=0;
    for (char symbol : std::string(text)) {
        if (symbol=='/') {
            assert(col==8);
            row++;
            col=0;
        } else if (std::isdigit(symbol)) {
            for (int index=0; index<symbol-'0'; index++) pos.board[row][col++]='.';
        } else pos.board[row][col++]=symbol;
    }
    assert(row==7 && col==8);
    return pos;
}

static Position mirror(Position pos) {
    Position other = pos;
    other.whiteToMove = !pos.whiteToMove;
    other.whiteCastleShort = pos.blackCastleShort;
    other.whiteCastleLong = pos.blackCastleLong;
    other.blackCastleShort = pos.whiteCastleShort;
    other.blackCastleLong = pos.whiteCastleLong;
    if (pos.enPassantRow>=0) other.enPassantRow = 7-pos.enPassantRow;
    for (int row=0; row<8; row++) {
        for (int col=0; col<8; col++) {
            char piece = pos.board[row][col];
            other.board[7-row][col] = isWhite(piece) ? std::tolower(piece) : std::toupper(piece);
        }
    }
    return other;
}

static void sample(const char* name, Position pos, int side) {
    Position flipped = mirror(pos);
    std::printf("%-18s",name);
    for (int stage=0; stage<=5; stage++) {
        int score = stageScore(pos,stage);
        std::printf("%9d",score);
        assert(score == -stageScore(flipped,stage));
    }
    int quiet = tacticalScore(pos,0);
    int bar = tacticalScore(pos,2);
    std::printf("%9d%9d\n",quiet,bar);
    assert(quiet == -tacticalScore(flipped,0));
    assert(bar == -tacticalScore(flipped,2));
    if (side==0) assert(bar==0);
    else assert(side*bar>0);
}

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    std::puts("Centipawns, positive favors White. Columns are cumulative.");
    std::printf("%-18s%9s%9s%9s%9s%9s%9s%9s%9s\n","Position","Old","Squares","Mobility","Safety","Pawns","Develop","Quiet","Bar");
    sample("Initial",startPosition(),0);
    sample("Extra queen",board("6k1/5pp1/7p/8/8/8/5PPP/3Q2K1",true),1);
    sample("Black rook up",board("r5k1/5ppp/8/8/8/7P/5PP1/6K1",false),-1);
    sample("Active knight",board("n5k1/5ppp/8/3N4/8/8/5PPP/6K1",true),1);
    sample("King exposed",board("2q3k1/ppp5/8/8/8/8/5PPP/4Q1K1",true),1);
    sample("Passed pawn",board("7k/2P5/8/8/8/8/8/6K1",true),1);
    sample("Doubled pawns",board("6k1/5pp1/8/8/8/5P2/5P2/6K1",false),-1);
    sample("Development",board("rnbqkbnr/pppp1ppp/8/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R",false),1);
    sample("Loose queen",board("6k1/8/8/3q4/8/8/8/3R2K1",true),1);
    sample("Recapture",board("3r2k1/8/8/3p4/8/8/8/3Q2K1",true),1);
    Position defended = board("3r2k1/8/8/3p4/8/8/8/3Q2K1",true);
    assert(tacticalScore(defended,0)==evaluate(defended));
    Position checked = board("k3r3/8/8/8/8/8/8/4K3",true);
    sample("In check",checked,-1);
    Position ep = board("7k/8/8/3pP3/8/8/8/6K1",true);
    ep.enPassantRow=2;
    ep.enPassantCol=3;
    sample("En passant",ep,1);
    assert(tacticalScore(ep,0)>evaluate(ep));
    sample("Mate in one",board("7k/8/5KQ1/8/8/8/8/8",true),1);
    std::puts("All mirror and advantage tests passed.");
    auto start = std::chrono::steady_clock::now();
    bestMove(startPosition(),4);
    std::chrono::duration<double> elapsed = std::chrono::steady_clock::now()-start;
    std::printf("Hard opening search %.3f seconds\n",elapsed.count());
}
