//
//  test_udp_networking.cpp
//  splashkit
//
//  Ported by James Armstrong on 15/09/2016.
//

#include "networking.h"
#include "utility_functions.h"
#include "utils.h"

#include <iostream>

using namespace splashkit_lib;
using namespace std;

void run_udp_networking_test()
{
    constexpr unsigned short port = 5000;
    cout << "Exchanging UDP messages on 127.0.0.1:" << port << ".\n";

    const auto server = create_server("udp_demo", port, UDP);
    if (!server)
    {
        cout << "[FAIL] Could not listen on UDP port " << port << ".\n";
        return;
    }
    const auto close_listener = finally([server] { close_server(server); });

    const auto to_server = open_connection("udp_demo_client", "127.0.0.1", port, UDP);
    if (!to_server)
    {
        cout << "[FAIL] Could not open the UDP client.\n";
        return;
    }
    const auto close_client = finally([to_server] { close_connection(to_server); });

    cout << "\nMessage exchange\n";
    const string request = "Hello UDP";
    if (!send_message_to(request, to_server))
    {
        cout << "[FAIL] Could not send the client message.\n";
        return;
    }

    delay(1000);
    check_network_activity();
    const auto incoming = read_message(server);
    if (!incoming)
    {
        cout << "[FAIL] The server received no message.\n";
        return;
    }
    const string payload = message_data(incoming);
    const string client_host = message_host(incoming);
    const auto client_port = message_port(incoming);
    close_message(incoming);
    if (payload != request)
    {
        cout << "[FAIL] The server received a different message from the one sent.\n";
        return;
    }
    cout << "  Server received \"" << payload << "\".\n";

    const auto to_client = open_connection("udp_demo_reply", client_host, client_port, UDP);
    if (!to_client)
    {
        cout << "[FAIL] Could not open the UDP reply connection.\n";
        return;
    }
    const auto close_reply = finally([to_client] { close_connection(to_client); });

    const string reply = "Hello Client";
    if (!send_message_to(reply, to_client))
    {
        cout << "[FAIL] Could not send the server reply.\n";
        return;
    }

    delay(100);
    check_network_activity();
    if (!has_messages(to_server) || read_message_data(to_server) != reply)
    {
        cout << "[FAIL] The client did not receive the expected reply.\n";
        return;
    }
    cout << "  Client received \"" << reply << "\".\n"
         << "[PASS] Both UDP messages matched.\n";
}
