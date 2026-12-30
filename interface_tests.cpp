// Standalone UI integration test. Run in an empty folder with a copy of assets.
#include "raylib.h"
#include "rlgl.h"
#include <cstdio>
#include <cstdlib>
static int key;
static Vector2 simulatedMouse;
static bool releasing=false;
#define IsKeyPressed(code) (key==code)
#define IsMouseButtonPressed(code) (simulatedMouse.x>=0 && code==MOUSE_BUTTON_LEFT && !releasing)
#define IsMouseButtonReleased(code) releasing
#define GetMousePosition() simulatedMouse
#define GetMouseX() int(simulatedMouse.x)
#define GetMouseY() int(simulatedMouse.y)
#include "home.cpp"
#include "gui.cpp"
#include "cutscene.cpp"
#define VERIFY(condition) do { if (!(condition)) { std::printf("FAILED line %d: %s\n",__LINE__,#condition); return 1; } } while(false)

void tick(float x=-1,float y=-1,int pressed=0) {
    key=pressed;
    simulatedMouse={x,y};
    BeginDrawing();
    frame();
    EndDrawing();
}
void escapePage() { tick(-1,-1,KEY_ESCAPE); }
void snap(const char* name) {
    tick();
    WaitTime(0.18);
    key=0;
    simulatedMouse={-1,-1};
    BeginDrawing();
    frame();
    rlDrawRenderBatchActive();
    Image shot=LoadImageFromScreen();
    ExportImage(shot,name);
    UnloadImage(shot);
    EndDrawing();
}
int main() {
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1000,720,"Integration tests");
    ChangeDirectory(GetApplicationDirectory());
    // Never run against a player's game folder.
    if (FileExists("build.bat") || FileExists("player.txt") || FileExists("continue.txt")
        || FileExists("settings.txt") || FileExists("matches.txt")) return 2;
    setupGui();
    mutedAudio=true;
    snap("home.png");
    tick(170,333);
    VERIFY(screen==PlayMenu);
    tick(170,333);
    VERIFY(screen==PlayMenu);
    tick(160,320);
    VERIFY(screen==Setup && pendingMatch.mode==Local);
    tick(160,366);
    tick(140,540);
    VERIFY(screen==Game && match.minutes==3 && activeMatch);
    tick(400,560);
    releasing=true;
    tick(400,400);
    releasing=false;
    VERIFY(played.size()==1);
    tick(400,160);
    tick(400,320);
    VERIFY(played.size()==2);
    tick(-1,-1,KEY_U);
    VERIFY(played.size()==1);
    tick(-1,-1,KEY_F);
    VERIFY(flipped);
    tick(-1,-1,KEY_H);
    snap("local.png");
    VERIFY(showArrow);
    escapePage();
    VERIFY(screen==Pause);
    double left=match.remaining.black;
    tick();
    VERIFY(match.remaining.black==left);
    tick(460,465);
    VERIFY(screen==Home && hasSave);
    auto saves=readMatches(false);
    VERIFY(saves.size()==1 && saves[0].moves.size()==1 && saves[0].flipped);
    tick(145,392);
    VERIFY(screen==Game && played.size()==1 && flipped);
    escapePage();
    tick(440,348);
    VERIFY(screen==ConfirmRestart);
    tick(454,470);
    VERIFY(screen==Pause && played.size()==1);
    tick(440,348);
    tick(430,416);
    VERIFY(screen==Game && played.empty());
    match.remaining.white=0;
    tick();
    VERIFY(screen==Over && timeout && !winner && archive.size()==1);
    tick(150,482);
    VERIFY(screen==Home);
    tick(120,331);
    tick(134,211);
    VERIFY(screen==Game && solo());
    tick(400,560);
    tick(400,400);
    tick();
    escapePage();
    WaitTime(0.4);
    tick();
    VERIFY(played.size()==1);
    tick(444,530);
    VERIFY(screen==ConfirmResign);
    tick(440,403);
    VERIFY(screen==Over && resigned && !winner);
    tick(140,542);
    VERIFY(screen==Review);
    tick(898,462);
    snap("review.png");
    VERIFY(played.size()==1 && grades.size()==1);
    tick(810,630);
    VERIFY(screen==Archive);
    escapePage();
    VERIFY(screen==Profile);
    tick(680,470);
    tick(160,321);
    VERIFY(screen==Stats && records().losses==1);
    escapePage();
    tick(180,380);
    VERIFY(screen==Awards);
    escapePage();
    escapePage();
    VERIFY(screen==Home);
    tick(160,437);
    VERIFY(screen==Training);
    tick(181,329);
    VERIFY(screen==Editor);
    tick(870,270);
    tick(790,555);
    VERIFY(screen==Editor && !message.empty());
    tick(790,330);
    tick(790,555);
    VERIFY(screen==Game && match.mode==Analysis);
    tick(400,560);
    tick(400,400);
    tick();
    VERIFY(played.size()==1 && myTurn());
    goHome();
    for (int level=0;level<4;level++) {
        lesson(level);
        submit(lessonTarget(level));
        VERIFY(exerciseDone);
        puzzle(level);
        if (level<3 && level>0) VERIFY(solution(history.back(),level).fromRow==-1);
        for (int i=0;i<4 && !exerciseDone;i++) {
            Move hint=exerciseHint(history.back(),level,int(played.size()));
            VERIFY(hint.fromRow>=0);
            bool legal=false;
            for (Move m : moves) if (sameMove(hint,m)) legal=true;
            VERIFY(legal);
            submit(hint);
        }
        VERIFY(exerciseDone);
    }
    for (int index=4; index<=5; index++) {
        puzzle(index);
        Move hint=exerciseHint(history.back(),index,0);
        bool legal=false;
        for (Move move : moves) if (sameMove(hint,move)) legal=true;
        VERIFY(legal);
        submit(hint);
        VERIFY(exerciseDone);
    }
    VERIFY(solvedCount()==6);
    goHome();
    tick(140,531);
    VERIFY(screen==Settings);
    tick(420,473);
    VERIFY(screen==Options);
    tick(630,367);
    VERIFY(player.theme==2);
    snap("options.png");
    tick(160,539);
    VERIFY(screen==Shortcuts);
    escapePage();
    escapePage();
    escapePage();
    VERIFY(screen==Home);
    tick(170,582);
    VERIFY(screen==Help);
    escapePage();
    Match duel;
    duel.mode=Challenge;
    launch(duel);
    play({6,4,4,4});
    play({1,5,2,5});
    play({6,3,4,3});
    play({1,6,3,6});
    play({7,3,3,7});
    tick();
    VERIFY(screen==Cinema && player.challenges==1);
    tick(-1,-1,KEY_SPACE);
    VERIFY(screen==Over && winner);
    tick(156,480);
    VERIFY(readMatches(true).size()==3);
    Match promotion;
    promotion.mode=Analysis;
    promotion.initial.board[1][0]='P';
    promotion.initial.board[0][0]='.';
    launch(promotion);
    tick(80,160);
    tick(80,80);
    VERIFY(screen==Promotion);
    tick(470,380);
    VERIFY(history.back().board[0][0]=='N');
    goHome();
    // A new match requires explicit confirmation when Continue is available.
    launch(Match{});
    goHome();
    tick(120,339);
    tick(155,212);
    VERIFY(screen==ReplaceSave);
    tick(458,467);
    VERIFY(screen==PlayMenu && hasSave);
    tick(158,265);
    VERIFY(screen==Setup);
    tick(270,212);
    tick(314,272);
    tick(308,368);
    tick(277,425);
    VERIFY(screen==Editor);
    tick(764,569);
    VERIFY(screen==Setup && customBoard);
    tick(172,540);
    VERIFY(screen==ReplaceSave);
    tick(425,410);
    VERIFY(screen==Game && !humanWhite && depth==4);
    tick();
    for (int i=0; i<300 && played.empty();i++) {
        WaitTime(0.01);
        tick();
    }
    VERIFY(played.size()==1 && !canUndo());
    goHome();
    tick(150,622);
    VERIFY(quitting);
    closeGui();
    CloseWindow();
    puts("All interface checks passed.");
}
