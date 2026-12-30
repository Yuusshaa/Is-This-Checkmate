// Gameplay state shared by the existing board, training and replay screens.
Player player;
Match match, pendingMatch, saved;
vector<Match> archive;
bool hasSave=false, activeMatch=false, fullscreenRequest=false;
bool winner=false, mateScreen=false, resigned=false, timeout=false;
bool previewing=false, dragging=false, showArrow=false;
bool exerciseDone=false, naming=false;
int dragX=0, dragY=0, archivePage=0, replayIndex=0, reviewIndex=0;
int lessonIndex=0, secretClicks=0;
double victoryStart=0, tickAt=0;
string message;
Position edited=startPosition();
char brush='P';
Move arrow={};
std::future<Move> hintJob;
int hintRevision=-1;
const char* modes[]={"Computer","Local","Analysis","Challenge","Puzzle","Lesson"};
const char* tasks[]={"Mate in one","Mate in two","Mate in three","Fork king & queen","Skewer the queen","Pin the knight"};
const char* themes[]={"Walnut","Grove","Dusk"};
const char* speeds[]={"Slow","Normal","Fast","Instant"};

bool solo() {
    return match.mode==Computer || match.mode==Challenge;
}

bool training() {
    return match.mode==Puzzle || match.mode==Lesson;
}

bool myTurn() {
    return !solo() || history.back().whiteToMove==humanWhite;
}

void saveCurrent() {
    if (!activeMatch || !ending.empty()) return;
    match.moves=played;
    match.humanWhite=humanWhite;
    match.depth=depth;
    match.flipped=flipped;
    saved=match;
    hasSave=true;
    saveMatch(saved,false);
}

void finishMatch(string outcome) {
    if (!activeMatch || previewing) return;
    activeMatch=false;
    hasSave=false;
    match.moves=played;
    match.outcome=outcome;
    match.depth=depth;
    archive.push_back(match);
    saveMatch(match,true);
    clearSave();
    bool won=outcome==(humanWhite ? "White" : "Black");
    if (match.mode==Challenge && won) {
        player.challenges=std::max(player.challenges,match.level+1);
        savePlayer(player);
    }
}

struct Records {
    int wins=0, losses=0, draws=0, streak=0, longest=0, quickest=0;
};

Records records() {
    Records stats;
    for (const Match& game : archive) {
        if (game.mode==Local) continue;
        if (game.outcome==(game.humanWhite ? "White" : "Black")) {
            stats.wins++;
            stats.streak++;
            stats.longest=std::max(stats.longest,stats.streak);
            int count=int(game.moves.size());
            if (count && (!stats.quickest || count<stats.quickest)) stats.quickest=count;
        } else {
            stats.streak=0;
            if (game.outcome=="Draw") stats.draws++;
            else stats.losses++;
        }
    }
    return stats;
}

int solvedCount() {
    int count=0;
    for (bool solved : player.solved) if (solved) count++;
    return count;
}

void refresh();
void play(Move move);
void undo();
void restart();
void showResult(bool resignation);
void saveSettings();
void startReview(int index);
string notation(Move move);
void drawPiece(char piece,float x,float y,float size,float opacity=1);

// A single background job fills the next missing grade. Undo invalidates its line.
vector<Grade> grades;
std::future<Grade> grading;
int gradeVersion=0, jobVersion=-1;

void updateGrades(const vector<Move>& line) {
    if (grading.valid()) {
        if (grading.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready) return;
        Grade grade=grading.get();
        if (jobVersion==gradeVersion) grades.push_back(grade);
    }
    int index=int(grades.size());
    if (index>=int(line.size())) return;
    Position pos=match.initial;
    if (index<int(history.size())) pos=history[index];
    else for (int step=0;step<index;step++) pos=makeMove(pos,line[step]);
    jobVersion=gradeVersion;
    grading=std::async(std::launch::async,assess,pos,line[index]);
}

void loadLine(const Match& source, int count) {
    match=source;
    depth=match.depth;
    humanWhite=match.humanWhite;
    flipped=match.flipped;
    history={match.initial};
    played.clear();
    for (int index=0;index<count;index++) {
        Move move=match.moves[index];
        played.push_back(move);
        history.push_back(makeMove(history.back(),move));
    }
    refresh();
    tickAt=GetTime();
}

