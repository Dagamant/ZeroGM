/*
 * SPDX-License-Identifier: MIT
 *
 * Platform sound player for services::Sound, built on miniaudio (the audio
 * backend the CardputerZero docs recommend). It finds ALSA, PulseAudio or
 * PipeWire at runtime. Returns an empty player when no audio output exists.
 */

#pragma once

#include "sound.h"

namespace app {

services::Sound::Player make_sound_player();

} // namespace app
