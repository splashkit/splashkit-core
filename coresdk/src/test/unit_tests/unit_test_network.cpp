#include "networking.h"

#include "backend_types.h"
#include "logging_handling.h"
#include "utility_functions.h"

// Include Catch2 after Easylogging++ so Catch2's INFO macro stays defined.
#include "catch.hpp"

#include <chrono>
#include <array>
#include <memory>
#include <thread>

#ifdef __linux__
#include <SDL2/SDL_net.h>
#else
#include <SDL_net.h>
#endif

using namespace splashkit_lib;

namespace
{
    using namespace std::chrono_literals;

    constexpr auto network_timeout = 2s;

    using server_handle = std::unique_ptr<sk_server_data, bool (*)(server_socket)>;
    using connection_handle = std::unique_ptr<sk_connection_data, bool (*)(connection)>;

    template <typename Predicate>
    bool wait_for_network(Predicate ready)
    {
        const auto deadline = std::chrono::steady_clock::now() + network_timeout;
        do
        {
            if (ready())
            {
                return true;
            }

            std::this_thread::sleep_for(1ms);
        } while (std::chrono::steady_clock::now() < deadline);

        return false;
    }

    template <typename Endpoint>
    bool wait_for_message(Endpoint endpoint)
    {
        return wait_for_network([endpoint] {
            check_network_activity();
            return has_messages(endpoint);
        });
    }
}

