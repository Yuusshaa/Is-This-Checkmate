#include "cutscene.h"
#include "theme.h"
#include "audio.h"
#include <cmath>
#include <algorithm>

// Seconds measured from the first cinematic frame.
const float hold = 1, fadeIn = 0.65f, closeUp = 3, reveal = 5.5f;
const float dash = 8, impact = 9, titleTime = 10, finish = 12, fadeOut = 0.55f;
static double start;
static bool started, swung, exploded;
static int kingRow, kingCol, attackRow, attackCol;
static char attacker;
static bool whiteWins;
static Texture2D sheet;
static Font face;

// Keep all blockers in place, but let only one enemy piece attack.
static bool givesCheck(Position pos, int row, int col) {
    for (int y=0; y<8; y++)
        for (int x=0; x<8; x++)
            if ((y!=row || x!=col) && pos.board[y][x]!='.')
                pos.board[y][x] = whiteWins ? 'p' : 'P';
    return isAttacked(pos,kingRow,kingCol,whiteWins);
}

void beginScene(Position pos, Move lastMove, Texture2D pieces, Font font, bool demo) {
    sheet = pieces;
    face = font;
    start = GetTime()+hold;
    started = swung = exploded = false;
    whiteWins = !pos.whiteToMove;
    for (int row=0; row<8; row++)
        for (int col=0; col<8; col++)
            if (pos.board[row][col]==(whiteWins ? 'k' : 'K')) {
                kingRow=row;
                kingCol=col;
            }
    attackRow = lastMove.toRow;
    attackCol = lastMove.toCol;
    // Prefer the moved piece in double check. Also handle discovered mates.
    if (!demo && !givesCheck(pos,attackRow,attackCol)) {
        for (int row=0; row<8; row++)
            for (int col=0; col<8; col++)
                if (pos.board[row][col]!='.' && isWhite(pos.board[row][col])==whiteWins &&
                    givesCheck(pos,row,col)) {
                    attackRow=row;
                    attackCol=col;
                }
    }
    attacker = demo ? 'n' : pieceType(pos.board[attackRow][attackCol]);
}

static float unit(float value) {
    return std::clamp(value,0.0f,1.0f);
}

static void sprite(char type, bool white, float x, float y, float size, float angle, Color tint) {
    float cell = sheet.width/6.0f;
    int index = int(std::string("kqbnrp").find(type));
    Rectangle source = {index*cell,white ? 0 : cell,cell,cell};
    DrawTexturePro(sheet,source,{x,y,size,size},{size/2,size/2},angle,tint);
}

static void halo(float x, float y, float radius, Color color) {
    DrawCircleGradient({x,y},radius,color,Fade(color,0));
}

static void embers(float time, Color color) {
    for (int index=0; index<106; index++) {
        float x = std::fmod(index*173+time*(14+index%38),1060.0f)-30;
        float y = 740-std::fmod(index*97+time*(20+index%55),760.0f);
        halo(x,y,5+index%9,Fade(color,0.22f));
        DrawCircleV({x,y},1+index%3,Fade(color,0.72f));
    }
}

static void portrait(char type, bool white, float x, float y, float size, float tilt, Color glow) {
    halo(x,y,size*0.77f,glow);
    // Offset copies give the flat sprite a luminous rim and a dark bevel.
    BeginBlendMode(BLEND_ADDITIVE);
    for (int layer=1; layer<=7; layer++)
        sprite(type,white,x,y,size+layer*6,tilt,Fade(glow,0.08f));
    EndBlendMode();
    sprite(type,white,x+5,y+10,size,tilt,BLACK);
    sprite(type,white,x,y,size,tilt,WHITE);
}

static void boardShot(Position pos, float time) {
    float zoom = time/closeUp;
    Camera2D camera = {{500,360},{kingCol*100.0f+50,kingRow*100.0f+50},
                       -10+13*zoom,1.12f+zoom*1.8f};
    BeginMode2D(camera);
    for (int row=0; row<8; row++) {
        for (int col=0; col<8; col++) {
            int x = col*100, y = row*100;
            DrawRectangle(x,y,100,100,(row+col)%2 ? dark : light);
        }
    }
    DrawRectangle(0,0,800,800,Fade(background,0.52f));
    for (int row=0; row<8; row++) {
        for (int col=0; col<8; col++) {
            float x = col*100+50, y = row*100+50;
            char piece = pos.board[row][col];
            if (piece=='.') continue;
            if ((row==kingRow && col==kingCol) || (row==attackRow && col==attackCol)) {
                halo(x,y,115,rose);
                DrawRectangleLinesEx({x-50,y-50,100,100},2,rose);
            }
            sprite(pieceType(piece),isWhite(piece),x,y,96,0,WHITE);
        }
    }
    EndMode2D();
}

