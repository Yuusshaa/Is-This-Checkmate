#include "moves.h"
using std::vector;

// Straight directions come first, followed by diagonals.
struct Step { int row, col; };
static const Step directions[] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
static const Step jumps[] = {{2,1},{2,-1},{-2,1},{-2,-1},{1,2},{1,-2},{-1,2},{-1,-2}};

static bool inside(int row, int col) {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

bool isAttacked(Position pos, int row, int col, bool byWhite) {
    for (Step jump : jumps) {
        int sourceRow = row + jump.row;
        int sourceCol = col + jump.col;
        if (inside(sourceRow, sourceCol) &&
            pos.board[sourceRow][sourceCol] == (byWhite ? 'N' : 'n')) return true;
    }
    // Look outward from the target until the first occupied square.
    for (int index = 0; index < 8; index++) {
        Step step = directions[index];
        for (int distance = 1; distance < 8; distance++) {
            int sourceRow = row + distance * step.row;
            int sourceCol = col + distance * step.col;
            if (!inside(sourceRow, sourceCol)) break;
            char piece = pos.board[sourceRow][sourceCol];
            if (piece == '.') continue;
            if (isWhite(piece) != byWhite) break;
            char type = pieceType(piece);
            if (type == 'q' || type == (index < 4 ? 'r' : 'b')) return true;
            if (distance == 1 && type == 'k') return true;
            if (distance == 1 && type == 'p' && index >= 4 &&
                step.row == (byWhite ? 1 : -1)) return true;
            break;
        }
    }
    return false;
}

bool inCheck(const Position& pos, bool white) {
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 8; col++)
            if (pos.board[row][col] == (white ? 'K' : 'k'))
                return isAttacked(pos, row, col, !white);
    return false;
}

static void addPawn(vector<Move>& moves, Move move) {
    if (move.toRow != 0 && move.toRow != 7) {
        moves.push_back(move);
        return;
    }
    for (char choice : {'q','r','b','n'}) {
        move.promotion = choice;
        moves.push_back(move);
    }
}

static void pawnMoves(const Position& pos, int row, int col, vector<Move>& moves) {
    int step = pos.whiteToMove ? -1 : 1;
    int next = row + step;
    if (pos.board[next][col] == '.') {
        addPawn(moves, {row,col,next,col});
        if (row == (pos.whiteToMove ? 6 : 1) && pos.board[next + step][col] == '.')
            moves.push_back({row,col,next + step,col});
    }
    for (int side : {col - 1, col + 1}) {
        if (!inside(next, side)) continue;
        char target = pos.board[next][side];
        bool capture = target != '.' && isWhite(target) != pos.whiteToMove;
        if (capture || (next == pos.enPassantRow && side == pos.enPassantCol))
            addPawn(moves, {row,col,next,side});
    }
}

static void castles(const Position& pos, int row, vector<Move>& moves) {
    bool white = pos.whiteToMove;
    if (row != (white ? 7 : 0) || isAttacked(pos,row,4,!white)) return;
    bool shortRight = white ? pos.whiteCastleShort : pos.blackCastleShort;
    bool longRight = white ? pos.whiteCastleLong : pos.blackCastleLong;
    const char* rank = pos.board[row];
    char rook = white ? 'R' : 'r';
    // The final square is checked by the same filter as ordinary moves.
    if (shortRight && rank[7] == rook && rank[5] == '.' && rank[6] == '.' &&
        !isAttacked(pos,row,5,!white)) moves.push_back({row,4,row,6});
    if (longRight && rank[0] == rook && rank[1] == '.' && rank[2] == '.' &&
        rank[3] == '.' && !isAttacked(pos,row,3,!white)) moves.push_back({row,4,row,2});
}

