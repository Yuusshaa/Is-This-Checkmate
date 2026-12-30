#pragma once
#include "position.h"
enum Clip { StepSound, Capture, Castle, Promote, Check, Rook, Win, Mate, Slash, Boom, Loss, ClipCount };
void openAudio();
void updateAudio(int music, int effects, bool muted);
void moveAudio(Position before, Move move, Position after);
void silence();
void cue(Clip clip);
void closeAudio();


void memeAudio(bool enabled);
