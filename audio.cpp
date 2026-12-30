#include "audio.h"
#include "engine.h"
#include "raylib.h"
#include <cstdlib>

static Sound clips[ClipCount];
static bool memes = true;

void memeAudio(bool enabled) {
    memes=enabled;
}

static double rookEnd = 0;

// Find the first audible frame without modifying the original MP3.
static Sound tap(const char* path) {
    Wave wave = LoadWave(path);
    if (!IsWaveValid(wave)) return {};
    float* samples = LoadWaveSamples(wave);
    if (samples) {
        unsigned frame = 0;
        while (frame<wave.frameCount && std::abs(samples[frame*wave.channels])<0.012f)
            frame++;
        UnloadWaveSamples(samples);
        int margin = wave.sampleRate/100;
        if (frame<wave.frameCount && int(frame)>margin)
            WaveCrop(&wave,int(frame)-margin,wave.frameCount);
    }
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

void openAudio() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    const char* names[] = {"move.mp3","capture.mp3","move.mp3","promote.wav",
        "check.mp3","rook.mp3","win.mp3","checkmate.mp3","slash.wav","boom.wav","lose.mp3"};
    for (int index = 0; index < ClipCount; index++) {
        const char* path = TextFormat("assets/sounds/%s",names[index]);
        if (!FileExists(path)) continue;
        if (index<=Castle) clips[index] = tap(path);
        else clips[index] = LoadSound(path);
    }
}

void cue(Clip clip) {
    if (!memes && (clip==Rook || clip==Check)) clip=StepSound;
    if (!memes && (clip==Win || clip==Loss)) return;
    if (!IsSoundValid(clips[clip])) return;
    // A new move ends the long laugh, keeping the next cue clear.
    if (clip<=Rook && IsSoundValid(clips[Check])) StopSound(clips[Check]);
    PlaySound(clips[clip]);
    if (clip == Rook) rookEnd = GetTime()+3;
}

void updateAudio(int music, int effects, bool muted) {
    if (!IsAudioDeviceReady()) return;
    SetMasterVolume(muted ? 0 : 1);
    for (int index = 0; index < ClipCount; index++) {
        int level = index == Win || index == Mate || index == Loss ? music : effects;
        if (IsSoundValid(clips[index])) SetSoundVolume(clips[index],level/100.0f);
    }
    if (rookEnd && GetTime() >= rookEnd) {
        StopSound(clips[Rook]);
        rookEnd = 0;
    }
}

void silence() {
    for (Sound sound : clips)
        if (IsSoundValid(sound)) StopSound(sound);
    rookEnd = 0;
}

void closeAudio() {
    if (!IsAudioDeviceReady()) return;
    for (Sound sound : clips)
        if (IsSoundValid(sound)) UnloadSound(sound);
    CloseAudioDevice();
}

void moveAudio(Position before, Move move, Position after) {
    char type = pieceType(before.board[move.fromRow][move.fromCol]);
    if (memes && IsSoundValid(clips[Rook]) && rookOffer(before,move,after)) cue(Rook);
    else if (inCheck(after,after.whiteToMove)) cue(Check);
    else if (move.promotion && IsSoundValid(clips[Promote])) cue(Promote);
    else if (type == 'k' && std::abs(move.toCol-move.fromCol)==2) cue(Castle);
    else if (before.board[move.toRow][move.toCol] != '.' ||
             (type == 'p' && move.fromCol != move.toCol)) cue(Capture);
    else cue(StepSound);
}