static void pieceMoves(const Position& pos, int row, int col, vector<Move>& moves) {
    char type = pieceType(pos.board[row][col]);
    if (type == 'p') {
        pawnMoves(pos,row,col,moves);
        return;
    }
    if (type == 'k' && col == 4) castles(pos,row,moves);
    for (int index = 0; index < 8; index++) {
        if (type == 'b' && index < 4) continue;
        if (type == 'r' && index >= 4) continue;
        Step step = type == 'n' ? jumps[index] : directions[index];
        int toRow = row + step.row;
        int toCol = col + step.col;
        while (inside(toRow,toCol)) {
            char target = pos.board[toRow][toCol];
            if (target != '.' && isWhite(target) == pos.whiteToMove) break;
            moves.push_back({row,col,toRow,toCol});
            if (target != '.' || type == 'k' || type == 'n') break;
            toRow += step.row;
            toCol += step.col;
        }
    }
}

vector<Move> legalMoves(Position pos) {
    vector<Move> moves;
    moves.reserve(48);
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            char piece = pos.board[row][col];
            if (piece != '.' && isWhite(piece) == pos.whiteToMove)
                pieceMoves(pos,row,col,moves);
        }
    }
    // Simulating the whole move also catches pins and discovered en passant checks.
    int count = 0;
    for (Move move : moves)
        if (!inCheck(makeMove(pos,move),pos.whiteToMove)) moves[count++] = move;
    moves.resize(count);
    return moves;
}

bool insufficient(const Position& pos) {
    int knights = 0, bishops = 0, bishopColor = -1;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            char type = pieceType(pos.board[row][col]);
            if (type == '.' || type == 'k') continue;
            if (type == 'n') knights++;
            else if (type == 'b') {
                // Any number of bishops confined to one color cannot mate alone.
                int color = (row + col) % 2;
                if (bishopColor >= 0 && color != bishopColor) return false;
                bishopColor = color;
                bishops++;
            } else return false;
        }
    }
    return knights == 0 || (knights == 1 && bishops == 0);
}

// Only a legal en passant capture changes repetition rights.
static int effectiveColumn(const Position& pos) {
    if (pos.enPassantCol < 0) return -1;
    for (Move move : legalMoves(pos))
        if (move.toRow == pos.enPassantRow && move.toCol == pos.enPassantCol &&
            pieceType(pos.board[move.fromRow][move.fromCol]) == 'p') return move.toCol;
    return -1;
}

static bool samePosition(const Position& first, const Position& second) {
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 8; col++)
            if (first.board[row][col] != second.board[row][col]) return false;
    return first.whiteToMove == second.whiteToMove &&
           first.whiteCastleShort == second.whiteCastleShort &&
           first.whiteCastleLong == second.whiteCastleLong &&
           first.blackCastleShort == second.blackCastleShort &&
           first.blackCastleLong == second.blackCastleLong &&
           effectiveColumn(first) == effectiveColumn(second);
}

bool repeated(const vector<Position>& history) {
    int count = 1;
    int last = int(history.size()) - 1;
    // A capture or pawn move prevents any earlier position from recurring.
    for (int index = last - 2; index >= 0 && last - index <= history.back().quietMoves; index -= 2) {
        if (samePosition(history[index],history.back())) count++;
        if (count == 3) return true;
    }
    return false;
}

std::string result(const vector<Position>& history, const vector<Move>& moves) {
    const Position& pos = history.back();
    if (moves.empty()) {
        if (!inCheck(pos,pos.whiteToMove)) return "Stalemate";
        return pos.whiteToMove ? "Black wins by mate" : "White wins by mate";
    }
    if (insufficient(pos)) return "Draw - material";
    if (pos.quietMoves >= 100) return "Draw - 50 moves";
    if (repeated(history)) return "Draw - repetition";
    return "";
}

// Approximate activity without expensive king safety tests on every destination.
int mobility(Position pos) {
    vector<Move> targets;
    targets.reserve(28);
    int total = 0;
    for (int row=0; row<8; row++) {
        for (int col=0; col<8; col++) {
            char piece = pos.board[row][col];
            char type = pieceType(piece);
            if (piece=='.' || type=='p' || type=='k') continue;
            pos.whiteToMove = isWhite(piece);
            targets.clear();
            pieceMoves(pos,row,col,targets);
            int weight = type=='q' ? 1 : 3;
            int bonus = weight*int(targets.size());
            total += pos.whiteToMove ? bonus : -bonus;
        }
    }
    return total;
}
