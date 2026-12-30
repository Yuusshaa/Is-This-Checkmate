#pragma once

struct Position {
    char board[8][8];
    bool whiteToMove = true;
    bool whiteCastleShort = true, whiteCastleLong = true;
    bool blackCastleShort = true, blackCastleLong = true;
    int enPassantRow = -1, enPassantCol = -1;
    int quietMoves = 0;
};

struct Move {
    int fromRow, fromCol, toRow, toCol;
    char promotion = 0;
};

Position startPosition();
bool isWhite(char piece);
char pieceType(char piece);
Position makeMove(Position pos, Move move);