TEST_CASE("can create a server", "[networking]")
{
    constexpr unsigned short int PORT = 3000;

    SECTION("can create a UDP server")
    {
        const string SERVER_NAME = "test_server";

        server_socket server = create_server(SERVER_NAME, PORT, UDP);
        REQUIRE(server != nullptr);
        REQUIRE(has_server(SERVER_NAME));

        SECTION("can close a server")
        {
            REQUIRE(close_server(server));
        }
    }
    SECTION("can create a TCP server")
    {
        const string SERVER_NAME = "test_server_2";

        server_socket server = create_server(SERVER_NAME, PORT, TCP);
        REQUIRE(server != nullptr);
        REQUIRE(has_server(SERVER_NAME));
        SECTION("can close a server")
        {
            REQUIRE(close_server(server));
        }
    }
    SECTION("can check for non-existent server")
    {
        REQUIRE_FALSE(has_server("non_existent_server"));
    }
}
TEST_CASE("can communicate with server", "[networking]")
{
    close_all_servers();
    close_all_connections();

    constexpr unsigned short int PORT = 3001;
    const string TEST_IP = "localhost";

    SECTION("can communicate with a TCP server")
    {
        const string SERVER_NAME = "test_server_3";
        const string CONNECTION_NAME = "test_connection";
        const string LOOPBACK = "127.0.0.1";
        const server_handle server(create_server(SERVER_NAME, PORT, TCP), close_server);
        REQUIRE(server);
        REQUIRE(has_server(SERVER_NAME));
        REQUIRE_FALSE(has_connection(CONNECTION_NAME));
        REQUIRE(connection_count(server.get()) == 0);
        REQUIRE(new_connection_count(server.get()) == 0);
        REQUIRE_FALSE(server_has_new_connection(server.get()));
        REQUIRE_FALSE(server_has_new_connection(SERVER_NAME));
        REQUIRE_FALSE(has_new_connections());

        connection_handle peer(nullptr, close_connection);
        connection_handle client(open_connection(CONNECTION_NAME, LOOPBACK, PORT, TCP), close_connection);
        REQUIRE(client);
        REQUIRE(has_connection(CONNECTION_NAME));
        REQUIRE(is_connection_open(client.get()));

        {
            INFO("Waiting up to " << network_timeout.count() << " seconds for the TCP server to accept the client");
            REQUIRE(wait_for_network([&server] { return accept_new_connection(server.get()); }));
        }
        peer.reset(last_connection(server.get()));
        REQUIRE(peer);
        REQUIRE(is_connection_open(peer.get()));
        REQUIRE(connection_count(server.get()) == 1);
        REQUIRE(new_connection_count(server.get()) == 1);
        REQUIRE(fetch_new_connection(server.get()) == peer.get());
        REQUIRE_FALSE(server_has_new_connection(server.get()));

        SECTION("preserves message framing")
        {
            // Queue the messages before polling the receiver. The large payload spans multiple SDK reads.
            const std::array<string, 3> payloads = {"first message", string(876, 'A'), "last message"};
            for (const auto &payload : payloads)
            {
                REQUIRE(send_message_to(payload, client.get()));
            }

            for (std::size_t index = 0; index < payloads.size(); ++index)
            {
                INFO("Waiting up to " << network_timeout.count() << " seconds for TCP message " << index + 1);
                REQUIRE(wait_for_message(peer.get()));
                REQUIRE(read_message_data(peer.get()) == payloads[index]);
            }
            REQUIRE_FALSE(has_messages(peer.get()));
        }

        SECTION("detects a client disconnect when sending from the server")
        {
            client.reset();
            REQUIRE_FALSE(has_connection(CONNECTION_NAME));

            // TCP may briefly accept writes while the remote close propagates.
            INFO("Waiting up to " << network_timeout.count() << " seconds for a server send to fail");
            REQUIRE(wait_for_network([&peer] {
                return !send_message_to("Send after the client disconnects", peer.get());
            }));
            CHECK_FALSE(is_connection_open(peer.get()));
        }

        SECTION("accepts a replacement client without restarting the server")
        {
            client.reset();
            peer.reset();
            REQUIRE_FALSE(has_connection(CONNECTION_NAME));
            REQUIRE(connection_count(server.get()) == 0);

            client.reset(open_connection(CONNECTION_NAME, LOOPBACK, PORT, TCP));
            REQUIRE(client);
            {
                INFO("Waiting up to " << network_timeout.count() << " seconds for the server to accept the replacement client");
                REQUIRE(wait_for_network([&server] { return accept_new_connection(server.get()); }));
            }
            peer.reset(fetch_new_connection(server.get()));
            REQUIRE(peer);
            CHECK(connection_count(server.get()) == 1);

            const string request = "Hello from the replacement client";
            REQUIRE(send_message_to(request, client.get()));
            REQUIRE(wait_for_message(peer.get()));
            CHECK(read_message_data(peer.get()) == request);

            const string reply = "Hello from the same server";
            REQUIRE(send_message_to(reply, peer.get()));
            REQUIRE(wait_for_message(client.get()));
            CHECK(read_message_data(client.get()) == reply);
        }
    }
    SECTION("can communicate with a UDP server")
    {
        const string SERVER_NAME = "test_server_4";
        const string CONNECTION_NAME = "test_connection_2";

        server_socket server;
        SECTION("can create server with no connections")
        {
            server = create_server(SERVER_NAME, PORT, UDP);

            REQUIRE(server != nullptr);
            REQUIRE(has_server(SERVER_NAME));

            REQUIRE_FALSE(has_connection(CONNECTION_NAME));
            REQUIRE(connection_count(server) == 0);
            REQUIRE(new_connection_count(server) == 0);
            REQUIRE_FALSE(server_has_new_connection(server));
            REQUIRE_FALSE(server_has_new_connection(SERVER_NAME));
        }

        connection conn = open_connection(CONNECTION_NAME, TEST_IP, PORT, UDP);
        REQUIRE(conn != nullptr);

        REQUIRE(has_connection(CONNECTION_NAME));

        connection last_conn = last_connection(server);
        REQUIRE(is_connection_open(conn));

        REQUIRE(close_server(server));
    }
    SECTION("can check for non-existant connection")
    {
        REQUIRE_FALSE(has_connection("non_existent_connection"));
    }

    SECTION("can check for error connecting to server")
    {
        disable_logging(ERROR); // Disables "ERROR -> SDLNet_TCP_Open: Couldn't connect to remote host" and "ERROR -> Could not establish connection at open_connection after calling _establish_connection"
        connection conn = open_connection("test_connection_3", TEST_IP, PORT, TCP);
        enable_logging(ERROR);

        disable_logging(WARNING); // Disables "WARNING -> Invalid connection passed to is_connection_open"
        REQUIRE_FALSE(is_connection_open(conn));
        enable_logging(WARNING);

        const string INVALID_IP = "invalid_ip";
        
        disable_logging(ERROR); //Disables "ERROR -> Could not establish connection at open_connection after calling _establish_connection"
        connection conn2 = open_connection("test_connection_4", INVALID_IP, PORT, TCP);
        enable_logging(ERROR);

        disable_logging(WARNING); // Disables "WARNING -> Invalid connection passed to is_connection_open"
        REQUIRE_FALSE(is_connection_open(conn2));
        enable_logging(WARNING);
    }
}
TEST_CASE("can exchange UDP messages over loopback", "[networking][udp]")
{
    // Let the OS allocate a port so concurrent test runs do not compete for one.
    const server_handle server(create_server("udp_round_trip_server", 0, UDP), close_server);
    REQUIRE(server);

    const auto *address = SDLNet_UDP_GetPeerAddress(static_cast<UDPsocket>(server->socket._socket), -1);
    REQUIRE(address != nullptr);
    const auto port = SDLNet_Read16(&address->port);
    REQUIRE(port != 0);

    const connection_handle client(open_connection("udp_round_trip_client", "127.0.0.1", port, UDP), close_connection);
    REQUIRE(client);

    INFO("UDP receive timeout is " << network_timeout.count() << " seconds on loopback port " << port);
    REQUIRE(send_message_to("Hello UDP", client.get()));
    const bool server_received_request = wait_for_message(server.get());
    REQUIRE(server_received_request);

    const std::unique_ptr<sk_message, decltype(&close_message)> request(read_message(server.get()), close_message);
    REQUIRE(request);
    REQUIRE(message_data(request.get()) == "Hello UDP");

    const connection_handle reply(open_connection("udp_round_trip_reply", message_host(request.get()),
                                                  message_port(request.get()), UDP), close_connection);
    REQUIRE(reply);
    REQUIRE(send_message_to("Hello Client", reply.get()));
    const bool client_received_reply = wait_for_message(client.get());
    REQUIRE(client_received_reply);
    REQUIRE(read_message_data(client.get()) == "Hello Client");
}

