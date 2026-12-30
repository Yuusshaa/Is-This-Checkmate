#include "engine.h"
#include <algorithm>
#include <cstdlib>
using std::vector;

static int value(char type) {
    switch (type) {
        case 'p': return 100;
        case 'n': case 'b': return 300;
        case 'r': return 500;
        case 'q': return 900;
        default: return 0;
    }
}

static int originalScore(Position pos) {
    int score = 0;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            char piece = pos.board[row][col];
            if (piece == '.') continue;
            char type = pieceType(piece);
            int points = value(type);
            // Reward central minor pieces and pawn advancement.
            int center = 14 - std::abs(2 * row - 7) - std::abs(2 * col - 7);
            if (type == 'n' || type == 'b') points += center * 2;
            if (type == 'p') points += center + 4 * (isWhite(piece) ? 6 - row : row - 1);
            score += isWhite(piece) ? points : -points;
        }
    }
    return score;
}

// Tables are read from White's side. Flip only the rank for Black.
static const int pawnTable[8][8] = {
    {0,0,0,0,0,0,0,0},
    {50,50,50,50,50,50,50,50},
    {24,25,28,32,32,28,25,24},
    {10,12,18,25,25,18,12,10},
    {5,6,12,20,20,12,6,5},
    {2,4,6,10,10,6,4,2},
    {0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0}
};
static const int centerTable[8][8] = {
    {-35,-20,-15,-10,-10,-15,-20,-35},
    {-20,-8,0,4,4,0,-8,-20},
    {-15,0,10,14,14,10,0,-15},
    {-10,4,14,22,22,14,4,-10},
    {-10,4,14,22,22,14,4,-10},
    {-15,0,10,14,14,10,0,-15},
    {-20,-8,0,4,4,0,-8,-20},
    {-35,-20,-15,-10,-10,-15,-20,-35}
};

static int squareBonus(char type, int rank, int col, bool endgame) {
    int center = centerTable[rank][col];
    if (type == 'p') return pawnTable[rank][col];
    if (type == 'n') return center;
    if (type == 'b') return center/2;
    if (type == 'q') return center/4;
    if (type == 'r' && rank == 1) return 18;
    if (type == 'k' && endgame) return center;
    return 0;
}

static int safety(const Position& pos, int row, int col, bool white) {
    int score = 0;
    int front = row + (white ? -1 : 1);
    // Count missing shield pawns and attacked squares around the king.
    for (int file = std::max(0,col-1); file <= std::min(7,col+1); file++) {
        if (front < 0 || front > 7 || pos.board[front][file] != (white ? 'P' : 'p'))
            score -= 14;
        for (int rank = std::max(0,row-1); rank <= std::min(7,row+1); rank++)
            if (isAttacked(pos,rank,file,!white)) score -= 12;
    }
    if (col >= 2 && col <= 5) score -= 20;
    return score;
}

static int pawnScore(const Position& pos, bool white) {
    // Empty padding files avoid special cases on the a and h files.
    int count[10] = {};
    int nearestEnemy[10] = {8,8,8,8,8,8,8,8,8,8};
    int leading[10] = {};
    for (int rank=0; rank<8; rank++) {
        int row = white ? rank : 7-rank;
        for (int file=1; file<=8; file++) {
            char piece = pos.board[row][file-1];
            if (piece == (white ? 'p' : 'P')) nearestEnemy[file] = std::min(rank,nearestEnemy[file]);
            if (piece == (white ? 'P' : 'p')) {
                if (count[file]==0) leading[file] = rank;
                count[file]++;
            }
        }
    }
    int score = 0;
    const int passed[] = {0,110,66,36,20,12,8,0};
    for (int file=1; file<=8; file++) {
        if (!count[file]) continue;
        score -= 18*(count[file]-1);
        if (!count[file-1] && !count[file+1]) score -= 14*count[file];
        // Only the front pawn can claim the passed pawn bonus.
        int rank = leading[file];
        bool blocked = false;
        for (int other=file-1; other<=file+1; other++)
            if (nearestEnemy[other] < rank) blocked = true;
        if (!blocked) score += passed[rank];
    }
    return score;
}

