#include "session.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdio>
using std::vector;
using std::string;

bool sameMove(Move a, Move b) {
    return a.fromRow==b.fromRow && a.fromCol==b.fromCol &&
           a.toRow==b.toRow && a.toCol==b.toCol && a.promotion==b.promotion;
}

// Check the editor's basic invariants before passing a position to the engine.
bool validBoard(Position pos) {
    int whiteKings=0, blackKings=0, white=0, black=0;
    int whitePawns=0, blackPawns=0;
    for (int row=0;row<8;row++) {
        for (char piece : pos.board[row]) {
            if (piece=='.') continue;
            if (string("KQBNRPkqbnrp").find(piece)==string::npos) return false;
            if (piece=='K') whiteKings++;
            if (piece=='k') blackKings++;
            if (piece=='P') whitePawns++;
            if (piece=='p') blackPawns++;
            if ((row==0 || row==7) && pieceType(piece)=='p') return false;
            if (isWhite(piece)) white++;
            else black++;
        }
    }
    if (whiteKings!=1 || blackKings!=1 || white>16 || black>16) return false;
    if (whitePawns>8 || blackPawns>8) return false;
    return !inCheck(pos,!pos.whiteToMove);
}

// One line per game. Store the initial board and replay only validated moves.
void saveMatch(const Match& match, bool finished) {
    std::ofstream file(finished ? "matches.txt" : "continue.txt",
                       finished ? std::ios::app : std::ios::trunc);
    const Position& pos=match.initial;
    file << match.mode << ' ' << match.depth << ' ' << match.minutes << ' '
         << match.level << ' ' << match.humanWhite << ' ' << match.flipped << ' '
         << match.remaining.white << ' ' << match.remaining.black << ' '
         << pos.whiteToMove << ' ' << pos.whiteCastleShort << ' ' << pos.whiteCastleLong
         << ' ' << pos.blackCastleShort << ' ' << pos.blackCastleLong << ' ';
    for (auto& rank : pos.board)
        for (char piece : rank) file << piece;
    file << ' ' << match.moves.size();
    for (int index=0;index<int(match.moves.size());index++) {
        Move move=match.moves[index];
        file << ' ' << move.fromRow << ' ' << move.fromCol << ' ' << move.toRow
             << ' ' << move.toCol << ' ' << int(move.promotion)
             << ' ' << match.times[index].white << ' ' << match.times[index].black;
    }
    file << ' ' << match.outcome << '\n';
}

static bool decode(string line, Match& match) {
    std::istringstream input(line);
    Position& pos=match.initial;
    string board;
    int count=0;
    input >> match.mode >> match.depth >> match.minutes >> match.level
          >> match.humanWhite >> match.flipped >> match.remaining.white >> match.remaining.black
          >> pos.whiteToMove >> pos.whiteCastleShort >> pos.whiteCastleLong
          >> pos.blackCastleShort >> pos.blackCastleLong >> board >> count;
    if (!input || board.size()!=64 || count<0 || count>20000) return false;
    if (match.mode<Computer || match.mode>Challenge || match.depth<2 || match.depth>4 ||
        match.level<0 || match.level>2 || match.minutes<0 || match.minutes>60) return false;
    for (int row=0;row<8;row++)
        for (int col=0;col<8;col++) pos.board[row][col]=board[row*8+col];
    if (!validBoard(pos)) return false;
    Position current=pos;
    for (int index=0;index<count;index++) {
        Move move;
        Clocks clocks;
        int promotion;
        if (!(input >> move.fromRow >> move.fromCol >> move.toRow >> move.toCol
              >> promotion >> clocks.white >> clocks.black)) return false;
        move.promotion=char(promotion);
        bool found=false;
        for (Move legal : legalMoves(current))
            if (sameMove(move,legal)) found=true;
        if (!found) return false;
        current=makeMove(current,move);
        match.moves.push_back(move);
        match.times.push_back(clocks);
    }
    std::getline(input >> std::ws,match.outcome);
    return true;
}

