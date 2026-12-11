#pragma once

#include "catch.hpp"

#include <civetweb.h>
#include <memory>
#include <string>
#include <utility>

struct loopback_file_server
{
    std::unique_ptr<mg_context, decltype(&mg_stop)> handle;
    unsigned short port;
};

inline loopback_file_server start_loopback_file_server(const std::string &directory)
{
    // Serve the fixtures as files so their binary contents are preserved.
    const char *options[] = {
        "listening_ports", "127.0.0.1:0",
        "document_root", directory.c_str(),
        "enable_directory_listing", "no",
        "request_timeout_ms", "3000",
        nullptr,
    };
    std::unique_ptr<mg_context, decltype(&mg_stop)> server(mg_start(nullptr, nullptr, options), mg_stop);
    REQUIRE(server);

    mg_server_ports address{};
    REQUIRE(mg_get_server_ports(server.get(), 1, &address) == 1);
    REQUIRE(address.port > 0);
    return {std::move(server), static_cast<unsigned short>(address.port)};
}
