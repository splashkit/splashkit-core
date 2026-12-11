//
//  test_resources.cpp
//  splashkit
//
//  Created by Andrew Cain on 13/07/2016.
//  Copyright © 2016 Andrew Cain. All rights reserved.
//

#include "resources.h"
#include "test_main.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

using namespace splashkit_lib;

namespace
{
    namespace fs = std::filesystem;

    bool check_resource_directory()
    {
        const auto path = path_to_resources();
        if (path.empty())
        {
            std::cout << "[WARN] SplashKit could not resolve a resource directory.\n";
            return false;
        }
        std::cout << "[PASS] Resource directory resolved to " << path << '\n';

        std::error_code error;
        if (!fs::is_directory(path, error))
        {
            std::cout << "[WARN] Could not verify resource directory " << path
                      << " (" << (error ? error.message() : "expected a directory") << ")\n";
            return false;
        }
        std::cout << "[PASS] Resource directory exists\n";

        static_cast<void>(fs::directory_iterator(path, error));
        if (error)
        {
            std::cout << "[WARN] Could not read resource directory " << path << " (" << error.message() << ")\n";
            return false;
        }
        std::cout << "[PASS] Resource directory is accessible\n";
        return true;
    }

    bool check_resource(resource_kind kind, const char *label, const char *filename)
    {
        const auto path = path_to_resource(filename, kind);
        std::error_code error;
        if (!fs::is_regular_file(path, error) || !std::ifstream(fs::path(path), std::ios::binary))
        {
            std::cout << "[WARN] " << label << " fixture missing or unreadable at " << path << '\n';
            return false;
        }

        std::cout << "[PASS] " << label << " fixture readable (" << filename << ")\n";
        return true;
    }
}

void check_test_environment()
{
    std::cout << "Checking resource environment...\n\n";

    if (check_resource_directory())
    {
        const bool bitmap_ok = check_resource(IMAGE_RESOURCE, "Bitmap", "frog.png");
        const bool audio_ok = check_resource(SOUND_RESOURCE, "Audio", "test.ogg");
        const bool animation_ok = check_resource(ANIMATION_RESOURCE, "Animation", "kermit.txt");
        const bool font_ok = check_resource(FONT_RESOURCE, "Font", "hara.ttf");
        if (bitmap_ok && audio_ok && animation_ok && font_ok)
        {
            std::cout << "\nResource environment verification passed.\n\n";
            return;
        }
    }

    std::cout << "\nResource environment verification reported warnings. Continuing to the menu.\n\n";
}
