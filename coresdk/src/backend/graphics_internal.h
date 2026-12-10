#pragma once

#include "graphics.h"

namespace splashkit_lib::detail
{
    // When supplied, saved_path is empty on failure and holds the PNG path on success.
    void take_screenshot(window wind, const string &basename, string *saved_path);
    void save_bitmap(bitmap bmp, const string &basename, string *saved_path);
}
