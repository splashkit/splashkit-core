/**
 * Bitmap Unit Tests
 */

#include "catch.hpp"

#include "bundles.h"
#include "types.h"
#include "graphics.h"
#include "resources.h"
#include "web_client.h"

#include "logging_handling.h"

#include <civetweb.h>
#include <memory>

using namespace splashkit_lib;

constexpr int ROCKET_WIDTH = 36, ROCKET_HEIGHT = 72,
              BACKGROUND_WIDTH = 864, BACKGROUND_HEIGHT = 769,
              FROG_WIDTH = 294, FROG_HEIGHT = 422;

TEST_CASE("bitmaps can be created and freed", "[load_bitmap][bitmap_width][bitmap_height][free_bitmap]")
{
    // Creating bitmaps
    bitmap rocket_bmp, frog_bmp, background_bmp;
    rocket_bmp = load_bitmap("rocket_sprt", "rocket_sprt.png");
    REQUIRE(bitmap_valid(rocket_bmp));
    REQUIRE(rocket_bmp != nullptr);
    REQUIRE(bitmap_width(rocket_bmp) == ROCKET_WIDTH);
    REQUIRE(bitmap_height(rocket_bmp) == ROCKET_HEIGHT);
    frog_bmp = load_bitmap("frog", "frog.png");
    REQUIRE(bitmap_valid(frog_bmp));
    REQUIRE(frog_bmp != nullptr);
    REQUIRE(bitmap_width(frog_bmp) == FROG_WIDTH);
    REQUIRE(bitmap_height(frog_bmp) == FROG_HEIGHT);
    background_bmp = load_bitmap("background", "background.png");
    REQUIRE(bitmap_valid(background_bmp));
    REQUIRE(background_bmp != nullptr);
    REQUIRE(bitmap_width(background_bmp) == BACKGROUND_WIDTH);
    REQUIRE(bitmap_height(background_bmp) == BACKGROUND_HEIGHT);

    // Freeing bitmaps
    free_bitmap(rocket_bmp);
    REQUIRE_FALSE(has_bitmap("rocket_sprt"));
    free_bitmap(frog_bmp);
    REQUIRE_FALSE(has_bitmap("frog"));
    free_bitmap(background_bmp);
    REQUIRE_FALSE(has_bitmap("background"));
}

TEST_CASE("can detect non-existent bitmap")
{
    REQUIRE(has_bitmap("non_existent") == false);

    disable_logging(WARNING); // Disables "WARNING -> Unable to locate file for non_existent"
    bitmap no_bmp = load_bitmap("non_existent", "non_existent.jpg");
    enable_logging(WARNING);
    
    REQUIRE(no_bmp == nullptr);
    REQUIRE(has_bitmap("non_existent") == false);
}

TEST_CASE("can download a bitmap over loopback", "[bitmap][download_bitmap]")
{
    const string image_directory = path_to_resources(IMAGE_RESOURCE);
    // Serve the bundled PNG as a file so its binary contents are preserved.
    const char *options[] = {
        "listening_ports", "127.0.0.1:0",
        "document_root", image_directory.c_str(),
        "enable_directory_listing", "no",
        "request_timeout_ms", "3000",
        nullptr,
    };
    const std::unique_ptr<mg_context, decltype(&mg_stop)> server(mg_start(nullptr, nullptr, options), mg_stop);
    REQUIRE(server);

    mg_server_ports address{};
    REQUIRE(mg_get_server_ports(server.get(), 1, &address) == 1);
    REQUIRE(address.port > 0);
    const auto port = static_cast<unsigned short>(address.port);
    const string name = "loopback_bitmap_download";
    using bitmap_handle = std::unique_ptr<_bitmap_data, decltype(&free_bitmap)>;

    SECTION("downloads and decodes a bundled PNG")
    {
        const bitmap_handle image(download_bitmap(name, "http://127.0.0.1/frog.png", port), free_bitmap);
        REQUIRE(image);
        CHECK(bitmap_width(image.get()) == FROG_WIDTH);
        CHECK(bitmap_height(image.get()) == FROG_HEIGHT);
        CHECK(bitmap_named(name) == image.get());
    }

    SECTION("an HTTP 404 leaves no loaded bitmap")
    {
        disable_logging(WARNING);
        const bitmap_handle image(download_bitmap(name, "http://127.0.0.1/sktest-missing-image.png", port), free_bitmap);
        enable_logging(WARNING);
        CHECK(image == nullptr);
        CHECK_FALSE(has_bitmap(name));
    }
}

