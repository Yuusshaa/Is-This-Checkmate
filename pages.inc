// Menu pages use the same controls and typography as the game.
void title(string text) {
    DrawTextEx(bold,text.c_str(),{68,98},49,-1,paper);
}

bool rowButton(string text,int row,bool primary=false,bool enabled=true) {
    return button(text,68,195+55*row,336,primary,enabled);
}

bool customBoard=false;
void playPage() {
    title("Play");
    knightPanel(pieces,1,false,false);
    if (rowButton("Quick play",0,true)) requestGame(Match{});
    if (rowButton("Custom game",1)) {
        customBoard=false;
        pendingMatch=Match{};
        screen=Setup;
    }
    if (rowButton("Local multiplayer",2)) {
        customBoard=false;
        pendingMatch=Match{};
        pendingMatch.mode=Local;
        screen=Setup;
    }
    if (rowButton("Challenges",3)) screen=Challenges;
    if (rowButton("Home",5)) goHome();
}

bool editingSetup=false;
void startMenu() {
    Match& game=pendingMatch;
    bool local=game.mode==Local;
    title(local ? "Two players" : "Custom game");
    knightPanel(pieces,game.depth-2,!game.humanWhite,false);
    if (!local) {
        if (button("White",68,192,162,game.humanWhite)) game.humanWhite=true;
        if (button("Black",242,192,162,!game.humanWhite)) game.humanWhite=false;
        for (int index=0;index<3;index++)
            if (button(levels[index],68+114*index,253,108,game.depth==index+2)) game.depth=index+2;
    } else label("Take turns on the same board.",68,217,22,muted);
    label("MINUTES PER SIDE",68,320,16,gold);
    const int times[]={0,3,5,10,15};
    for (int i=0;i<5;i++)
        if (button(i ? std::to_string(times[i]) : "Off",68+68*i,346,62,game.minutes==times[i]))
            game.minutes=times[i];
    if (button("Standard",68,412,162,!customBoard)) {
        customBoard=false;
        game.initial=startPosition();
    }
    if (button("Edit board",242,412,162,customBoard)) {
        edited=game.initial;
        editingSetup=true;
        message.clear();
        screen=Editor;
    }
    if (rowButton("Start game",6,true)) requestGame(game);
    if (rowButton("Back",7)) screen=PlayMenu;
}

void trainingPage() {
    title("Training");
    knightPanel(pieces,0,false,false);
    if (rowButton("Puzzles",0,true)) screen=PuzzleList;
    if (rowButton("Free analysis",1)) {
        Match sandbox;
        sandbox.mode=Analysis;
        launch(sandbox);
    }
    if (rowButton("Board editor",2)) {
        editingSetup=false;
        edited=startPosition();
        message.clear();
        screen=Editor;
    }
    if (rowButton("Interactive lessons",3)) lesson(0);
    if (rowButton("Home",5)) goHome();
}

void exercises() {
    bool challenge=screen==Challenges;
    title(challenge ? "Challenges" : "Puzzles");
    knightPanel(pieces,challenge ? 2 : 1,false,false);
    if (challenge) {
        label("Win as White to unlock the next opponent.",68,178,18,muted);
        const char* names[]={"I   /   Easy","II   /   Medium","III   /   Hard"};
        for (int level=0;level<3;level++) {
            string name=names[level];
            if (level<player.challenges) name+="   -   Cleared";
            if (level>player.challenges) name+="   -   Locked";
            if (rowButton(name,level+1,level==player.challenges,level<=player.challenges)) {
                Match duel;
                duel.mode=Challenge;
                duel.level=level;
                duel.depth=level+2;
                requestGame(duel);
            }
        }
    } else {
        for (int index=0;index<6;index++) {
            string name=tasks[index];
            if (player.solved[index]) name+="    /    Solved";
            if (rowButton(name,index)) puzzle(index);
        }
    }
    if (rowButton("Back",6)) screen=challenge ? PlayMenu : Training;
}

void trainingPanel() {
    const char* lessons[]={"Pawn advance","Knight jump","Bishop diagonal","Castling"};
    const char* guides[]={"Advance e2 to e4.","Jump g1 to f3.","Slide f1 to c4.","Move e1 to g1."};
    bool learn=match.mode==Lesson;
    int index=learn ? lessonIndex : match.level;
    label(learn ? "LESSON" : "PUZZLE",718,80,18,gold);
    label(learn ? lessons[index] : tasks[index],718,115,25,paper);
    label(learn ? guides[index] : "White to move",718,165,20,muted);
    label(message,718,216,21,gold);
    if (exerciseDone) {
        if (button(index==(learn ? 3 : 5) ? "Finish" : "Next",718,308,230,true)) {
            if (index==(learn ? 3 : 5)) screen=Training;
            else if (learn) lesson(index+1);
            else puzzle(index+1);
        }
    } else if (button("Hint",718,308,230,true)) requestHint();
    if (button("Retry",718,365,230)) restart();
    if (button("Back",718,422,230)) screen=learn ? Training : PuzzleList;
}

