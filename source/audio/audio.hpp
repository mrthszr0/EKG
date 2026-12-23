#pragma once

namespace ekg3ds {
namespace audio {

void init();
void exit();

void play_tick(bool enabled);      // Soft navigation click
void play_confirm(bool enabled);   // Quiz correct / confirmation chime
void play_error(bool enabled);     // Quiz wrong low buzz
void play_qrs_beep(bool enabled);  // Authentic 55ms 880Hz ICU pulse monitor tone

} // namespace audio
} // namespace ekg3ds
