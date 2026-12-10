/*  Copyright (C) 2024 Hayley Hughes
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include <chrono>
#include <future>
#include <memory>
#include <thread>
#include <vector>

#include <curl/curl.h>

#include "catch.hpp"

#include "web_server.h"
#include "backend_types.h"

using namespace splashkit_lib;

namespace
{
    using namespace std::chrono_literals;

    struct http_result
    {
        CURLcode transfer = CURLE_FAILED_INIT;
        long status = 0;
        string body;
    };

    http_result request_loopback(unsigned short port, http_method method, const string &body)
    {
        http_result result;
        const std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> client(curl_easy_init(), curl_easy_cleanup);
        if (!client)
        {
            return result;
        }

        const string url = "http://127.0.0.1:" + std::to_string(port) + "/health";
        curl_easy_setopt(client.get(), CURLOPT_URL, url.c_str());
        curl_easy_setopt(client.get(), CURLOPT_NOPROXY, "*");
        curl_easy_setopt(client.get(), CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(client.get(), CURLOPT_TIMEOUT_MS, 5000L);

        if (method != HTTP_GET_METHOD)
        {
            curl_easy_setopt(client.get(), CURLOPT_CUSTOMREQUEST, method == HTTP_PUT_METHOD ? "PUT" : "POST");
            if (!body.empty())
            {
                curl_easy_setopt(client.get(), CURLOPT_POSTFIELDS, body.data());
                curl_easy_setopt(client.get(), CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(body.size()));
            }
        }

        const curl_write_callback append_body = [](char *data, size_t size, size_t count, void *output) {
            const size_t bytes = size * count;
            static_cast<string *>(output)->append(data, bytes);
            return bytes;
        };
        curl_easy_setopt(client.get(), CURLOPT_WRITEFUNCTION, append_body);
        curl_easy_setopt(client.get(), CURLOPT_WRITEDATA, &result.body);
        result.transfer = curl_easy_perform(client.get());
        curl_easy_getinfo(client.get(), CURLINFO_RESPONSE_CODE, &result.status);
        return result;
    }

    bool wait_for_web_request(web_server server)
    {
        const auto deadline = std::chrono::steady_clock::now() + 3s;
        while (std::chrono::steady_clock::now() < deadline)
        {
            if (has_incoming_requests(server))
            {
                return true;
            }
            std::this_thread::sleep_for(1ms);
        }
        return false;
    }

    unsigned short loopback_port(web_server server)
    {
        mg_server_ports address{};
        REQUIRE(mg_get_server_ports(server->ctx, 1, &address) == 1);
        REQUIRE(address.port > 0);
        return static_cast<unsigned short>(address.port);
    }

    void verify_web_response(web_server server, unsigned short port, const string &response_body,
                             http_method method = HTTP_GET_METHOD, const string &request_payload = "")
    {
        auto response = std::async(std::launch::async, request_loopback, port, method, request_payload);
        INFO("Waiting up to 3 seconds for an HTTP request on loopback port " << port);
        REQUIRE(wait_for_web_request(server));
        auto request = next_web_request(server);
        REQUIRE(request != nullptr);
        CHECK(request_method(request) == method);
        CHECK(request_uri(request) == "/health");
        CHECK(request_body(request) == request_payload);
        send_response(request, response_body);

        const auto result = response.get();
        INFO(curl_easy_strerror(result.transfer));
        REQUIRE(result.transfer == CURLE_OK);
        CHECK(result.status == HTTP_STATUS_OK);
        CHECK(result.body == response_body);
    }
}

TEST_CASE("split uri stubs", "[web_server]")
{
    vector<string> empty;

    SECTION("can parse uri without path")
    {
       CHECK(split_uri_stubs("")  == empty);
       CHECK(split_uri_stubs("/") == (vector<string>) {""});
    }

    SECTION("can parse uri with path")
    {
       CHECK(split_uri_stubs("/one")      == (vector<string>) {"one"});
       CHECK(split_uri_stubs("/one/two/") == (vector<string>) {"one", "two"});
    }

    SECTION("can parse uri with arguments")
    {
       CHECK(split_uri_stubs("?foo=bar")      == empty);
       CHECK(split_uri_stubs("/one/?foo=bar") == (vector<string>) {"one"});
       CHECK(split_uri_stubs("/one?foo=bar")  == (vector<string>) {"one"});
    }
}

TEST_CASE("web server can restart on the same port", "[web_server]")
{
    std::unique_ptr<sk_web_server, decltype(&stop_web_server)> server(start_web_server(0), stop_web_server);
    REQUIRE(server);

    const auto port = loopback_port(server.get());
    verify_web_response(server.get(), port, "first server");

    server.reset();
    server.reset(start_web_server(port));
    REQUIRE(server);
    verify_web_response(server.get(), port, "restarted server");

    auto pending_response = std::async(std::launch::async, request_loopback, port, HTTP_GET_METHOD, string{});
    REQUIRE(wait_for_web_request(server.get()));
    server.reset();

    const auto result = pending_response.get();
    INFO(curl_easy_strerror(result.transfer));
    REQUIRE(result.transfer == CURLE_OK);
    CHECK(result.status == HTTP_STATUS_SERVICE_UNAVAILABLE);
}

TEST_CASE("web server receives complete request bodies", "[web_server]")
{
    const std::unique_ptr<sk_web_server, decltype(&stop_web_server)> server(start_web_server(0), stop_web_server);
    REQUIRE(server);
    const auto port = loopback_port(server.get());

    SECTION("accepts a POST with no body")
    {
        verify_web_response(server.get(), port, "ok", HTTP_POST_METHOD);
    }

    SECTION("preserves a JSON POST body exactly")
    {
        verify_web_response(server.get(), port, "ok", HTTP_POST_METHOD, R"({"name":"Test Person"})");
    }

    SECTION("preserves a JSON PUT body across multiple reads")
    {
        const string body = R"({"notes":")" + string(20000, 'a') + R"(","complete":true})";
        verify_web_response(server.get(), port, "ok", HTTP_PUT_METHOD, body);
    }
}
