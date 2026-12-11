//
//  test_main.h
//  splashkit
//
//  Created by Andrew Cain on 17/08/2016.
//  Copyright © 2016 Andrew Cain. All rights reserved.
//

#ifndef test_main_h
#define test_main_h

#include <iostream>
#include <string>

std::string test_image_prefix(int test_number);
void check_test_environment();
int read_test_option(const char *prompt, int first, int last);

void run_shape_drawing_test(int test_number);
void run_animation_test();
void run_text_test();
void run_audio_tests();
void run_windows_tests();
void run_graphics_test(int test_number);

void run_timer_test();
void run_input_test();
void run_geometry_test();
void run_physics_test();
void run_web_server_tests();
void run_sprite_test();
void run_bundle_test();
void run_camera_test();
void test_cave_escape();
void run_restful_web_service();
void run_networking_test();
void run_udp_networking_test();
void run_tcp_networking_test();
void run_gpio_tests();
void run_gpio_adc_tests();
void run_motor_driver_tests();
void run_servo_driver_tests();
void run_remote_gpio_tests();
void run_gpio_spi_tests();
void run_gpio_spi_led_matrix_tests();
void run_gpio_i2c_led_matrix_tests();
void run_gpio_i2c_quad_14_seg_test();
void run_terminal_test();
void run_logging_test();
void run_ui_test();
void run_genai_test();

#endif /* test_main_h */
