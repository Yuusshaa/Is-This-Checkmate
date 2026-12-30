#include "home.h"
#include "session.h"
#include <cmath>
#include "cutscene.h"
#include "audio.h"
#include <cstdio>
#include "theme.h"
#include "gui.h"
#include "engine.h"
#include "raylib.h"
#include <algorithm>
#include <chrono>
#include <future>
#include <cctype>
using std::string;
using std::vector;

namespace {
Texture2D pieces;
const char* levels[] = {"Easy","Medium","Hard"};
Font font, bold;
double movedAt = -1;
bool pointer = false;
bool ignoreClick = false;
bool customFont;
enum Screen { Home, Setup, Game, Pause, Settings, Help, Promotion, Over, Cinema, PlayMenu, Training, Challenges, PuzzleList, Editor, Profile, Stats, Awards, Archive, Review, ConfirmRestart, ConfirmResign, ReplaceSave, Options, Shortcuts };
Screen screen = Home, previous = Home;
int music = 70, effects = 80;
bool mutedAudio = false, quitting = false;
bool humanWhite = true, flipped = false;
int depth = 3, selectedRow = -1, selectedCol = -1, scroll = 0;
vector<Position> history = {startPosition()};
vector<Move> moves = legalMoves(history.back()), played, promotions;
string ending;
std::future<Move> worker;
// Ignore an old search if the player restarts, undoes or changes level.
int revision = 0, searchRevision = 0;
double showUntil = 0;

void label(string text, int x, int y, int size, Color color, bool centered = false) {
    float left = float(x);
    if (centered) left -= MeasureTextEx(font,text.c_str(),float(size),1).x / 2;
    DrawTextEx(font,text.c_str(),{left,float(y)},float(size),1,color);
}

bool button(string text, int x, int y, int width, bool active = false, bool enabled = true) {
    Rectangle box = {float(x),float(y),float(width),42};
    bool hover = enabled && CheckCollisionPointRec(GetMousePosition(),box);
    if (hover) pointer = true;
    Color fill = active ? gold : raised;
    if (hover) fill = active ? paper : hoverFill;
    DrawRectangleRounded(box,0.24f,8,enabled ? fill : panel);
    Color color = active ? ink : paper;
    label(text,x+width/2,y+9,20,enabled ? color : muted,true);
    return hover && !ignoreClick && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

#include "gameplay.inc"

void refresh() {
    dragging=false;
    showArrow=false;
    movedAt = -1;
    revision++;
    moves = legalMoves(history.back());
    ending = result(history,moves);
    selectedRow = selectedCol = -1;
    promotions.clear();
    scroll = 0;
}

void play(Move move) {
    match.times.push_back(match.remaining);
    history.push_back(makeMove(history.back(),move));
    played.push_back(move);
    refresh();
    // The one-second checkmate hold must be quiet, including any previous laugh.
    if (moves.empty() && inCheck(history.back(),history.back().whiteToMove)) silence();
    else moveAudio(history[history.size()-2],move,history.back());
    movedAt = GetTime();
    saveCurrent();
}

bool canUndo() {
    if (!solo()) return !played.empty();
    // The computer's opening move alone cannot be undone.
    return int(played.size()) > (match.initial.whiteToMove==humanWhite ? 0 : 1);
}

void undo() {
    do {
        match.remaining=match.times.back();
        match.times.pop_back();
        played.pop_back();
        history.pop_back();
    } while (!myTurn());
    gradeVersion++;
    if (grades.size()>played.size()) grades.resize(played.size());
    exerciseDone=false;
    message.clear();
    refresh();
    saveCurrent();
}

void updateEngine() {
    if (!solo()) return;
    if (worker.valid()) {
        if (worker.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) return;
        if (searchRevision == revision && GetTime() < showUntil) return;
        Move reply = worker.get();
        if (searchRevision == revision && reply.fromRow >= 0) play(reply);
    }
    if (!ending.empty() || history.back().whiteToMove == humanWhite) return;
    searchRevision = revision;
    showUntil = GetTime() + 0.35;
    // Search a private copy so the UI can still undo and flip.
    worker = std::async(std::launch::async,chooseMove,history,depth,true);
}

void clickBoard() {
    if (ignoreClick || !myTurn() || !ending.empty() || exerciseDone) return;
    bool drop=dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (drop) {
        dragging=false;
        if (std::abs(GetMouseX()-dragX)+std::abs(GetMouseY()-dragY)<7) return;
    }
    if (!drop && !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    int x = GetMouseX() - 40, y = GetMouseY() - 40;
    if (x < 0 || y < 0 || x >= 640 || y >= 640) {
        selectedRow = -1;
        return;
    }
    int row = flipped ? 7-y/80 : y/80;
    int col = flipped ? 7-x/80 : x/80;
    for (Move move : moves) {
        if (move.fromRow != selectedRow || move.fromCol != selectedCol ||
            move.toRow != row || move.toCol != col) continue;
        if (move.promotion) promotions.push_back(move);
        else {
            submit(move);
            return;
        }
    }
    if (!promotions.empty()) return;
    char piece = history.back().board[row][col];
    if (!drop && piece != '.' && isWhite(piece) == history.back().whiteToMove) {
        dragging=true;
        dragX=GetMouseX();
        dragY=GetMouseY();
        selectedRow = row;
        selectedCol = col;
    } else selectedRow = -1;
}

bool destination(int row, int col) {
    if (!player.dots || selectedRow < 0) return false;
    for (Move move : moves)
        if (move.fromRow == selectedRow && move.fromCol == selectedCol &&
            move.toRow == row && move.toCol == col) return true;
    return false;
}

void drawPiece(char piece,float x,float y,float size,float opacity) {
    float cell = pieces.width/6.0f;
    int column = int(string("kqbnrp").find(pieceType(piece)));
    Rectangle source = {column*cell,isWhite(piece) ? 0 : cell,cell,cell};
    Rectangle target = {x-size/2,y-size/2,size,size};
    if (pieces.id) DrawTexturePro(pieces,source,target,{0,0},0,Fade(WHITE,opacity));
    else label(string(1,piece),int(x),int(y)-22,36,paper,true);
}

float progress() {
    const float duration[]={0.32f,0.16f,0.08f,0.001f};
    return std::clamp(float(GetTime()-movedAt)/duration[player.speed],0.0f,1.0f);
}

float coordinate(int index) {
    return 80+80*(flipped ? 7-index : index);
}

bool castling(Move move) {
    char piece = history[history.size()-2].board[move.fromRow][move.fromCol];
    return pieceType(piece)=='k' && std::abs(move.toCol-move.fromCol)==2;
}

bool sliding(int row,int col) {
    if (played.empty() || progress()>=1) return false;
    Move move = played.back();
    if (row!=move.toRow) return false;
    if (col==move.toCol) return true;
    return castling(move) && col==(move.toCol==6 ? 5 : 3);
}

void motion() {
    float time = progress();
    if (played.empty() || time>=1) return;
    Move move = played.back();
    const Position& before = history[history.size()-2];
    char piece = before.board[move.fromRow][move.fromCol];
    int takenRow = move.toRow;
    if (pieceType(piece)=='p' && move.fromCol!=move.toCol &&
        before.board[takenRow][move.toCol]=='.') takenRow = move.fromRow;
    char taken = before.board[takenRow][move.toCol];
    float x = coordinate(move.toCol), y = coordinate(move.toRow);
    if (taken!='.') {
        drawPiece(taken,x,coordinate(takenRow),72-40*time,1-time);
        for (int index=0; index<6; index++) {
            float angle = index*PI/3;
            float radius = 15+time*32;
            DrawCircleV({x+radius*std::cos(angle),coordinate(takenRow)+radius*std::sin(angle)},
                        3*(1-time),paper);
        }
    }
    // Ease out as the moving piece settles on the destination square.
    float remaining = (1-time)*(1-time);
    if (castling(move)) {
        int corner = move.toCol==6 ? 7 : 0;
        float rookX = coordinate(move.toCol==6 ? 5 : 3);
        drawPiece(before.board[move.fromRow][corner],rookX+(coordinate(corner)-rookX)*remaining,y,72);
    }
    drawPiece(piece,x+(coordinate(move.fromCol)-x)*remaining,
              y+(coordinate(move.fromRow)-y)*remaining,72);
}

void square(int row, int col, bool check) {
    int x = 40 + 80 * (flipped ? 7-col : col);
    int y = 40 + 80 * (flipped ? 7-row : row);
    const Position& pos = history.back();
    char piece = pos.board[row][col];
    Color fill = (row+col)%2 == 0 ? light : dark;
    if (player.theme==1) fill=(row+col)%2 ? groveDark : groveLight;
    if (player.theme==2) fill=(row+col)%2 ? duskDark : duskLight;
    DrawRectangle(x,y,80,80,fill);
    if (!played.empty()) {
        Move move = played.back();
        if ((move.fromRow == row && move.fromCol == col) ||
            (move.toRow == row && move.toCol == col))
            DrawRectangle(x,y,80,80,Fade(last,0.72f));
    }
    if (selectedRow == row && selectedCol == col) DrawRectangle(x,y,80,80,gold);
    if (check && piece == (pos.whiteToMove ? 'K' : 'k')) DrawRectangle(x,y,80,80,danger);
    if (piece!='.' && !sliding(row,col) && !(dragging && row==selectedRow && col==selectedCol)) drawPiece(piece,x+40,y+40,72);
    if (destination(row,col)) {
        if (piece == '.') DrawCircle(x+40,y+40,9,ink);
        else DrawRing({float(x+40),float(y+40)},32,36,0,360,64,ink);
    }
}

float displayedScore = 0;

// Run once per position. A stale result must never replace a newer score.
static int barScore(Position pos) {
    static std::future<int> analysis;
    static int pending = -1, completed = -1, score = 0;
    if (analysis.valid() && analysis.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
        int result = analysis.get();
        if (pending == revision) {
            score = result;
            completed = revision;
        }
    }
    if (!analysis.valid() && completed != revision) {
        pending = revision;
        analysis = std::async(std::launch::async,tacticalScore,pos,2);
    }
    return score;
}

void evaluationBar() {
    const Position& pos = history.back();
    bool mate = moves.empty() && inCheck(pos,pos.whiteToMove);
    int points = ending.empty() ? barScore(pos) : 0;
    float score = points/100.0f;
    if (mate) score = pos.whiteToMove ? -10 : 10;
    // Only the fill is capped. Keep the actual evaluation in the label.
    float target = std::clamp(score,-10.0f,10.0f);
    displayedScore += (target-displayedScore)*std::min(1.0f,GetFrameTime()*9);
    int height = std::clamp(int(320+32*displayedScore),0,640);
    DrawRectangle(5,40,13,640,raised);
    DrawRectangle(5,680-height,13,height,paper);
    DrawRectangle(4,359,15,2,gold);
    const char* text = TextFormat("%+.2f",score);
    if (std::abs(points)>99000) {
        int distance = (100000-std::abs(points)+1)/2;
        text = TextFormat("%sM%d",points>0 ? "+" : "-",distance);
    }
    if (mate) text = pos.whiteToMove ? "-M" : "+M";
    label(text,29,12,16,gold,true);
    string summary="Even";
    if (points>35) summary="White is better";
    if (points< -35) summary="Black is better";
    if (std::abs(points)>99000) summary="Mate in "+std::to_string((100001-std::abs(points))/2);
    if (mate) summary="Checkmate";
    label(summary,80,10,18,muted);
}

void board() {
    bool check = inCheck(history.back(),history.back().whiteToMove);
    for (int row = 0; row < 8; row++) {
        label(string(1,flipped ? '1'+row : '8'-row),29,70+80*row,16,muted,true);
        label(string(1,flipped ? 'h'-row : 'a'+row),80+80*row,688,16,muted,true);
        for (int col = 0; col < 8; col++) square(row,col,check);
    }
    motion();
    if (dragging && selectedRow>=0)
        drawPiece(history.back().board[selectedRow][selectedCol],GetMouseX(),GetMouseY(),78);
    if (showArrow) {
        Vector2 from={coordinate(arrow.fromCol),coordinate(arrow.fromRow)};
        Vector2 to={coordinate(arrow.toCol),coordinate(arrow.toRow)};
        float angle=std::atan2(to.y-from.y,to.x-from.x);
        DrawLineEx(from,to,7,Fade(gold,0.86f));
        for (float offset : {-0.55f,0.55f})
            DrawLineEx(to,{to.x-22*std::cos(angle+offset),to.y-22*std::sin(angle+offset)},8,gold);
    }
}

string notation(Move move) {
    string text;
    text += 'a'+move.fromCol;
    text += '8'-move.fromRow;
    text += 'a'+move.toCol;
    text += '8'-move.toRow;
    if (move.promotion) text += move.promotion;
    return text;
}

void moveList() {
    label("MOVES",730,147,16,gold);
    int offset=history.front().whiteToMove ? 0 : 1;
    int rows = (int(played.size())+offset+1)/2;
    if (played.empty()) rows=0;
    int maximum = std::max(0,rows-6);
    scroll = std::clamp(scroll+int(GetMouseWheelMove()),0,maximum);
    if (maximum) label("Scroll",893,147,16,muted);
    if (!rows) label("No moves yet",730,178,19,muted);
    for (int line = 0; line < 6; line++) {
        int index = std::max(0,rows-6-scroll)+line;
        if (index >= rows) break;
        int y = 176+line*25;
        label(std::to_string(index+1)+".",730,y,18,muted);
        int first=2*index-offset;
        if (first>=0) label(notation(played[first]),779,y,19,paper);
        if (first+1 < int(played.size()))
            label(notation(played[first+1]),867,y,19,paper);
    }
}

void captures() {
    string white, black;
    for (int index = 0; index < int(played.size()); index++) {
        Move move = played[index];
        const Position& before = history[index];
        char taken = before.board[move.toRow][move.toCol];
        // En passant has an empty destination.
        if (taken == '.' && move.fromCol != move.toCol &&
            pieceType(before.board[move.fromRow][move.fromCol]) == 'p') taken = 'p';
        if (taken == '.') continue;
        string& list = before.whiteToMove ? white : black;
        list += std::toupper(taken);
    }
    label("CAPTURED BY",730,365,16,gold);
    label("White",730,392,17,muted);
    label("Black",730,416,17,muted);
    label(white.empty() ? "-" : white,788,393,15,paper);
    label(black.empty() ? "-" : black,788,417,15,paper);
}

void sidePanel(bool enabled) {
    DrawRectangleRounded({708,40,268,640},0.08f,10,panel);
    label(modes[match.mode],730,55,17,gold);
    if (enabled && button("II",909,47,45)) screen=Pause;
    const Position& pos = history.back();
    string status = pos.whiteToMove ? "White to move" : "Black to move";
    if (inCheck(pos,pos.whiteToMove)) status += " - check";
    if (!myTurn()) status = "Thinking...";
    if (!ending.empty()) status = ending;
    label(status,730,91,20,paper);
    if (match.minutes) {
        label("White  "+clockText(match.remaining.white),378,9,18,paper);
        label("Black  "+clockText(match.remaining.black),545,9,18,paper);
    }
    if (!grades.empty() && enabled)
        label(notation(played[grades.size()-1])+"   "+rating(grades.back().loss),730,341,17,gold);
    DrawLine(730,130,954,130,raised);
    moveList();
    captures();
    if (button("Hint",730,463,107,false,enabled && myTurn())) requestHint();
    if (button("Undo",847,463,107,false,enabled && canUndo())) undo();
    if (button("Flip",730,518,107,false,enabled)) flipped = !flipped;
    if (button("Pause",847,518,107,false,enabled)) screen=Pause;
    if (match.mode==Computer && button(levels[depth-2],730,573,224,false,enabled)) {
        depth=depth==4 ? 2 : depth+1;
        revision++;
    }
    if (button("New game",730,625,224,true,enabled)) {
        saveCurrent();
        activeMatch=false;
        revision++;
        screen=PlayMenu;
    }
}

void restart() {
    displayedScore=0;
    match.depth=depth;
    launch(match);
}


void promotionMenu() {
    DrawRectangle(0,0,1000,720,Fade(background,0.72f));
    DrawRectangleRounded({175,278,370,164},0.12f,8,panel);
    label("Promote pawn",360,300,26,paper,true);
    for (int index = 0; index < int(promotions.size()); index++) {
        Move move = promotions[index];
        int x = 205+80*index;
        bool chosen = button("",x,361,70);
        char piece = history.back().whiteToMove ? std::toupper(move.promotion) : move.promotion;
        drawPiece(piece,x+35,382,42);
        if (chosen) {
            submit(move);
            screen = Game;
            return;
        }
    }
}
void saveSettings() {
    FILE* file = std::fopen("settings.txt","w");
    if (!file) return;
    std::fprintf(file,"%d %d %d",music,effects,int(mutedAudio));
    std::fclose(file);
}

void loadSettings() {
    FILE* file = std::fopen("settings.txt","r");
    if (!file) return;
    int silent = 0;
    if (std::fscanf(file,"%d %d %d",&music,&effects,&silent) == 3)
        mutedAudio = silent != 0;
    music = std::clamp(music,0,100);
    effects = std::clamp(effects,0,100);
    std::fclose(file);
}

void volume(string title, int& level, int y) {
    label(title,345,y+8,21,paper);
    if (button("-",505,y,42)) level = std::max(0,level-10);
    if (button("+",613,y,42)) level = std::min(100,level+10);
    label(std::to_string(level)+"%",580,y+9,19,gold,true);
}

void dialog(string title) {
    DrawRectangle(0,0,1000,720,Fade(background,0.88f));
    DrawRectangleRounded({240,104,520,512},0.06f,8,panel);
    float width = MeasureTextEx(bold,title.c_str(),45,0).x;
    DrawTextEx(bold,title.c_str(),{500-width/2,160},45,0,paper);
    DrawRectangle(470,229,60,3,gold);
}

void showResult(bool resignation) {
    silence();
    revision++;
    resigned = resignation;
    screen = Over;
    victoryStart = GetTime();
    if (match.mode==Local && !previewing) return;
    if (winner == humanWhite) cue(Win);
    else cue(Loss);
}

#include "pages.inc"

void settingsPage() {
    dialog("Settings");
    volume("Music",music,277);
    volume("Effects",effects,341);
    if (button(mutedAudio ? "Muted" : "Mute",345,405,310)) mutedAudio = !mutedAudio;
    if (button("Game options",345,461,310)) screen=Options;
    if (button("Back",345,522,310,true) || IsKeyPressed(KEY_ESCAPE)) {
        saveSettings();
        savePlayer(player);
        screen = previous;
    }
}

void instructions() {
    dialog("How to Play");
    int y = 263;
    for (const char* line : {"Trap the enemy king in check to win.",
        "Select a piece, then a dot or capture ring.",
        "Pawns advance and capture diagonally.",
        "Rooks move straight, bishops diagonally.",
        "Queens do both. Knights jump in an L.",
        "Kings step once or castle two squares.",
        "Promote on the last rank. Esc pauses play."}) {
        label(line,500,y,19,paper,true);
        y += 32;
    }
    if (button("Try a lesson",345,508,150,true)) lesson(0);
    if (button("Home",505,508,150)) screen=Home;
}



void gameOver() {
    if (mateScreen) {
        float time = float(GetTime()-victoryStart);
        bool won = winner == humanWhite;
        victory(pieces,winner,won,time);
        label(timeout ? "TIME" : resigned ? "RESIGNATION" : "CHECKMATE",90,183,21,won ? gold : rose);
        label(match.mode==Local ? "Game over" : won ? "Victory" : "Defeat",85,212,74,paper);
        label(winner ? "White wins" : "Black wins",90,305,31,paper);
        if (button(previewing ? "Quick play" : "Rematch",90,405,264,true)) {
            if (previewing) requestGame(Match{});
            else restart();
        }
        if (button("Home",90,465,264)) screen = Home;
        string caption=won ? "Well played." : "Ready for another round?";
        if (match.mode==Local) caption="Pass the board.";
        else if (won && match.mode==Challenge) caption="Challenge cleared!";
        else if (won && records().streak>1) caption=std::to_string(records().streak)+" wins in a row!";
        else if (!won && resigned) caption="Time to regroup.";
        else if (timeout) caption=won ? "You beat the clock." : "Out of time.";
        label(caption,90,350,19,muted);
        if (!previewing && !archive.empty() && button("Review",90,525,264))
            startReview(int(archive.size())-1);
        fadeVictory(time);
        return;
    }
    dialog("Game Over");
    label(ending,500,290,28,gold,true);
    if (button("Rematch",345,400,310,true)) restart();
    if (button("Home",345,465,310)) screen = Home;
    if (!archive.empty() && button("Review",345,525,310)) startReview(int(archive.size())-1);
}
} // namespace

bool takeFullscreenRequest() {
    bool requested=fullscreenRequest;
    fullscreenRequest=false;
    return requested;
}

bool quitRequested() { return quitting; }

void setupGui() {
    ChangeDirectory(GetApplicationDirectory());
    SetExitKey(KEY_NULL);
    loadSettings();
    loadPlayer(player);
    archive=readMatches(true);
    vector<Match> saves=readMatches(false);
    hasSave=!saves.empty();
    if (hasSave) saved=saves.back();
    openAudio();
    // A local sprite sheet can override the included set.
    const char* sheetPath = FileExists("assets/pieces.png") ? "assets/pieces.png" : "assets/default.png";
    pieces = LoadTexture(sheetPath);
    if (pieces.id) {
        GenTextureMipmaps(&pieces);
        SetTextureFilter(pieces,TEXTURE_FILTER_TRILINEAR);
    }
    const char* path = "C:/Windows/Fonts/seguisb.ttf";
    bold = LoadFontEx("C:/Windows/Fonts/seguibl.ttf",120,nullptr,0);
    SetTextureFilter(bold.texture,TEXTURE_FILTER_BILINEAR);
    customFont = FileExists(path);
    font = customFont ? LoadFontEx(path,64,nullptr,0) : GetFontDefault();
    SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
}

static void checkEnd() {
    if (!activeMatch || ending.empty()) return;
    winner=!history.back().whiteToMove;
    mateScreen=moves.empty() && inCheck(history.back(),!winner);
    finishMatch(mateScreen ? (winner ? "White" : "Black") : "Draw");
    if (mateScreen) {
        beginScene(history.back(),played.back(),pieces,font,false);
        screen=Cinema;
    } else screen=Over;
}

static void drawPage() {
    updateAudio(music,effects,mutedAudio);
    ClearBackground(background);
    memeAudio(player.memes);
    clockStep();
    Screen before=screen;
    if (IsKeyPressed(KEY_ESCAPE)) back();
    if (screen==Game && before==Game) {
        if (IsKeyPressed(KEY_U) && canUndo()) undo();
        if (IsKeyPressed(KEY_F)) flipped=!flipped;
        if (IsKeyPressed(KEY_H)) requestHint();
        pollHint();
        updateEngine();
        clickBoard();
        if (!training()) updateGrades(played);
        if (!promotions.empty()) screen=Promotion;
        checkEnd();
    }
    if ((screen == Home || screen == Game) && (IsKeyPressed(KEY_F8) || IsKeyPressed(KEY_F9))) {
        if (activeMatch) saveCurrent();
        previewing=true;
        activeMatch=false;
        timeout=false;
        winner = IsKeyPressed(KEY_F8) ? humanWhite : !humanWhite;
        mateScreen = true;
        Position preview = history.back();
        preview.whiteToMove = !winner;
        beginScene(preview,{0,1,0,1},pieces,font,true);
        screen = Cinema;
    }
    if (screen==Game || screen==Promotion || screen==Pause || screen==Cinema || screen==Review) board();
    if (player.bar && ((screen==Game && !training()) || screen==Review || screen==Cinema)) evaluationBar();
    if (screen == Cinema) {
        sidePanel(false);
        if (sceneFrame(history.back())) showResult(false);
        return;
    }
    Screen current = screen;
    if (current==Game && training()) trainingPanel();
    else if (current == Game) sidePanel(true);
    else if (current == Home || current == Pause) navigation();
    else if (current == Setup) startMenu();
    else if (current == Settings) settingsPage();
    else if (current == Help) instructions();
    else if (current == Promotion) promotionMenu();
    else if (current == Over) gameOver();
    else otherPage(current);
    if (current==Over && screen!=Over) silence();
    if (current==Promotion && screen==Game) checkEnd();

}

void frame() {
    static Screen shown = Home;
    static double changed = -1;
    pointer = false;
    Screen current = screen;
    if (current!=shown) {
        changed = GetTime();
        shown = current;
    }
    // Ignore only the second press of a double click inherited by another page.
    static double lastPress=-1;
    static Vector2 lastPoint={};
    static Screen pressedOn=Home;
    ignoreClick=false;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 point=GetMousePosition();
        ignoreClick=pressedOn!=current && GetTime()-lastPress<0.26 &&
            std::abs(point.x-lastPoint.x)<6 && std::abs(point.y-lastPoint.y)<6;
        lastPress=GetTime();
        lastPoint=point;
        pressedOn=current;
    }
    drawPage();
    // Fade the new page in without holding up input.
    float fade = 1-float(GetTime()-changed)/0.15f;
    if (fade>0 && current!=Cinema && current!=Over)
        DrawRectangle(0,0,1000,720,Fade(background,fade*fade));
    SetMouseCursor(pointer ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}

void closeGui() {
    saveCurrent();
    savePlayer(player);
    saveSettings();
    closeAudio();
    UnloadFont(bold);

    if (worker.valid()) worker.wait();
    if (pieces.id) UnloadTexture(pieces);
    if (customFont) UnloadFont(font);
}