static void strike(float time) {
    float progress = unit((time-dash)/(impact-dash));
    // A short rush followed by a held frame makes the hit readable.
    float rush = unit(progress/0.32f);
    float freeze = unit((progress-0.32f)/0.68f);
    float x = -230+1460*rush;
    float y = 530-340*rush;
    float size = 435+55*freeze;

    halo(500,360,460,midnight);
    if (rush<0.5f) portrait('k',!whiteWins,500,360,size,0,rose);
    else {
        // The light narrows while the king hangs in place before the blast.
        portrait('k',!whiteWins,500,360,size,-4*freeze,rose);
        Vector2 left = {0,480};
        Vector2 right = {1000,240};
        BeginBlendMode(BLEND_ADDITIVE);
        for (int layer=1; layer<=8; layer++)
            DrawLineEx(left,right,layer*5*(1-freeze)+1,Fade(ice,0.09f));
        DrawLineEx(left,right,3-2*freeze,WHITE);
        halo(500,360,85+125*freeze*freeze,Fade(ice,0.8f));
        EndBlendMode();
    }
    if (rush<1) {
        for (int trail=8; trail>=1; trail--)
            sprite(attacker,whiteWins,x-35*trail,y+8*trail,360,-12,Fade(ice,0.07f));
        portrait(attacker,whiteWins,x,y,360,-12,ice);
    }
    DrawRectangle(0,0,1000,720,Fade(WHITE,unit(1-std::abs(rush-0.5f)*7)));
}

static void burst(float age) {
    float radius = age*950;
    DrawRing({500,360},radius,radius+12,0,360,96,Fade(ice,unit(1-age)));
    for (int index=0; index<64; index++) {
        float angle = index*2.4f;
        float speed = 135+(index*73)%540;
        float x = 500+std::cos(angle)*speed*age;
        float y = 360+std::sin(angle)*speed*age+110*age*age;
        halo(x,y,105,Fade(muted,0.1f*unit(1-age/2)));
        if (index%4==0)
            sprite("prnb"[(index/4)%4],index%3==0,x,y,64,age*speed,Fade(WHITE,unit(2-age)));
        else DrawPoly({x,y},3,5+index%14,age*speed,Fade(gold,unit(1.5f-age)));
    }
    DrawRectangle(0,0,1000,720,Fade(WHITE,unit(1-age*4)));
}

static void center(const char* text, int y, float size, Color color) {
    float width = MeasureTextEx(face,text,size,3).x;
    DrawTextEx(face,text,{500-width/2,float(y)},size,3,color);
}

bool sceneFrame(Position pos) {
    float time = float(GetTime()-start);
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE) || time>=finish) return true;
    if (time<0) return false;
    if (!started) {
        silence();
        cue(Mate);
        started = true;
    }
    if (!swung && time>=dash) {
        cue(Slash);
        swung = true;
    }
    if (!exploded && time>=impact) {
        cue(Boom);
        exploded = true;
    }
    float age = time-impact;
    float shake = age>=0 ? 20*unit(1-age*2) : 0;
    DrawRectangle(0,0,1000,720,background);
    if (time<closeUp) boardShot(pos,time);
    else {
        Camera2D camera = {{shake*std::sin(time*90),shake*std::cos(time*75)},{0,0},0,1};
        BeginMode2D(camera);
        halo(500,350,600,midnight);
        if (time<reveal) {
            portrait('k',!whiteWins,500,365,450+(time-closeUp)*155,-6,rose);
            sprite(attacker,whiteWins,110,430,650,12,Fade(BLACK,unit(time-closeUp)));
        } else if (time<dash) {
            float progress = (time-reveal)/(dash-reveal);
            halo(500,355,450,ice);
            DrawCircleGradient({500,355},242,paper,ice);
            portrait(attacker,whiteWins,500,360,480+165*progress,-26+32*progress,ice);
            halo(500,315,45,WHITE);
        } else if (time<impact) strike(time);
        else burst(age);
        EndMode2D();
    }
    embers(time,time<reveal ? rose : ice);
    DrawRectangleGradientH(0,0,300,720,background,BLANK);
    DrawRectangleGradientH(700,0,300,720,BLANK,background);
    if (time>=titleTime) {
        center("CHECKMATE",270,85,paper);
        center(whiteWins ? "WHITE WINS" : "BLACK WINS",390,32,gold);
    }
    DrawRectangle(0,0,1000,720,Fade(background,unit((time-finish+fadeOut)/fadeOut)));
    DrawRectangle(0,0,1000,720,Fade(background,unit(1-time/fadeIn)));
    return false;
}

void victory(Texture2D pieces, bool winner, bool won, float time) {
    sheet = pieces;
    DrawRectangle(0,0,1000,720,background);
    Color glow = won ? gold : danger;
    portrait('k',winner,700,350+8*std::sin(time),590,0,glow);
    DrawRectangleGradientH(0,0,720,720,background,BLANK);
    embers(time,won ? gold : rose);
    if (!won) DrawRectangle(0,0,1000,720,Fade(background,0.4f));
}

void fadeVictory(float time) {
    DrawRectangle(0,0,1000,720,Fade(background,unit(1-time/fadeOut)));
}