TEST_CASE("freeing a resource bundle releases its bitmaps", "[bundles]")
{
    load_resource_bundle("bitmap_bundle", "bitmap_bundle.txt");
    CHECK(has_bitmap("bundle_frog"));
    CHECK(has_bitmap("ufo"));

    free_resource_bundle("bitmap_bundle");
    CHECK_FALSE(has_bitmap("bundle_frog"));
    CHECK_FALSE(has_bitmap("ufo"));
}

TEST_CASE("freeing a resource bundle preserves an already loaded bitmap", "[bundles]")
{
    bitmap ufo = load_bitmap("ufo", "ufo.png");
    REQUIRE(ufo != nullptr);

    load_resource_bundle("bitmap_bundle", "bitmap_bundle.txt");
    CHECK(has_bitmap("bundle_frog"));

    free_resource_bundle("bitmap_bundle");
    CHECK_FALSE(has_bitmap("bundle_frog"));
    REQUIRE(has_bitmap("ufo"));
    CHECK(bitmap_named("ufo") == ufo);
    free_bitmap(ufo);
}

TEST_CASE("can load and free multiple bitmaps")
{
    bitmap rocket_bmp, frog_bmp, background_bmp;
    rocket_bmp = load_bitmap("rocket_sprt", "rocket_sprt.png");
    frog_bmp = load_bitmap("frog", "frog.png");
    background_bmp = load_bitmap("background", "background.png");
    REQUIRE(bitmap_valid(rocket_bmp));
    REQUIRE(bitmap_valid(frog_bmp));
    REQUIRE(bitmap_valid(background_bmp));

    // Freeing all bitmaps
    free_all_bitmaps();

    REQUIRE_FALSE(bitmap_valid(rocket_bmp));
    REQUIRE_FALSE(bitmap_valid(frog_bmp));
    REQUIRE_FALSE(bitmap_valid(background_bmp));
}

TEST_CASE("bitmap bounding details can be retrieved", "[bitmap]")
{
    bitmap bmp = load_bitmap("rocket", "rocket_sprt.png");
    REQUIRE(bmp != nullptr);
    REQUIRE(bitmap_valid(bmp));
    SECTION("can get bitmap width")
    {
        REQUIRE(bitmap_width(bmp) == ROCKET_WIDTH);
    }
    SECTION("can get bitmap height")
    {
        REQUIRE(bitmap_height(bmp) == ROCKET_HEIGHT);
    }
    SECTION("can get bitmap center")
    {
        point_2d center = bitmap_center(bmp);
        REQUIRE(center.x == ROCKET_WIDTH / 2.0);
        REQUIRE(center.y == ROCKET_HEIGHT / 2.0);
    }
    SECTION("can get bitmap bounding rectangle")
    {
        rectangle rect = bitmap_bounding_rectangle(bmp);
        REQUIRE(rect.x == 0.0);
        REQUIRE(rect.y == 0.0);
        REQUIRE(rect.width == ROCKET_WIDTH);
        REQUIRE(rect.height == ROCKET_HEIGHT);
    }
    double center_corner_dist = sqrt(pow(ROCKET_WIDTH / 2.0, 2.0) + pow(ROCKET_HEIGHT / 2.0, 2.0));

    SECTION("can get bitmap bounding circle")
    {
        circle circ = bitmap_bounding_circle(bmp, point_at(100.0, 100.0));
        REQUIRE(circ.center.x == 100.0);
        REQUIRE(circ.center.y == 100.0);
        REQUIRE(circ.radius == center_corner_dist);
    }
    SECTION("can get bitmap cell circle")
    {
        point_2d pt = point_at(100.0, 100.0);
        circle circ = bitmap_cell_circle(bmp, pt);
        REQUIRE(circ.center.x == pt.x);
        REQUIRE(circ.center.y == pt.y);
        REQUIRE(circ.radius == center_corner_dist);
        circle circ2 = bitmap_cell_circle(bmp, pt.x, pt.y);
        REQUIRE(circ2.center.x == pt.x);
        REQUIRE(circ2.center.y == pt.y);
        REQUIRE(circ2.radius == center_corner_dist);

        SECTION("can get bitmap cell circle with scale")
        {
            double scale = 2.0;
            circle circ2 = bitmap_cell_circle(bmp, pt, scale);
            REQUIRE(circ2.center.x == pt.x);
            REQUIRE(circ2.center.y == pt.y);
            REQUIRE(circ2.radius == center_corner_dist * scale);
        }
    }
    free_bitmap(bmp);
}
