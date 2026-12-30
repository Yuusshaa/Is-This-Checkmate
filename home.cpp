#include "home.h"
#include "theme.h"
#include <cmath>

static void stroke(float x,float y,float u,float v,Color color,float width=2) {
    DrawLineEx({x,y},{u,v},width,color);
}

void knightPanel(Texture2D pieces, int mood, bool black, bool hover) {
    for (int row=0;row<4;row++) {
        for (int col=0;col<4;col++) {
            Color tile = (row+col)%2 ? cocoa : walnut;
            DrawRectangle(508+106*col,148+106*row,106,106,tile);
        }
    }
    // A short hop every few seconds, with the shadow tightening on takeoff.
    float phase = std::fmod(float(GetTime()),4.5f);
    float hop = phase<0.55f ? std::sin(phase*PI/0.55f) : 0;
    float lift = hop*23 + 3*std::sin(GetTime()*2);
    DrawEllipse(713,509,91-hop*18,10,Fade(background,0.55f));
    float cell = pieces.width/6.0f;
    float angle = -6+hop*6;
    if (hover) angle -= 5;
    if (mood==0) angle -= 10;
    if (mood==2) angle += 10;
    DrawTexturePro(pieces,{3*cell,black ? cell : 0,cell,cell},{720,346-lift,374,374},
                   {187,187},angle,paper);
    if (mood==0) {
        DrawText("z",574,255,22,paper);
        DrawText("Z",552,230,26,paper);
    } else if (mood==2) {
        stroke(558,282,615,253,rose,5);
        stroke(574,303,615,267,rose,4);
    } else {
        stroke(596,255-lift,572,229-lift,gold,6);
        stroke(615,244-lift,607,211-lift,gold,6);
        stroke(583,275-lift,553,265-lift,gold,6);
    }
}

int homePage(Texture2D pieces, Font bold, Font font, bool hasSave) {
    DrawTextEx(bold,"Is This",{64,102},82,-2,paper);
    DrawTextEx(bold,"Checkmate",{64,175},78,-2,paper);
    float end = MeasureTextEx(bold,"Checkmate",78,-2).x;
    DrawTextEx(bold,"?",{64+end,175+3*std::sin(float(GetTime())*3)},78,-2,gold);
    const char* names[] = {"Play","Continue","Training","Profile","Settings","How to Play","Quit"};
    int choice = -1;
    static float emphasis[7] = {};
    for (int index=0; index<7; index++) {
        float y = index==0 ? 306 : 325+46*index;
        Rectangle area = {68,y,312,index==0 ? 57.0f : 45.0f};
        bool enabled=index!=1 || hasSave;
        bool hover = enabled && CheckCollisionPointRec(GetMousePosition(),area);
        float& amount = emphasis[index];
        amount += ((hover ? 1 : 0)-amount)*std::fmin(1,GetFrameTime()*16);
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) choice = index;
        float x = 348+6*amount;
        if (index==0) {
            DrawRectangleRounded(area,0.26f,12,gold);
            DrawRectangleRounded(area,0.26f,12,Fade(paper,0.23f*amount));
            DrawTextEx(bold,names[index],{90+amount*4,317},30,0,ink);
            stroke(x-26,335,x+6,335,ink,3);
            stroke(x-6,323,x+7,336,ink,3);
            stroke(x-6,347,x+7,334,ink,3);
        } else {
            DrawTextEx(font,names[index],{70+amount*7,y+11},24,0,enabled ? (hover ? gold : paper) : walnut);
            stroke(x,y+21,x+6,y+27,muted);
            stroke(x,y+33,x+6,y+27,muted);
            if (index<6) DrawLine(68,int(y)+45,380,int(y)+45,divider);
        }
    }
    knightPanel(pieces,1,false,emphasis[0]>0.5f);
    return choice;
}
