/**
 * Text and font Unit Tests
 */

#include <memory>

#include "catch.hpp"

#include "resources.h"
#include "text.h"
#include "types.h"
#include "web_client.h"
#include "backend_types.h"
#include "logging_handling.h"
#include "loopback_file_server.h"
#include "utility_functions.h"

using namespace splashkit_lib;

TEST_CASE("can load system fonts", "[text]")
{
    font test;
    #ifndef __linux__
    test = load_font("Arial", "Arial");
    #else
    test = load_font("Arial", "DejaVuSans.ttf");
    #endif

    SECTION("can load arial")
    {
        REQUIRE(test != nullptr);
        REQUIRE(VALID_PTR(test, FONT_PTR));
    }
}

TEST_CASE("can download a font over loopback", "[text][download_font]")
{
    const auto server = start_loopback_file_server(path_to_resources(FONT_RESOURCE));
    const string name = "loopback_font_download";
    using font_handle = std::unique_ptr<sk_font_data, decltype(&free_font)>;

    SECTION("downloads and measures text in a bundled font")
    {
        font_handle downloaded(download_font(name, "http://127.0.0.1/hara.ttf", server.port), free_font);
        REQUIRE(downloaded);
        CHECK(font_named(name) == downloaded.get());
        CHECK(text_width("Hello World", downloaded.get(), 24) > 0);
        CHECK(font_has_size(downloaded.get(), 24));

        downloaded.reset();
        CHECK_FALSE(has_font(name));
    }

    SECTION("an HTTP 404 leaves no loaded font")
    {
        disable_logging(WARNING);
        const auto restore_logging = finally([] { enable_logging(WARNING); });
        const font_handle downloaded(download_font(name, "http://127.0.0.1/sktest-missing-font.ttf", server.port), free_font);
        CHECK_FALSE(downloaded);
        CHECK_FALSE(has_font(name));
    }
}
