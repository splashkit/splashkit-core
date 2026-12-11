#pragma once

#include "animations.h"

namespace splashkit_lib::detail
{
    animation_script load_animation_script(const string &name, const string &filename, bool load_sounds);
}
