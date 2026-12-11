#include "networking.h"

#include <iomanip>
#include <initializer_list>
#include <iostream>

using namespace splashkit_lib;

void run_networking_test()
{
    constexpr auto loopback_ip = "127.0.0.1";
    constexpr auto mac = "01:23:45:67:89:AB";
    constexpr auto short_mac = "01:23:45:67:89";
    constexpr auto unprefixed_hex = "0123456789AB";

    const auto ip_hex = ipv4_to_hex(loopback_ip);
    const auto mac_hex = mac_to_hex(mac);

    std::cout << "Valid conversions\n"
              << "  IPv4 " << loopback_ip << " is " << ipv4_to_dec(loopback_ip) << " in decimal and "
              << ip_hex << " in hex. The hex value converts back to " << hex_str_to_ipv4(ip_hex) << ".\n"
              << "  MAC " << mac << " converts to " << mac_hex << " and back to " << hex_to_mac(mac_hex) << ".\n";

    std::cout << "\nInvalid conversions\n"
              << "[EXPECTED] SDK error when converting " << short_mac << " to hex (only five bytes).\n" << std::flush;
    const auto invalid_mac_result = mac_to_hex(short_mac);
    std::cout << "Returned " << std::quoted(invalid_mac_result) << " (expected an empty string).\n\n"
              << "[EXPECTED] SDK error when converting " << unprefixed_hex
              << " to a MAC address (missing the 0x prefix).\n" << std::flush;
    const auto invalid_hex_result = hex_to_mac(unprefixed_hex);
    std::cout << "Returned " << std::quoted(invalid_hex_result) << " (expected an empty string).\n";

    std::cout << "\nMAC address validation\n"
              << "  A valid MAC address has six pairs of hexadecimal digits separated by colons.\n";
    for (const auto *address : {mac, short_mac, "01:23:45:67:89:GG", "01-23-45-67-89-AB"})
    {
        std::cout << "  " << address << " is " << (is_valid_mac(address) ? "valid" : "invalid") << ".\n";
    }

    std::cout << "\nRun skunit_tests \"[network-conversions]\" for automated pass/fail checks.\n";
}
