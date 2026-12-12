//
//  audio_test.cpp
//  splashkit
//
//  Created by Andrew Cain on 24/06/2016.
//  Copyright © 2016 Andrew Cain. All rights reserved.
//

#include "audio.h"
#include "music.h"
#include "test_main.h"
#include "utility_functions.h"
#include "web_client.h"

#include "utils.h"

#include <iostream>
using namespace std;
using namespace splashkit_lib;

static void run_offline_audio_test()
{
    const bool audio_was_ready = audio_ready();
    // Restore audio even on early return. Otherwise, the next Animations run
    // can report missing sound files simply because the device is closed.
    const auto restore_audio = finally([audio_was_ready] {
        if (!audio_was_ready || audio_ready())
            return;

        open_audio();
        if (audio_ready())
            cout << "Audio reopened for the next test." << endl;
        else
            cout << "[WARN] Could not reopen audio for the next test." << endl;
    });

    cout << "Playing the bundled audio takes about 45 seconds.\n\n"
         << "Audio device\n";

    cout << "  Initially open: " << audio_was_ready << endl;
    
    cout << "  Closing audio" << endl;
    if (audio_ready())
    {
        close_audio();
    }

    cout << "  Audio open after closing (expected 0): " << audio_ready() << endl;

    delay(500);
    
    cout << "  Opening audio" << endl;
    open_audio();
    if (!audio_ready())
    {
        cout << "Could not open the audio device. Returning to the main menu." << endl;
        return;
    }

    cout << "  Audio open after opening (expected 1): " << audio_ready() << endl;
    
    cout << "\nSound effects\n"
         << "  test.ogg loaded before opening (expected 0): " << has_sound_effect("test") << endl;

    sound_effect s1 = load_sound_effect("test", "test.ogg");
    if (!s1)
    {
        cout << "Could not load the bundled sound effect test.ogg." << endl;
        close_audio();
        return;
    }
    
    cout << "  test.ogg loaded after opening (expected 1): " << has_sound_effect("test") << endl;
    
    play_sound_effect(s1, 1, 1.0f);
    
    delay(2000);
    
    cout << "  Playing named sound effect once at full volume" << endl;
    play_sound_effect(sound_effect_named("test"), 1, 1.0f);
    
    
    delay(2000);
    
    cout << "  Playing sound effect twice" << endl;
    play_sound_effect(sound_effect_named("test"), 2);
    
    delay(5000);
    
    cout << "  Playing sound effect" << endl;
    play_sound_effect(sound_effect_named("test"), 1);
    delay(1000);
    cout << "  Stopping sound effect" << endl;
    stop_sound_effect(s1);
    
    sound_effect s2 = load_sound_effect("dancing","dancingFrog.wav");
    cout << "  Fading out sound effect over 2 seconds" << endl;
    play_sound_effect(s2);
    fade_sound_effect_out(s2, 2000);
    delay(3000);
    cout << "  Fading out all sound effects over 5 seconds" << endl;
    play_sound_effect(s2);
    fade_all_sound_effects_out(5000);
    
    delay(6000);
    
    free_sound_effect(s1);

    load_sound_effect("test2", "error.wav");
    load_sound_effect("test3", "30248__streety__sword7.flac");

    free_all_sound_effects();
    
    music dance = load_music("dance", "dancingFrog.wav");
    if (!dance)
    {
        cout << "Could not load the bundled music file dancingFrog.wav." << endl;
        close_audio();
        return;
    }
    
    cout << "\nMusic\n"
         << "  Playing music" << endl;
    play_music(dance, 1, 1.0f);
    
    delay(5000);
    
    cout << "  Pausing music" << endl;
    pause_music();
    
    delay(2000);
    
    cout << "  Resuming music" << endl;
    resume_music();
    
    delay(5000);
    
    cout << "  Stopping music" << endl;
    stop_music();
    
    delay(2000);
    cout << "  Fading in music over 2 seconds" << endl;
    fade_music_in("dance", 2000);
    delay(5000);
    cout << "  Fading out music over 5 seconds" << endl;
    fade_music_out(5000);
    delay(5000);
    free_music(dance);

    cout << "\nClosing audio" << endl;
    close_audio();

    cout << "Audio open after closing (expected 0): " << audio_ready() << endl;

    cout << "Offline audio test finished." << endl;
}

static void run_audio_download_test()
{
    const bool audio_was_ready = audio_ready();
    if (!audio_was_ready)
    {
        open_audio();
        if (!audio_ready())
        {
            cout << "Could not open the audio device. Returning to the main menu." << endl;
            return;
        }
    }

    // Use the bundled fixtures from one published commit so the test inputs are stable.
    const string base_url = "https://raw.githubusercontent.com/thoth-tech/splashkit-core/"
                            "3344fc3d50a4d7f05bf19cc61594b59e5b70ca84/coresdk/src/test/Resources/sounds/";

    cout << "Downloading the sound effect test.ogg from GitHub..." << endl;
    const auto effect = download_sound_effect("sktest_downloaded_effect", base_url + "test.ogg", 443);
    if (effect)
    {
        cout << "Downloaded and loaded test.ogg. Playing the sound effect twice." << endl;
        play_sound_effect(effect, 2, 0.8);
        delay(5000);
        free_sound_effect(effect);
    }
    else
    {
        cout << "Could not download and load test.ogg." << endl;
    }

    cout << "Downloading the music file 280.mp3 from GitHub..." << endl;
    const auto track = download_music("sktest_downloaded_music", base_url + "280.mp3", 443);
    if (track)
    {
        cout << "Downloaded and loaded 280.mp3. Playing five seconds of music." << endl;
        play_music(track);
        delay(5000);
        stop_music();
        free_music(track);
    }
    else
    {
        cout << "Could not download and load 280.mp3." << endl;
    }

    if (!audio_was_ready)
    {
        close_audio();
    }
}

void run_audio_tests()
{
    cout << "  -1: Back to the main menu\n"
         << "  0: Offline playback with bundled audio\n"
         << "  1: Download and play audio from GitHub (requires internet)\n";

    const int option = read_test_option("Select an audio test: ", 0, 1);
    if (option == 0)
        run_offline_audio_test();
    else if (option == 1)
        run_audio_download_test();
}
