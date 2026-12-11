//
//  test_windows.cpp
//  splashkit
//
//  Created by Andrew Cain on 15/07/2016.
//  Copyright © 2016 Andrew Cain. All rights reserved.
//

#include "window_manager.h"
#include "input.h"
#include "images.h"
#include "graphics.h"
#include "utils.h"
#include "text.h"

#include <iostream>
using namespace std;
using namespace splashkit_lib;

void run_windows_tests()
{
    const auto win = open_window("Hello World", 800, 600);
    const auto label_font = load_font("sktest_window_font", "hara.ttf");
    if (label_font)
    {
        display_dialog("Tests", "About to run window tests...", label_font, 14);
    }

    const string light_name = "sktest_window_light";
    const auto light = load_bitmap(light_name, "on_med.png");
    const auto photo = load_bitmap("sktest_window_photo", "cottage_door_and_window_199195.jpg");
    if (light)
    {
        window_set_icon(win, light);
    }

    const auto draw_to_window = option_draw_to(win);
    cout << "[EXPECTED] SDK warning when drawing the deliberately missing bitmap 'fred'." << endl;
    draw_bitmap("fred", 75, 100, draw_to_window);
    cout << "Close the Hello World window to return to the main menu." << endl;

    process_events();
    while (!window_close_requested(win))
    {
        clear_window(win, COLOR_WHITE);
        draw_circle_on_window(win, COLOR_RED, 10, 10, 10);
        fill_circle_on_window(win, COLOR_GREEN, 50, 10, 10);

        // The loaders report missing assets once, before the draw loop.
        if (photo)
        {
            draw_bitmap_on_window(win, photo, 280, 245);
        }
        if (light)
        {
            draw_bitmap_on_window(win, light, 10, 100);
            draw_bitmap(light_name, 75, 100, draw_to_window);
        }
        if (label_font)
        {
            draw_text_on_window(win, "Hello World", COLOR_BLUE, label_font, 64, 200, 100);
        }

        refresh_window(win, 60);
        process_events();
    }

    if (photo) free_bitmap(photo);
    if (light) free_bitmap(light);
    if (label_font) free_font(label_font);
    close_window(win);

    delay(500);
}
