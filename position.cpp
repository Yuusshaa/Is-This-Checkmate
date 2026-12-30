#include "position.h"
#include <cctype>

Position startPosition() {
    Position pos;
    const char* rows[] = {"rnbqkbnr", "pppppppp", "........", "........",
                          "........", "........", "PPPPPPPP", "RNBQKBNR"};
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 8; col++)
            pos.board[row][col] = rows[row][col];
    return pos;
}

bool isWhite(char piece) {
    return piece >= 'A' && piece <= 'Z';
}

char pieceType(char piece) {
    return std::tolower(piece);
}

// A rook can leave its original square by moving or being captured.
static void clearRookRight(Position& pos, int row, int col) {
    if (row == 7 && col == 0) pos.whiteCastleLong = false;
    if (row == 7 && col == 7) pos.whiteCastleShort = false;
    if (row == 0 && col == 0) pos.blackCastleLong = false;
    if (row == 0 && col == 7) pos.blackCastleShort = false;
}

// The caller supplies a generated move. The original position stays intact.
Position makeMove(Position pos, Move move) {
    char piece = pos.board[move.fromRow][move.fromCol];
    char target = pos.board[move.toRow][move.toCol];
    pos.quietMoves++;
    if (target != '.' || pieceType(piece) == 'p') pos.quietMoves = 0;
    pos.enPassantRow = pos.enPassantCol = -1;
    clearRookRight(pos, move.fromRow, move.fromCol);
    clearRookRight(pos, move.toRow, move.toCol);

    if (pieceType(piece) == 'p') {
        // A diagonal pawn move to an empty square captures beside the pawn.
        if (move.fromCol != move.toCol && target == '.')
            pos.board[move.fromRow][move.toCol] = '.';
        int distance = move.toRow - move.fromRow;
        if (distance == 2 || distance == -2) {
            pos.enPassantRow = (move.fromRow + move.toRow) / 2;
            pos.enPassantCol = move.fromCol;
        }
        if (move.promotion)
            piece = pos.whiteToMove ? std::toupper(move.promotion) : move.promotion;
    }
    if (pieceType(piece) == 'k') {
        if (pos.whiteToMove)
            pos.whiteCastleShort = pos.whiteCastleLong = false;
        else
            pos.blackCastleShort = pos.blackCastleLong = false;
        // Castling moves the rook across the king.
        int distance = move.toCol - move.fromCol;
        if (distance == 2 || distance == -2) {
            int corner = distance == 2 ? 7 : 0;
            int landing = distance == 2 ? 5 : 3;
            pos.board[move.toRow][landing] = pos.board[move.toRow][corner];
            pos.board[move.toRow][corner] = '.';
        }
    }
    pos.board[move.fromRow][move.fromCol] = '.';
    pos.board[move.toRow][move.toCol] = piece;
    pos.whiteToMove = !pos.whiteToMove;
    return pos;
}
