//
//  test_main.cpp
//  splashkit
//
//  Created by Andrew Cain on 24/06/2016.
//  Copyright © 2016 Andrew Cain. All rights reserved.
//

#include "input.h"

#include "test_main.h"

#include <iostream>
#include <climits>
#include <functional>
#include <iomanip>
#include <sstream>
#include <utility>
#include <string>
#include <vector>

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

string test_image_prefix(int test_number)
{
    ostringstream prefix;
    prefix << "sktest-" << setfill('0') << setw(2) << test_number << '-';
    return prefix.str();
}

void setup_tests()
{
    add_test("Animations", run_animation_test);
    add_test("Audio", run_audio_tests);
    add_test("Bundles", run_bundle_test);
    add_test("Camera", run_camera_test);

    add_test("Geometry", run_geometry_test);
    add_test("Graphics", run_graphics_test);
    add_test("Input", run_input_test);
    add_test("Logging", run_logging_test);
    add_test("Physics", run_physics_test);
    add_test("Resources", run_resources_tests);
    add_test("Shape drawing", run_shape_drawing_test);
    add_test("Sprite tests", run_sprite_test);
    add_test("Terminal", run_terminal_test);
    add_test("Text", run_text_test);
    add_test("Timers", run_timer_test);
    add_test("Windows", run_windows_tests);
    add_test("Cave Escape", test_cave_escape);
    add_test("Web Server", run_web_server_tests);
    add_test("RESTful Web Service", run_restful_web_service);
    add_test("Network conversions", run_networking_test);
    add_test("UDP Networking Test", run_udp_networking_test);
    add_test("TCP Networking Test", run_tcp_networking_test);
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
    setup_tests();

    int opt = 0;
    do
    {
        cout << "---------------------" << endl;
        cout << " SplashKit Dev Tests " << endl;
        cout << "---------------------" << endl;
        cout << " -1: Quit" << endl;

        for (int i = 0; i < tests.size(); ++i)
        {
            cout << " " << i << ": " << tests[i].first << endl;
        }

        cout << "---------------------" << endl;
        cout << " Select test to run: ";

//        cin.ignore(INT_MAX);
        cin >> opt;
        cin.clear();
        cin.ignore(INT_MAX,'\n');

        if (opt >= 0 && opt < tests.size())
        {
            tests[opt].second(opt);
        }

        reset_quit();
    } while (opt != -1);
    return 0;
}