void launch(Match game, bool resume=false) {
    silence();
    previewing=false;
    timeout=false;
    exerciseDone=false;
    message.clear();
    grades.clear();
    gradeVersion++;
    activeMatch=game.mode==Computer || game.mode==Local || game.mode==Challenge;
    if (!resume) {
        game.moves.clear();
        game.times.clear();
        game.outcome.clear();
        game.flipped=!game.humanWhite && game.mode!=Local;
        game.remaining={game.minutes*60.0,game.minutes*60.0};
    }
    loadLine(game,int(game.moves.size()));
    screen=Game;
    saveCurrent();
}

void requestGame(Match game) {
    pendingMatch=game;
    if (hasSave && (game.mode==Computer || game.mode==Local || game.mode==Challenge))
        screen=ReplaceSave;
    else launch(game);
}

void goHome() {
    saveCurrent();
    activeMatch=false;
    revision++;
    silence();
    message.clear();
    screen=Home;
}

void endByClock() {
    timeout=true;
    winner=!history.back().whiteToMove;
    mateScreen=true;
    finishMatch(winner ? "White" : "Black");
    showResult(false);
}

void clockStep() {
    double now=GetTime();
    if (activeMatch && ending.empty() && match.minutes && (screen==Game || screen==Promotion)) {
        double& left=history.back().whiteToMove ? match.remaining.white : match.remaining.black;
        left=std::max(0.0,left-(now-tickAt));
        if (left<=0) endByClock();
    }
    tickAt=now;
}

string clockText(double seconds) {
    int value=int(std::ceil(seconds));
    return TextFormat("%02d:%02d",value/60,value%60);
}

Move lessonTarget(int index) {
    const Move examples[]={{6,4,4,4},{7,6,5,5},{7,5,4,2},{7,4,7,6}};
    return examples[index];
}

void lesson(int index) {
    lessonIndex=index;
    Match demo;
    demo.mode=Lesson;
    if (index>=2) {
        demo.initial.board[6][4]='.';
        demo.initial.board[4][4]='P';
    }
    if (index==3) {
        demo.initial.board[7][5]='.';
        demo.initial.board[7][6]='.';
    }
    launch(demo);
}

void puzzle(int level) {
    Match problem;
    problem.mode=Puzzle;
    problem.level=level;
    problem.initial=exercise(level);
    launch(problem);
}

Move exerciseHint(Position pos,int level,int steps) {
    if (level==3) return {4,4,2,5};
    if (level==4) return {7,0,7,4};
    if (level==5) return {7,5,3,1};
    return solution(pos,level+1-steps/2);
}

void requestHint() {
    if (hintJob.valid() || !myTurn() || !ending.empty() || exerciseDone) return;
    hintRevision=revision;
    if (match.mode==Lesson) {
        arrow=lessonTarget(lessonIndex);
        showArrow=true;
        return;
    }
    if (match.mode==Puzzle)
        hintJob=std::async(std::launch::async,exerciseHint,history.back(),match.level,int(played.size()));
    else hintJob=std::async(std::launch::async,bestMove,history.back(),2);
}

void pollHint() {
    if (!hintJob.valid() || hintJob.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready) return;
    Move hint=hintJob.get();
    if (revision==hintRevision && hint.fromRow>=0) {
        arrow=hint;
        showArrow=true;
    }
}

void solveStep(Move move) {
    if (exerciseDone) return;
    bool correct=false;
    Position next=makeMove(history.back(),move);
    vector<Move> replies=legalMoves(next);
    Move defence={-1,-1,-1,-1};
    bool done=true;
    if (match.mode==Lesson) correct=sameMove(move,lessonTarget(lessonIndex));
    else if (match.level>=3) correct=sameMove(move,exerciseHint(history.back(),match.level,0));
    else if (replies.empty()) correct=inCheck(next,false);
    else {
        // Accept alternate solutions only if every defence still permits mate.
        int left=match.level-int(played.size())/2;
        correct=left>0;
        done=false;
        for (Move reply : replies) {
            if (!correct) break;
            Position response=makeMove(next,reply);
            if (solution(response,left).fromRow<0) correct=false;
            else if (defence.fromRow<0 || (left>1 && solution(response,left-1).fromRow<0))
                defence=reply;
        }
    }
    if (!correct) {
        message="Try another move";
        selectedRow=-1;
        dragging=false;
        return;
    }
    play(move);
    if (!done) {
        play(defence);
        message="Keep going";
        return;
    }
    exerciseDone=true;
    message="Solved!";
    if (match.mode==Puzzle) {
        player.solved[match.level]=true;
        savePlayer(player);
    }
}

void submit(Move move) {
    if (training()) solveStep(move);
    else play(move);
}
