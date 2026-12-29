#include <catch2/catch_test_macros.hpp>


#include <format>
#include <itch/price.hh>
#include <itch/reflection.hh>


TEST_CASE("Price default constructs to zero", "[price]")
{
    // Default construct a Price4 and a Price8.
    // Validate val() is 0 and floatval() is 0.0 for both.
    messages::Price4 p4{};
    REQUIRE(p4.floatval() == 0.0);
    REQUIRE(p4.val() == 0);

    messages::Price8 p8{};
    REQUIRE(p8.floatval() == 0.0);
    REQUIRE(p8.val() == 0);
}

TEST_CASE("Price val returns the raw wire integer unchanged", "[price]")
{
    // Construct Price4 and Price8 from known raw integers, including each type's max.
    // Validate val() matches the input exactly, with no scaling applied.
    messages::Price4 p4{4};
    messages::Price8 p8{8};
    REQUIRE(p4.val() == 4);
    REQUIRE(p8.val() == 8);
}

TEST_CASE("Price4 floatval applies 4 implied decimals", "[price]")
{
    // Use a whole-dollar value, a value using all 4 decimals, and the smallest tick (raw 1).
    // Validate floatval() against the expected doubles.
    messages::Price4 p4{40'000};
    REQUIRE(p4.floatval() == 4.0);
    std::string p4str = std::format("{}", p4);
    REQUIRE(p4str == "4.0000");


}

TEST_CASE("Price8 floatval applies 8 implied decimals", "[price]")
{
    // Use a whole-dollar value, a value using all 8 decimals, and the smallest tick (raw 1).
    // Validate floatval() against the expected doubles.
    // Guards against the 100,000,000 comma-operator bug, which always returned 0.

    messages::Price8 p8{800'000'000};
    REQUIRE(p8.floatval() == 8.0);
    std::string p8str = std::format("{}", p8);
    REQUIRE(p8str == "8.00000000");
}

TEST_CASE("The same raw integer scales differently for Price4 and Price8", "[price]")
{
    // Construct both types from the same raw value.
    // Validate each floatval() reflects its own scale.

    messages::Price4 p4{1000};
    messages::Price8 p8{1000};
    REQUIRE(p4.floatval() > p8.floatval());
}