void editorPage() {
    label("Board editor",710,44,28,paper);
    string palette="KQBNRPkqbnrp";
    for (int i=0;i<12;i++) {
        int x=710+i%4*63, y=100+i/4*50;
        if (button("",x,y,57,brush==palette[i])) brush=palette[i];
        drawPiece(palette[i],x+29,y+21,40);
    }
    if (button("Erase",710,255,118,brush=='.')) brush='.';
    if (button("Clear",840,255,116))
        for (auto& rank : edited.board) for (char& cell : rank) cell='.';
    if (button("Reset board",710,310,246)) edited=startPosition();
    if (button(edited.whiteToMove ? "White to move" : "Black to move",710,365,246))
        edited.whiteToMove=!edited.whiteToMove;
    for (int row=0;row<8;row++) {
        for (int col=0;col<8;col++) {
            int x=40+80*col, y=40+80*row;
            DrawRectangle(x,y,80,80,(row+col)%2 ? dark : light);
            Rectangle area={float(x),float(y),80,80};
            char& piece=edited.board[row][col];
            if (!ignoreClick && CheckCollisionPointRec(GetMousePosition(),area)) {
                DrawRectangleLinesEx(area,3,gold);
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) piece=brush;
                if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) piece='.';
            }
            if (piece!='.') drawPiece(piece,x+40,y+40,72);
        }
    }
    label("Right-click to erase.",710,430,17,muted);
    label("Custom castling rights off.",710,454,17,muted);
    label(message,710,496,17,gold);
    if (button(editingSetup ? "Use board" : "Analyze",710,548,246,true)) {
        edited.whiteCastleShort=edited.whiteCastleLong=false;
        edited.blackCastleShort=edited.blackCastleLong=false;
        if (!validBoard(edited) || !result({edited},legalMoves(edited)).empty())
            message="Use a playable position.";
        else if (editingSetup) {
            pendingMatch.initial=edited;
            customBoard=true;
            screen=Setup;
        } else {
            Match sandbox;
            sandbox.mode=Analysis;
            sandbox.initial=edited;
            launch(sandbox);
        }
    }
    if (button("Back",710,609,246)) screen=editingSetup ? Setup : Training;
}

void profilePage() {
    title("Profile");
    drawPiece("KQBNRP"[player.avatar],690,300,230);
    if (button("Change avatar",566,450,248)) player.avatar=(player.avatar+1)%6;
    if (rowButton(naming ? player.name+"_" : player.name,0,true)) naming=!naming;
    if (naming) {
        int key=GetCharPressed();
        while (key) {
            if (key>=32 && key<=126 && player.name.size()<14) player.name+=char(key);
            key=GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !player.name.empty()) player.name.pop_back();
        if (IsKeyPressed(KEY_ENTER)) naming=false;
    }
    if (!naming && player.name.empty()) player.name="Player";
    label("Click your name to edit",68,244,16,muted);
    if (rowButton("Statistics",2)) screen=Stats;
    if (rowButton("Achievements",3)) screen=Awards;
    if (rowButton("Match history",4)) {
        archivePage=0;
        screen=Archive;
    }
    if (rowButton("Home",6)) goHome();
    if (screen!=Profile) {
        if (player.name.empty()) player.name="Player";
        naming=false;
        savePlayer(player);
    }
}

void recordPage() {
    Records stats=records();
    if (screen==Stats) {
        title("Statistics");
        label("Against the engine",68,178,21,muted);
        const char* names[]={"Wins","Draws","Losses","Win streak","Best streak","Fastest win (plies)","Puzzles solved"};
        int numbers[]={stats.wins,stats.draws,stats.losses,stats.streak,stats.longest,stats.quickest,solvedCount()};
        for (int i=0;i<7;i++) {
            label(names[i],68,232+i*43,22,paper);
            label(std::to_string(numbers[i]),348,232+i*43,23,gold);
        }
    } else {
        title("Achievements");
        const char* names[]={"First victory","Three straight wins","First puzzle  /  Grove","All puzzles  /  Dusk","Clear all challenges","Knight whisperer"};
        bool earned[]={stats.wins>0,stats.longest>=3,solvedCount()>0,solvedCount()==6,
                       player.challenges==3,player.knightSecret};
        for (int i=0;i<6;i++) {
            string text=names[i];
            if (i==5 && !earned[i]) text="Secret  /  Try the horse";
            label(text,68,212+i*52,21,paper);
            label(earned[i] ? "Earned" : "Locked",345,212+i*52,18,earned[i] ? gold : muted);
        }
    }
    knightPanel(pieces,1,false,false);
    if (rowButton("Profile",7)) screen=Profile;
}