TEST_CASE("can convert network data", "[networking][network-conversions]")
{
    close_all_servers();
    close_all_connections();
    SECTION("Testing hex_str_to_ipv4: can convert hexidecimal to ipv4")
    {
        REQUIRE(hex_str_to_ipv4("0x7F000001") == "127.0.0.1");
        REQUIRE(hex_str_to_ipv4("0x00000000") == "0.0.0.0");
        REQUIRE(hex_str_to_ipv4("0x00000000000000") == "0.0.0.0");
        REQUIRE(hex_str_to_ipv4("0xFFFFFFFF") == "255.255.255.255");
        REQUIRE_THROWS(hex_str_to_ipv4(""));
        REQUIRE_THROWS(hex_str_to_ipv4("0x"));
        REQUIRE_THROWS(hex_str_to_ipv4("error"));
    }

    SECTION("Testing hex_to_dec_string: can convert hexadecimal to decimal string")
    {
        REQUIRE(hex_to_dec_string("0x7F") == "127");
        REQUIRE(hex_to_dec_string("0x00") == "0");
        REQUIRE(hex_to_dec_string("0xFF") == "255");
        REQUIRE(hex_to_dec_string("") == "0");
        REQUIRE(hex_to_dec_string("0x") == "0");
        REQUIRE(hex_to_dec_string("0xGG") == "0");
        REQUIRE(hex_to_dec_string("error") == "0");
    }
    SECTION("Testing dec_to_hex: can convert decimal to hexadecimal string")
    {
        REQUIRE(dec_to_hex(127) == "0x7F");
        REQUIRE(dec_to_hex(ipv4_to_dec("127.0.0.1")) == "0x7F000001");
        REQUIRE(dec_to_hex(0) == "0x0");
        REQUIRE(dec_to_hex(255) == "0xFF");
        REQUIRE(dec_to_hex(256) == "0x100");
    }
    SECTION("Testing ipv4_to_hex: can convert ipv4 to hexidecimal")
    {
        REQUIRE(ipv4_to_hex("127.0.0.1") == "0x7F000001");
        REQUIRE(ipv4_to_hex("255.255.255.255") == "0xFFFFFFFF");
        REQUIRE(ipv4_to_hex("0.0.0.0") == "0x00000000");
        REQUIRE(ipv4_to_hex("127.0.0") == "0x7F000000");
        REQUIRE(ipv4_to_hex("....") == "0x00000000");
        REQUIRE(ipv4_to_hex("") == "0x00000000");
        REQUIRE_THROWS(ipv4_to_hex("a.b.c.d"));
        REQUIRE_THROWS(ipv4_to_hex("error"));
    }
    SECTION("Testing ipv4_to_dec: can convert ipv4 to decimal")
    {
        REQUIRE(ipv4_to_dec("127.0.0.1") == 2130706433);
        REQUIRE(ipv4_to_dec("0.0.0.0") == 0);
        REQUIRE(ipv4_to_dec("255.255.255.255") == 4294967295);
        REQUIRE(ipv4_to_dec("....") == 0);
        REQUIRE_THROWS(ipv4_to_dec("a.b.c.d"));
        REQUIRE_THROWS(ipv4_to_dec("error"));
    }
    SECTION("Testing dec_to_ipv4: can convert decimal to ipv4")
    {
        REQUIRE(dec_to_ipv4(2130706433) == "127.0.0.1");
        REQUIRE(dec_to_ipv4(ipv4_to_dec("127.0.0")) == "127.0.0.0");
        REQUIRE(dec_to_ipv4(ipv4_to_dec("127,0.0")) == "127.0.0.0");
        REQUIRE(dec_to_ipv4(0) == "0.0.0.0");
        REQUIRE(dec_to_ipv4(4000) == "0.0.15.160");
        REQUIRE(dec_to_ipv4(ipv4_to_dec("")) == "0.0.0.0");
        REQUIRE(dec_to_ipv4(4294967295) == "255.255.255.255");
    }
    SECTION("Testing name_for_connection: can create name for connection")
    {
        REQUIRE(name_for_connection("splashkit.com", 3000) == "splashkit.com:3000");
        REQUIRE(name_for_connection("localhost", 3200) == "localhost:3200");
        REQUIRE(name_for_connection("", 0) == ":0");
    }
    SECTION("Testing my_ip: can get local ip address")
    {
        REQUIRE(my_ip() == "127.0.0.1");
    }
    SECTION("Testing is_valid_ipv4: can check valid ip address")
    {
        // Valid IP addresses
        REQUIRE(is_valid_ipv4("192.168.1.1"));     // Common private IP
        REQUIRE(is_valid_ipv4("127.0.0.1"));       // Localhost
        REQUIRE(is_valid_ipv4("8.8.8.8"));         // Google DNS
        REQUIRE(is_valid_ipv4("255.255.255.255")); // Maximum values
        REQUIRE(is_valid_ipv4("0.0.0.0"));         // Minimum values
        REQUIRE(is_valid_ipv4("172.16.254.1"));    // Valid class B private IP
        REQUIRE(is_valid_ipv4("10.0.0.1"));        // Valid class A private IP

        // Invalid IP addresses
        REQUIRE_FALSE(is_valid_ipv4("256.1.2.3"));       // First octet > 255
        REQUIRE_FALSE(is_valid_ipv4("1.256.2.3"));       // Second octet > 255
        REQUIRE_FALSE(is_valid_ipv4("1.2.256.3"));       // Third octet > 255
        REQUIRE_FALSE(is_valid_ipv4("1.2.3.256"));       // Fourth octet > 255
        REQUIRE_FALSE(is_valid_ipv4("192.168.1"));       // Missing octet
        REQUIRE_FALSE(is_valid_ipv4("192.168.1.1.1"));   // Too many octets
        REQUIRE_FALSE(is_valid_ipv4("192.168.1."));      // Trailing dot
        REQUIRE_FALSE(is_valid_ipv4(".192.168.1"));      // Leading dot
        REQUIRE_FALSE(is_valid_ipv4("192.168..1"));      // Empty octet
        REQUIRE_FALSE(is_valid_ipv4("192.168.1.1a"));    // Invalid character
        REQUIRE_FALSE(is_valid_ipv4(""));                // Empty string
        REQUIRE_FALSE(is_valid_ipv4("abc.def.ghi.jkl")); // Letters
        REQUIRE_FALSE(is_valid_ipv4("192,168,1,1"));     // Wrong separator
    }
}

