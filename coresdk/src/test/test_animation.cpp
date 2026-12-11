//
//  test_animation.cpp
//  splashkit
//
//  Created by Andrew Cain on 12/08/2016.
//  Copyright © 2016 Andrew Cain. All rights reserved.
//

#include "animations_internal.h"
#include "images.h"
#include "graphics.h"
#include "window_manager.h"
#include "utils.h"
#include "audio.h"
#include "input.h"

#include <vector>
#include <iostream>
using namespace std;
using namespace splashkit_lib;

void run_animation_test()
{
    vector<string> sequence = { "Walkfront", "WalkLeft", "WalkRight", "WALKBACK", "dance" };
    
    cout << "Animation script already loaded (expected 0): " << has_animation_script("kermit") << '\n';

    const bool with_sound = audio_ready();
    if (!with_sound)
        cout << "[WARN] Audio unavailable. Animations will run without sound." << endl;

    animation_script kermit = detail::load_animation_script("kermit", "kermit.txt", with_sound);
    
    cout << "Animation script loaded after opening (expected 1): " << has_animation_script("kermit") << endl;
    
    animation anim = create_animation(kermit, "MoonWalkBack");
    
    open_window("Test Animation", 600, 600);
    
    bitmap frog = load_bitmap("frog", "frog.png");
    bitmap_set_cell_details(frog, 73, 105, 4, 4, 16);
    
    auto it = sequence.begin();
    
    while( not quit_requested() )
    {
        process_events();
        
        clear_screen(COLOR_WHITE);
        
        draw_bitmap(frog, 100, 100, option_with_animation(anim));
        
        update_animation(anim);
        
        if ( animation_ended(anim) )
        {
            if ( it == sequence.end() ) break;
            
            assign_animation(anim, kermit, *it);
            
            it++;
        }
        
        refresh_screen(60);
        
        if (quit_requested() ) break;
    }
    
    free_animation_script(kermit);
    free_bitmap(frog);
    close_window(window_named("Test Animation"));
}