void startReview(int index) {
    reviewIndex=index;
    replayIndex=0;
    activeMatch=false;
    grades.clear();
    gradeVersion++;
    loadLine(archive[index],0);
    screen=Review;
}

void archiveView() {
    title("Match history");
    int count=int(archive.size());
    if (!count) label("Finish a match to replay it here.",68,210,24,muted);
    for (int i=0;i<7;i++) {
        int index=count-1-archivePage*7-i;
        if (index<0) break;
        const Match& game=archive[index];
        string text=std::to_string(index+1)+"     "+modes[game.mode]+"     "+game.outcome;
        if (game.outcome!="Draw") text+=" wins";
        text+="      "+std::to_string(game.moves.size())+" plies";
        if (button(text,68,175+55*i,650)) startReview(index);
    }
    if (button("Newer",68,590,180,false,archivePage>0)) archivePage--;
    if (button("Older",262,590,180,false,count>(archivePage+1)*7)) archivePage++;
    if (button("Profile",456,590,180)) screen=Profile;
}

void reviewPage() {
    const Match& game=archive[reviewIndex];
    updateGrades(game.moves);
    int count=int(game.moves.size());
    label("Game review",715,65,29,paper);
    label(game.outcome=="Draw" ? "Draw" : game.outcome+" wins",715,110,20,gold);
    label(TextFormat("Ply %d / %d",replayIndex,count),715,148,20,muted);
    int sum[2]={}, total[2]={};
    for (int index=0;index<int(grades.size());index++) {
        int side=(index+int(!game.initial.whiteToMove))%2;
        sum[side]+=std::max(0,100-grades[index].loss/3);
        total[side]++;
    }
    label("ESTIMATED ACCURACY",715,208,16,muted);
    for (int side=0;side<2;side++) {
        string text=side==0 ? "White   " : "Black   ";
        if (total[side]) text+=std::to_string(sum[side]/total[side])+"%";
        else text+="-";
        label(text,715,235+side*30,20,paper);
    }
    if (int(grades.size())<count) label("Analyzing...",715,302,18,gold);
    if (replayIndex>0 && replayIndex<=int(grades.size())) {
        Grade grade=grades[replayIndex-1];
        label(notation(played.back())+"   "+rating(grade.loss),715,341,22,paper);
        if (grade.loss>0) label("Better: "+notation(grade.best),715,375,19,gold);
    }
    int target=replayIndex;
    if (button("<",715,444,115,false,target>0) || IsKeyPressed(KEY_LEFT)) target--;
    if (button(">",842,444,115,false,target<count) || IsKeyPressed(KEY_RIGHT)) target++;
    if (button("First",715,500,115)) target=0;
    if (button("Last",842,500,115)) target=count;
    if (button("Next error",715,555,242)) {
        for (int index=target;index<int(grades.size());index++)
            if (index>=0 && grades[index].loss>=40) {
                target=index+1;
                break;
            }
    }
    target=std::clamp(target,0,count);
    if (target!=replayIndex) {
        replayIndex=target;
        loadLine(game,target);
    }
    if (button("History",715,615,242,true)) screen=Archive;
}

void optionsPage() {
    title("Game options");
    const char* names[]={"Evaluation bar","Legal moves","Meme sounds"};
    bool* choices[]={&player.bar,&player.dots,&player.memes};
    for (int index=0;index<3;index++) {
        label(names[index],68,200+65*index,23,paper);
        bool& value=*choices[index];
        if (button(value ? "On" : "Off",312,193+65*index,115,value)) value=!value;
    }
    label("Animation",68,395,23,paper);
    if (button(speeds[player.speed],312,388,115)) player.speed=(player.speed+1)%4;
    label("BOARD THEME",520,200,18,gold);
    int unlocked=solvedCount()==6 ? 2 : solvedCount()>0 ? 1 : 0;
    for (int i=0;i<3;i++) {
        string name=themes[i];
        if (i>unlocked) name+="  /  Locked";
        if (button(name,520,239+i*57,290,i==player.theme,i<=unlocked)) player.theme=i;
    }
    label("Solve 1 or 6 puzzles to unlock.",520,417,17,muted);
    if (rowButton("Fullscreen   /   F11",5)) fullscreenRequest=true;
    if (rowButton("Keyboard shortcuts",6)) screen=Shortcuts;
    if (rowButton("Back",7)) {
        savePlayer(player);
        screen=Settings;
    }
}

