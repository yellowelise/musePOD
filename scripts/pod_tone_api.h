#pragma once
#include <stdbool.h>

enum { POD_NATURAL, POD_WARM, POD_DEEP, POD_CLEAR, POD_HIGH, POD_TONES };
int pod_tone_get(void);
bool pod_tone_save(int profile);
bool pod_tone_preview(int profile);
void pod_tone_cancel(void);
int pod_tone_preview_status(void);
void pod_game_note(int note);
