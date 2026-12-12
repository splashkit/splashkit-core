//
//  test_main.cpp
//  splashkit
//
//  Created by Andrew Cain on 24/06/2016.
//  Copyright © 2016 Andrew Cain. All rights reserved.
//

#include "input.h"

#include "test_main.h"

#include <cstdio>
#include <iostream>
#include <functional>
#include <iomanip>
#include <sstream>
#include <utility>
#include <string>
#include <vector>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#ifdef __linux__
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

using namespace std;
using namespace splashkit_lib;

vector<pair<string, function<void(int)>>> tests;

void add_test(const string &name, const function<void(int)> &f)
{
    tests.push_back({name, f});
}

void add_test(const string &name, const function<void()> &f)
{
    add_test(name, [f](int) { f(); });
}

static bool has_interactive_terminal()
{
#ifdef _WIN32
    const int input = _fileno(stdin);
    const int output = _fileno(stdout);
    return input >= 0 && output >= 0 && _isatty(input) && _isatty(output);
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

// Keep the results of selected console tests visible in an interactive
// terminal until the user presses Enter to return to the main menu.
static void add_test_with_result_pause(const string &name, const function<void()> &test)
{
    add_test(name, [test] {
        test();
        if (!has_interactive_terminal())
            return;

        string line;
        do
        {
            cout << "Press Enter to return to the main menu." << endl;
        } while (getline(cin, line) && !line.empty());
    });
}

string test_image_prefix(int test_number)
{
    ostringstream prefix;
    prefix << "sktest-" << setfill('0') << setw(2) << test_number << '-';
    return prefix.str();
}

int read_test_option(const char *prompt, int first, int last)
{
    while (true)
    {
        cout << prompt << flush;
        string line;
        if (!getline(cin, line))
            return -1;

        istringstream input(line);
        int option;
        char extra;
        if (input >> option && !(input >> extra) && (option == -1 || (option >= first && option <= last)))
            return option;

        cout << "Choose one of the listed options.\n";
    }
}

void setup_tests()
{
    add_test("Animations", run_animation_test);
    add_test("Audio", run_audio_tests);
    add_test_with_result_pause("Bundles", run_bundle_test);
    add_test("Camera", run_camera_test);

    add_test("Geometry", run_geometry_test);
    add_test("Graphics", run_graphics_test);
    add_test("Input", run_input_test);
    add_test_with_result_pause("Logging", run_logging_test);
    add_test("Physics", run_physics_test);
    add_test("Shape drawing", run_shape_drawing_test);
    add_test("Sprite tests", run_sprite_test);
    add_test_with_result_pause("Terminal", run_terminal_test);
    add_test("Text", run_text_test);
    add_test("Timers", run_timer_test);
    add_test("Windows", run_windows_tests);
    add_test("Cave Escape", test_cave_escape);
    add_test("Web Server", run_web_server_tests);
    add_test("RESTful Web Service", run_restful_web_service);
    add_test_with_result_pause("Network conversions", run_networking_test);
    add_test_with_result_pause("UDP Networking Test", run_udp_networking_test);
    add_test_with_result_pause("TCP Networking Test", run_tcp_networking_test);
    add_test("UI Tests", run_ui_test);
    add_test("GPIO - Basic Tests", run_gpio_tests);
    add_test("GPIO - Remote GPIO Tests", run_remote_gpio_tests);
    add_test("GPIO - ADC Tests", run_gpio_adc_tests);
    add_test("GPIO - Motor Driver Tests", run_motor_driver_tests);
    add_test("GPIO - Servo Driver Tests", run_servo_driver_tests);
    add_test("GPIO - SPI Basic Tests", run_gpio_spi_tests);
    add_test("GPIO - SPI MAX7219 LED matrix Tests", run_gpio_spi_led_matrix_tests);
    add_test("GPIO - I2C HT16K33 LED matrix Tests", run_gpio_i2c_led_matrix_tests);
    add_test("GPIO - I2C HT16K33 LED 14 Segment Tests", run_gpio_i2c_quad_14_seg_test);
    add_test("Gen AI", run_genai_test);
}

int main(int argv, char **args)
{
    check_test_environment();
    setup_tests();

    while (true)
    {
        cout << "SplashKit Dev Tests\n"
             << "  -1: Quit\n";

        for (size_t i = 0; i < tests.size(); ++i)
        {
            cout << "  " << i << ": " << tests[i].first << '\n';
        }

        const int option = read_test_option("Select a test: ", 0, static_cast<int>(tests.size()) - 1);
        if (option == -1)
            return 0;

        cout << '\n' << tests[option].first << "\n";
        tests[option].second(option);
        reset_quit();
        cout << '\n';
    }
}