vector<Match> readMatches(bool finished) {
    std::ifstream file(finished ? "matches.txt" : "continue.txt");
    vector<Match> matches;
    string line;
    while (std::getline(file,line)) {
        Match match;
        if (decode(line,match)) matches.push_back(match);
    }
    return matches;
}

void clearSave() {
    std::ofstream empty("continue.txt");
}

void savePlayer(const Player& player) {
    std::ofstream file("player.txt");
    file << player.name << '\n' << player.avatar << ' ' << player.speed << ' '
         << player.theme << ' ' << player.bar << ' ' << player.dots << ' '
         << player.memes << ' ' << player.challenges << ' ' << player.knightSecret;
    for (bool done : player.solved) file << ' ' << done;
}

void loadPlayer(Player& player) {
    std::ifstream file("player.txt");
    Player saved;
    std::getline(file,saved.name);
    file >> saved.avatar >> saved.speed >> saved.theme >> saved.bar >> saved.dots
         >> saved.memes >> saved.challenges >> saved.knightSecret;
    for (bool& done : saved.solved) file >> done;
    if (!file || saved.avatar<0 || saved.avatar>5 || saved.speed<0 || saved.speed>3 ||
        saved.theme<0 || saved.theme>2 || saved.challenges<0 || saved.challenges>3) return;
    if (!saved.name.empty() && saved.name.size()<=14) player=saved;
}

Grade assess(Position before, Move move) {
    Grade grade;
    grade.best=bestMove(before,2);
    if (sameMove(grade.best,move)) return grade;
    // Compare both choices with the same reply depth, from the mover's side.
    int best=tacticalScore(makeMove(before,grade.best),1);
    int actual=tacticalScore(makeMove(before,move),1);
    int difference=before.whiteToMove ? best-actual : actual-best;
    grade.loss=std::max(0,difference);
    return grade;
}

string rating(int loss) {
    if (loss>=250) return "Blunder";
    if (loss>=100) return "Mistake";
    if (loss>=40) return "Inaccuracy";
    return "Good";
}

// White can force mate if one move wins against every legal defence.
Move solution(Position pos, int turns) {
    for (Move move : legalMoves(pos)) {
        Position next=makeMove(pos,move);
        if (turns==1 && !inCheck(next,false)) continue;
        vector<Move> replies=legalMoves(next);
        if (replies.empty() && inCheck(next,false)) return move;
        if (turns<=1 || replies.empty()) continue;
        bool wins=true;
        for (Move reply : replies) {
            if (solution(makeMove(next,reply),turns-1).fromRow<0) {
                wins=false;
                break;
            }
        }
        if (wins) return move;
    }
    return {-1,-1,-1,-1};
}

Position exercise(int index) {
    Position pos;
    for (auto& rank : pos.board)
        for (char& piece : rank) piece='.';
    pos.whiteCastleShort=pos.whiteCastleLong=false;
    pos.blackCastleShort=pos.blackCastleLong=false;
    pos.board[0][7]='k';
    pos.board[2][5]='K';
    pos.board[2][6]='Q';
    if (index==1 || index==2) {
        pos.board[2][5]='.';
        pos.board[2][6]='.';
        pos.board[index==1 ? 2 : 3][index==1 ? 5 : 4]='K';
        pos.board[5][1]='Q';
    }
    if (index==3) {
        pos.board[2][6]='.';
        pos.board[2][5]='.';
        pos.board[7][6]='K';
        pos.board[0][7]='.';
        pos.board[1][7]='k';
        pos.board[1][3]='q';
        pos.board[4][4]='N';
    }
    if (index==4 || index==5) {
        for (auto& rank : pos.board)
            for (char& piece : rank) piece='.';
        pos.board[7][6]='K';
        if (index==4) {
            pos.board[7][0]='R';
            pos.board[1][4]='k';
            pos.board[0][4]='q';
        } else {
            pos.board[7][5]='B';
            pos.board[0][4]='k';
            pos.board[2][2]='n';
        }
    }
    return pos;
}