TEST_CASE("can convert between MAC addresses and hexadecimal", "[networking][network-conversions]")
{
    SECTION("valid MAC addresses and hex strings convert exactly in both directions")
    {
        const struct
        {
            const char *mac;
            const char *hex;
        } conversions[] = {
            {"00:00:00:00:00:00", "0x000000000000"},
            {"FF:FF:FF:FF:FF:FF", "0xFFFFFFFFFFFF"},
            {"12:34:56:78:9A:BC", "0x123456789ABC"},
            {"AB:CD:EF:12:34:56", "0xABCDEF123456"},
            {"01:23:45:67:89:AB", "0x0123456789AB"},
            {"DE:AD:BE:EF:00:01", "0xDEADBEEF0001"},
        };

        for (const auto &[mac, hex] : conversions)
        {
            CAPTURE(mac, hex);
            CHECK(mac_to_hex(mac) == hex);
            CHECK(hex_to_mac(hex) == mac);
        }
    }

    SECTION("invalid conversions return an empty string")
    {
        // Both conversion functions log an error for these inputs.
        disable_logging(ERROR);
        const auto restore_logging = finally([] { enable_logging(ERROR); });

        SECTION("malformed MAC addresses")
        {
            CHECK(mac_to_hex("01:23:45:67:89").empty());
            CHECK(mac_to_hex("01:23:45:AB").empty());
            CHECK(mac_to_hex("01:23:45:67:89:AB:CD").empty());
            CHECK(mac_to_hex("01:23:67:89:AB").empty());
            CHECK(mac_to_hex("0000").empty());
            CHECK(mac_to_hex("01:23:45:67:89:GG").empty());
            CHECK(mac_to_hex("01-23-45-67-89-AB").empty());
        }

        SECTION("hex strings with the wrong length or a missing prefix")
        {
            CHECK(hex_to_mac("0x123456789AB").empty());
            CHECK(hex_to_mac("0x123456789ABCD").empty());
            CHECK(hex_to_mac("000000000000").empty());
        }
    }
}