void shortcuts() {
    title("Keyboard shortcuts");
    const char* keys[]={"Esc","H","F","U","F11","Left / Right","Space / Esc","F8 / F9"};
    const char* actions[]={"Pause, resume or back","Show hint","Flip board","Undo","Toggle fullscreen",
                           "Replay previous or next move","Skip checkmate scene","Preview win or loss from Home"};
    for (int i=0;i<8;i++) {
        label(keys[i],68,190+46*i,21,gold);
        label(actions[i],260,190+46*i,21,paper);
    }
    if (rowButton("Back",7)) screen=Options;
}

void navigation() {
    if (screen==Home) {
        int choice=homePage(pieces,bold,font,hasSave);
        if (ignoreClick) choice=-1;
        if (choice==0) screen=PlayMenu;
        if (choice==1 && hasSave) launch(saved,true);
        if (choice==2) screen=Training;
        if (choice==3) {
            naming=false;
            screen=Profile;
        }
        if (choice==4) {
            previous=Home;
            screen=Settings;
        }
        if (choice==5) screen=Help;
        if (choice==6) quitting=true;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(),{572,211,316,306})) {
            secretClicks++;
            if (secretClicks==5) {
                player.knightSecret=true;
                savePlayer(player);
            }
        }
        if (secretClicks>=5) label("Knight whisperer",720,586,18,gold,true);
        return;
    }
    dialog("Paused");
    if (button("Resume",345,268,310,true)) screen=Game;
    if (button("Restart",345,329,310)) screen=ConfirmRestart;
    if (button("Settings",345,390,310)) {
        previous=Pause;
        screen=Settings;
    }
    if (button(activeMatch ? "Save & home" : "Home",345,451,310)) goHome();
    if (activeMatch && button("Resign",345,512,310)) screen=ConfirmResign;
}

void confirmation() {
    Screen action=screen;
    string text=action==ReplaceSave ? "Replace save?" : action==ConfirmRestart ? "Restart?" : "Resign?";
    dialog(text);
    label(action==ReplaceSave ? "Your unfinished match will be replaced." :
          "This ends the current game.",500,300,21,muted,true);
    if (button("Confirm",345,395,310,true)) {
        if (action==ReplaceSave) launch(pendingMatch);
        else if (action==ConfirmRestart) restart();
        else {
            winner=match.mode==Local ? !history.back().whiteToMove : !humanWhite;
            mateScreen=true;
            finishMatch(winner ? "White" : "Black");
            showResult(true);
        }
    }
    if (button("Cancel",345,456,310)) screen=action==ReplaceSave ? PlayMenu : Pause;
}

void otherPage(Screen current) {
    switch (current) {
        case PlayMenu: playPage(); break;
        case Challenges: case PuzzleList: exercises(); break;
        case Training: trainingPage(); break;
        case Editor: editorPage(); break;
        case Profile: profilePage(); break;
        case Stats: case Awards: recordPage(); break;
        case Archive: archiveView(); break;
        case Review: reviewPage(); break;
        case Options: optionsPage(); break;
        case Shortcuts: shortcuts(); break;
        case ConfirmRestart: case ConfirmResign: case ReplaceSave: confirmation(); break;
        default: break;
    }
}

void back() {
    switch (screen) {
        case Profile:
            naming=false;
            if (player.name.empty()) player.name="Player";
            savePlayer(player);
            goHome();
            break;
        case Game: screen=Pause; dragging=false; saveCurrent(); break;
        case Pause: screen=Game; break;
        case Promotion: promotions.clear(); selectedRow=-1; screen=Game; break;
        case Stats: case Awards: case Archive: screen=Profile; break;
        case Review: screen=Archive; break;
        case Editor: screen=editingSetup ? Setup : Training; break;
        case Challenges: case Setup: case ReplaceSave: screen=PlayMenu; break;
        case PuzzleList: screen=Training; break;
        case Options: savePlayer(player); screen=Settings; break;
        case Shortcuts: screen=Options; break;
        case ConfirmRestart: case ConfirmResign: screen=Pause; break;
        case Cinema: case Settings: case Home: break;
        default: goHome(); break;
    }
}