int stageScore(Position pos, int stage) {
    if (stage == 0) return originalScore(pos);
    int forces = 0, queens = 0;
    for (auto& rank : pos.board)
        for (char piece : rank) {
            if (pieceType(piece) == 'q') queens++;
            if (pieceType(piece) != 'p') forces += value(pieceType(piece));
        }
    bool endgame = forces <= 2400 && queens < 2;
    int score = 0;
    for (int row=0; row<8; row++) {
        for (int col=0; col<8; col++) {
            char piece = pos.board[row][col];
            if (piece == '.') continue;
            bool white = isWhite(piece);
            char type = pieceType(piece);
            int rank = white ? row : 7-row;
            int points = value(type)+squareBonus(type,rank,col,endgame);
            if (stage>=3 && type=='k' && !endgame)
                points += safety(pos,row,col,white);
            // Use remaining pieces as a phase estimate, independent of move history.
            if (stage>=5 && forces>=5200 && rank==7) {
                if (type=='n' && (col==1 || col==6)) points -= 18;
                if (type=='b' && (col==2 || col==5)) points -= 18;
            }
            score += white ? points : -points;
        }
    }
    if (stage>=2) score += mobility(pos);
    if (stage>=4) score += pawnScore(pos,true)-pawnScore(pos,false);
    return score;
}

int evaluate(Position pos) {
    if (insufficient(pos)) return 0;
    return stageScore(pos,5);
}

static int search(vector<Position>& history, int depth, int ply, int alpha, int beta,
                  bool prune, Move& choice) {
    Position pos = history.back();
    vector<Move> moves = legalMoves(pos);
    if (moves.empty()) {
        if (!inCheck(pos,pos.whiteToMove)) return 0;
        // Subtract distance so the winner prefers a faster mate.
        return pos.whiteToMove ? ply - 100000 : 100000 - ply;
    }
    if (pos.quietMoves >= 100 || insufficient(pos) || repeated(history)) return 0;
    int best = pos.whiteToMove ? -200000 : 200000;
    // Quiescence extends tactical lines. In check, even quiet escapes are required.
    bool quietSearch = depth <= 0;
    bool checked = quietSearch && inCheck(pos,pos.whiteToMove);
    if (depth <= -8) return evaluate(pos);
    if (quietSearch && !checked) {
        // Standing pat means declining a bad exchange.
        best = stageScore(pos,5);
        if (pos.whiteToMove) alpha = std::max(alpha,best);
        else beta = std::min(beta,best);
        if (alpha >= beta) return best;
    }
    // Try captures first to find useful bounds sooner.
    for (bool captures : {true,false}) {
        for (Move move : moves) {
            bool capture = pos.board[move.toRow][move.toCol] != '.';
            if (pieceType(pos.board[move.fromRow][move.fromCol])=='p' &&
                move.fromCol!=move.toCol) capture = true; // Includes en passant.
            if (capture != captures) continue;
            if (quietSearch && !checked && !capture && !move.promotion) continue;
            history.push_back(makeMove(pos,move));
            int score = search(history,depth-1,ply+1,alpha,beta,prune,choice);
            history.pop_back();
            if ((pos.whiteToMove && score > best) || (!pos.whiteToMove && score < best)) {
                best = score;
                if (ply == 0) choice = move;
            }
            if (pos.whiteToMove) alpha = std::max(alpha,best);
            else beta = std::min(beta,best);
            // The opponent already has a better alternative.
            if ((prune || quietSearch) && alpha >= beta) return best;
        }
    }
    return best;
}

Move chooseMove(vector<Position> history, int depth, bool prune) {
    Move choice = {-1,-1,-1,-1};
    search(history,depth,0,-200000,200000,prune,choice);
    return choice;
}

Move bestMove(Position pos, int depth) {
    return chooseMove({pos},depth);
}

static int material(Position pos) {
    int score = 0;
    for (auto& rank : pos.board)
        for (char piece : rank)
            score += (isWhite(piece) ? 1 : -1) * value(pieceType(piece));
    return score;
}

int tacticalScore(Position pos, int depth) {
    vector<Position> line = {pos};
    Move ignored = {};
    return search(line,depth,0,-200000,200000,true,ignored);
}

bool rookOffer(Position before, Move move, Position after) {
    if (pieceType(before.board[move.fromRow][move.fromCol]) != 'r') return false;
    int sign = before.whiteToMove ? 1 : -1;
    for (Move take : legalMoves(after)) {
        if (take.toRow != move.toRow || take.toCol != move.toCol) continue;
        Position taken = makeMove(after,take);
        // Count the initial capture and the best immediate recapture.
        int best = sign * material(taken);
        for (Move reply : legalMoves(taken))
            if (reply.toRow == move.toRow && reply.toCol == move.toCol)
                best = std::max(best,sign * material(makeMove(taken,reply)));
        if (best >= sign * material(before)) continue;
        // Compare both lines at the same horizon.
        return sign * (tacticalScore(before,3)-tacticalScore(after,2)) < 100;
    }
    return false;
}