TEST_CASE("can validate MAC addresses", "[networking][network-conversions]")
{
    SECTION("accepts six colon-separated pairs of hexadecimal digits")
    {
        CHECK(is_valid_mac("00:00:00:00:00:00"));
        CHECK(is_valid_mac("FF:FF:FF:FF:FF:FF"));
        CHECK(is_valid_mac("12:34:56:78:9A:BC"));
        CHECK(is_valid_mac("AB:CD:EF:12:34:56"));
        CHECK(is_valid_mac("01:23:45:67:89:AB"));
        CHECK(is_valid_mac("DE:AD:BE:EF:00:01"));
    }

    SECTION("rejects the wrong number of digits or pairs")
    {
        CHECK_FALSE(is_valid_mac("00:00:00:00:00:0"));
        CHECK_FALSE(is_valid_mac("FF:FF:FF:FF:FF:F"));
        CHECK_FALSE(is_valid_mac("12:34:56:78:9A:B"));
        CHECK_FALSE(is_valid_mac("AB:CD:EF:12:34:5"));
        CHECK_FALSE(is_valid_mac("AB:CD:EF:12:34:567"));
        CHECK_FALSE(is_valid_mac("AB:CD:EF:12:34"));
        CHECK_FALSE(is_valid_mac("00:00:00:00:00"));
        CHECK_FALSE(is_valid_mac("00:00:00:00:00:00:00"));
    }

    SECTION("rejects non-hexadecimal characters")
    {
        CHECK_FALSE(is_valid_mac("GG:00:00:00:00:00"));
        CHECK_FALSE(is_valid_mac("00:00:00:00:00:GG"));
        CHECK_FALSE(is_valid_mac("ZZ:ZZ:ZZ:ZZ:ZZ:ZZ"));
        CHECK_FALSE(is_valid_mac("12:34:56:78:9A:BG"));
    }

    SECTION("rejects the wrong separators or no separators")
    {
        CHECK_FALSE(is_valid_mac("00-00-00-00-00-00"));
        CHECK_FALSE(is_valid_mac("0000.0000.0000"));
        CHECK_FALSE(is_valid_mac("000000000000"));
    }
}
