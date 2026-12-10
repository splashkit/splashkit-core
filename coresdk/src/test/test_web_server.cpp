//
//  test_web_server.cpp
//  splashkit
//
//  Created by James Armstrong http://github.com/jarmstrong
//

#include "json.h"
#include "utils.h"
#include "web_server.h"

#include <array>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
#include <vector>


using namespace std;
using namespace splashkit_lib;

namespace
{
    using server_handle = std::unique_ptr<sk_web_server, decltype(&stop_web_server)>;

    struct demo_server
    {
        unsigned short port;
        server_handle server;
    };

    bool handle_demo_request(http_request request, const string &body, const string &content_type)
    {
        if (!is_get_request_for(request, "/stop"))
        {
            send_response(request, HTTP_STATUS_OK, body, content_type);
            return false;
        }

        if (request_query_parameter(request, "user", "") != "admin")
        {
            send_response(request, HTTP_STATUS_FORBIDDEN, "Use /stop?user=admin to stop this demo.\n", "text/plain");
            return false;
        }

        send_response(request, "Stopping server.\n");
        return true;
    }

    void run_web_server_demo(initializer_list<unsigned short> ports, const string &body,
                             const string &content_type, const string &response_description)
    {
        vector<demo_server> servers;
        for (const auto port : ports)
        {
            server_handle server(start_web_server(port), stop_web_server);
            if (!server)
            {
                cout << "Could not start the demo on port " << port << ". Returning to the main menu.\n";
                return;
            }
            servers.push_back({port, std::move(server)});
        }

        for (const auto &demo : servers)
        {
            const string url = "http://localhost:" + to_string(demo.port);
            cout << "\nOpen " << url << "/ in a browser to see " << response_description << ", or run:\n"
                 << "  curl -sS \"" << url << "/\"\n"
                 << "To stop this server, open " << url << "/stop?user=admin or run:\n"
                 << "  curl -sS \"" << url << "/stop?user=admin\"\n";
        }
        if (servers.size() > 1)
        {
            cout << "Stop both servers in either order to return to the main menu.\n";
        }
        cout << "Waiting for requests..." << endl;

        auto running = servers.size();
        while (running > 0)
        {
            bool handled_request = false;
            for (auto &demo : servers)
            {
                if (!demo.server || !has_incoming_requests(demo.server.get()))
                {
                    continue;
                }

                handled_request = true;
                const auto request = next_web_request(demo.server.get());
                if (handle_demo_request(request, body, content_type))
                {
                    demo.server.reset();
                    --running;
                    cout << "Server on port " << demo.port << " stopped.\n";
                }
            }
            if (!handled_request)
            {
                delay(10);
            }
        }
    }

    void run_single_server_test()
    {
        run_web_server_demo({8080}, "Hello World\n", "text/plain", "a plain-text greeting");
    }

    void run_multiple_server_test()
    {
        run_web_server_demo({8080, 8081}, "Hello World\n", "text/plain", "a plain-text greeting");
    }

    void test_send_json_response()
    {
        const auto person = json_from_file("person.json");
        if (json_count_keys(person) == 0)
        {
            free_json(person);
            cout << "Could not load person.json. Returning to the main menu.\n";
            return;
        }
        const string body = json_to_string(person) + '\n';
        free_json(person);
        run_web_server_demo({8080}, body, "application/json", "the sample person JSON");
    }
}

void run_web_server_tests()
{
    static constexpr array<pair<const char *, void (*)()>, 3> tests = {{
        {"Single Server", run_single_server_test},
        {"Multiple Servers", run_multiple_server_test},
        {"Send JSON Response", test_send_json_response},
    }};

    cout << "=== Web Server Tests ===\n"
         << "-1: Back to the main menu\n";
    for (size_t i = 0; i < tests.size(); ++i)
    {
        cout << i << ": " << tests[i].first << "\n";
    }

    while (true)
    {
        cout << "Select web server test: ";
        string line;
        if (!getline(cin, line))
        {
            return;
        }

        istringstream input(line);
        int option;
        char extra;
        if (input >> option && !(input >> extra))
        {
            if (option == -1)
            {
                return;
            }
            if (option >= 0 && static_cast<size_t>(option) < tests.size())
            {
                tests[option].second();
                return;
            }
        }
        cout << "Choose a listed number, or -1 to go back.\n";
    }
}
