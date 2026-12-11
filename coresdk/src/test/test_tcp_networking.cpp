//
//  test_tcp_networking.cpp
//  splashkit
//
//  Ported by James Armstrong on 15/09/2016.
//

#include "networking.h"
#include "utils.h"

#include <chrono>
#include <iomanip>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <string>

using namespace splashkit_lib;
using namespace std;

namespace
{
    constexpr unsigned short server_port = 5000;
    constexpr auto loopback = "127.0.0.1";
    constexpr auto client_name = "tcp_demo_client";
    constexpr auto named_client = "ToSvr";
    constexpr auto network_timeout = chrono::seconds(2);

    using server_handle = unique_ptr<sk_server_data, bool (*)(server_socket)>;
    using connection_handle = unique_ptr<sk_connection_data, bool (*)(connection)>;

    bool wait_for_enter(const char *next_step)
    {
        cout << "\nPress Enter to " << next_step << "." << endl;
        string input;
        return static_cast<bool>(getline(cin, input));
    }

    template <typename Predicate>
    bool wait_for_network(Predicate ready)
    {
        const auto deadline = chrono::steady_clock::now() + network_timeout;
        do
        {
            if (ready())
                return true;
            delay(1);
        } while (chrono::steady_clock::now() < deadline);

        return false;
    }

    connection_handle accept_client(server_socket server)
    {
        const bool accepted = wait_for_network([server] { return accept_new_connection(server); });
        return {accepted ? fetch_new_connection(server) : nullptr, close_connection};
    }

    bool show_received_messages(const char *route, connection receiver, initializer_list<string> expected)
    {
        const bool received = wait_for_network([receiver, expected] {
            check_network_activity();
            return message_count(receiver) >= expected.size();
        });
        const auto count = message_count(receiver);
        if (!received || count != expected.size())
        {
            cout << "FAIL. " << route << " expected " << expected.size() << " messages and received " << count << ".\n";
            return false;
        }

        for (const auto &payload : expected)
        {
            const string actual = read_message_data(receiver);
            if (actual != payload)
            {
                cout << "FAIL. " << route << " received different content (expected " << payload.size()
                     << " bytes, got " << actual.size() << ").\n";
                return false;
            }
            cout << "  " << route << " matched " << actual.size() << " bytes";
            if (actual.size() <= 40)
                cout << ' ' << quoted(actual);
            cout << '\n';
        }

        return true;
    }

    template <typename Sender>
    bool exchange_messages(const char *route, Sender sender, connection receiver, initializer_list<string> payloads)
    {
        for (const auto &payload : payloads)
        {
            if (!send_message_to(payload, sender))
            {
                cout << "FAIL. " << route << " could not send a " << payload.size() << "-byte message.\n";
                return false;
            }
        }
        return show_received_messages(route, receiver, payloads);
    }
}

void run_tcp_networking_test()
{
    cout << "TCP loopback demo\n"
         << "Two local clients connect to the TCP server at " << loopback << ':' << server_port << ".\n";

    server_handle server(create_server("tcp_demo", server_port), close_server);
    if (!server)
    {
        cout << "FAIL. Could not listen on TCP port " << server_port << ".\n";
        return;
    }

    connection_handle client_a(open_connection(client_name, loopback, server_port), close_connection);
    auto peer_a = client_a ? accept_client(server.get()) : connection_handle(nullptr, close_connection);
    if (!peer_a)
    {
        cout << "FAIL. The server did not accept Client A.\n";
        return;
    }

    const connection_handle client_b(open_connection(named_client, loopback, server_port), close_connection);
    auto peer_b = client_b ? accept_client(server.get()) : connection_handle(nullptr, close_connection);
    if (!peer_b)
    {
        cout << "FAIL. The server did not accept Client B.\n";
        return;
    }
    cout << "The server accepted both clients. Each received message is checked against what was sent.\n";

    const string long_message(505, '7');
    const string larger_message(876, 'A');
    cout << "\nMessage exchange\n";
    if (!exchange_messages("Client A to server", client_a.get(), peer_a.get(),
                           {"Hello Server", long_message, "1234567", "0987654", larger_message}) ||
        !exchange_messages("Client B to server", named_client, peer_b.get(), {"Hello from the named client"}) ||
        !exchange_messages("Server to Client A", peer_a.get(), client_a.get(),
                           {long_message, "Hello Client", larger_message}))
    {
        return;
    }

    if (!wait_for_enter("try the expected failures"))
        return;

    cout << "Expected warnings from looking up the nonexistent connection \"Fred\".\n" << flush;
    if (is_connection_open("Fred"))
    {
        cout << "FAIL. The nonexistent connection was reported open.\n";
        return;
    }

    client_a.reset();
    cout << "Expected warnings from sending by name after closing Client A's connection.\n" << flush;
    if (send_message_to(larger_message, client_name))
    {
        cout << "FAIL. The send to the closed connection succeeded.\n";
        return;
    }
    cout << "Both operations failed as expected.\n";

    peer_a.reset();
    peer_b.reset();
    server.reset();

    cout << "\nExpected errors from connecting after the server has stopped.\n" << flush;
    if (const connection_handle probe(open_connection("tcp_demo_probe", loopback, server_port), close_connection); probe)
    {
        cout << "FAIL. The connection succeeded after the server stopped.\n";
        return;
    }
    cout << "The connection was refused as expected.\n";

    if (!wait_for_enter("restart the server and try a broadcast"))
        return;

    cout << "\nServer restart and broadcast\n";
    server.reset(create_server("tcp_demo", server_port));
    if (!server)
    {
        cout << "FAIL. Could not restart the server on TCP port " << server_port << ".\n";
        return;
    }

    reconnect(named_client);
    if (is_connection_open(client_b.get()))
        peer_b = accept_client(server.get());
    if (!peer_b)
    {
        cout << "FAIL. Client B did not reconnect to the restarted server.\n";
        return;
    }

    client_a.reset(open_connection(client_name, loopback, server_port));
    if (client_a)
        peer_a = accept_client(server.get());
    if (!peer_a)
    {
        cout << "FAIL. Client A could not connect to the restarted server.\n";
        return;
    }
    cout << "Client B reconnected and Client A opened a fresh connection.\n";

    const string broadcast = "Hello from the restarted server";
    broadcast_message(broadcast, server.get());
    if (show_received_messages("Broadcast to Client A", client_a.get(), {broadcast}) &&
        show_received_messages("Broadcast to Client B", client_b.get(), {broadcast}))
    {
        cout << "PASS. Both clients received the broadcast. Returning to the main menu.\n";
    }
}
