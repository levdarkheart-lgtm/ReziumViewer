/**
 * @file alwaternormalpair_test.cpp
 * @brief Asynchronous water map publication through environment changes.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include <catch2/catch_test_macros.hpp>
#include "../alwaternormalpair.h"
#include <memory>
#include <deque>

namespace
{
struct Image
{
    bool published;
};
using Map = std::shared_ptr<Image>;
Map image(bool ready) { return std::make_shared<Image>(ready); }
bool resident(const Map& map) { return map && map->published; }
}

TEST_CASE("A water request with no published image cannot replace a live world input", "[water]")
{
    ALWaterNormalPair<Map> maps;
    auto home = image(true), other = image(true), destination = image(false);
    maps.update(home, other, .375f, resident);
    for (int i = 0; i != 156; ++i)
    {
        maps.update(destination, destination, .95f, resident);
        REQUIRE(maps.current == home);
        REQUIRE(maps.next == other);
        REQUIRE(maps.blend == .375f);
    }

    std::weak_ptr<Image> prior = home;
    home.reset();
    other.reset();
    REQUIRE_FALSE(prior.expired());
    destination->published = true;
    maps.update(destination, destination, 1.f, resident);
    CHECK(maps.current == destination);
    CHECK(maps.next == destination);
    CHECK(maps.blend == 0.f);
    CHECK(prior.expired());
}

TEST_CASE("Both water blend endpoints converge in either upload order", "[water]")
{
    for (bool reverse : {false, true})
    {
        auto a = image(false), b = image(false);
        ALWaterNormalPair<Map> maps;
        maps.update(a, b, .4f, resident);
        CHECK_FALSE(maps.current);
        CHECK_FALSE(maps.next);

        const Map& earlier = reverse ? b : a;
        earlier->published = true;
        maps.update(a, b, .4f, resident);
        CHECK(maps.current == earlier);
        CHECK(maps.next == earlier);
        CHECK(maps.blend == 0.f);

        a->published = b->published = true;
        for (float weight : {0.f, .125f, .5f, .875f, 1.f})
        {
            maps.update(a, b, weight, resident);
            CHECK(maps.current == a);
            CHECK(maps.next == b);
            CHECK(maps.blend == weight);
        }
    }
}

TEST_CASE("Superseded water uploads stay superseded and evicted maps are never used", "[water]")
{
    auto a = image(true), b = image(true), loading = image(false), latest = image(false);
    ALWaterNormalPair<Map> maps;
    maps.update(a, b, .6f, resident);
    maps.update(loading, loading, 0.f, resident);
    maps.update(latest, latest, 0.f, resident);
    loading->published = true;
    a->published = false;
    maps.update(latest, latest, 0.f, resident);
    CHECK(maps.current == b);
    CHECK(maps.next == b);
    CHECK(maps.blend == 0.f);
    b->published = false;
    maps.update(latest, latest, 0.f, resident);
    CHECK_FALSE(maps.current);
    CHECK_FALSE(maps.next);
    latest->published = true;
    maps.update(latest, {}, .6f, resident);
    CHECK(maps.current == latest);
    CHECK(maps.next == latest);
    maps.update({}, latest, .6f, resident);
    CHECK(maps.current == latest);
    CHECK(maps.next == latest);
}

TEST_CASE("Eviction of the second water map cannot invalidate the first while a replacement loads", "[water]")
{
    auto a = image(true), b = image(true), pending = image(false);
    ALWaterNormalPair<Map> maps;
    maps.update(a, b, .75f, resident);
    b->published = false;
    maps.update(pending, pending, .5f, resident);
    CHECK(maps.current == a);
    CHECK(maps.next == a);
    CHECK(maps.blend == 0.f);
    b->published = true;
    maps.update(pending, pending, .5f, resident);
    CHECK(maps.current == a);
    CHECK(maps.next == a);
    CHECK(maps.blend == 0.f);
}

TEST_CASE("Decoded water gets bounded admission behind an intact FIFO head", "[water]")
{
    ALWaterUploadTurn turn;
    auto head = image(false), a = image(false), b = image(false), cold = image(false);
    std::deque<Map> queue(3537);
    for (auto& entry : queue) entry = image(false);
    queue.front() = head;
    const auto ordinary = queue;
    queue.push_back(b);
    queue.push_back(a);
    CHECK(turn.grant(queue, cold.get(), cold.get()) == 0);
    REQUIRE(turn.grant(queue, a.get(), b.get()) == 2);
    CHECK(queue[0] == head);
    CHECK(queue[1] == a);
    CHECK(queue[2] == b);
    for (unsigned i = 0; i != 3; ++i)
    {
        CHECK(turn.grant(queue, queue.back().get(), queue.back().get()) == 0);
        queue.pop_front();
        turn.popped();
    }
    REQUIRE(queue.size() == ordinary.size() - 1);
    CHECK(std::equal(queue.begin(), queue.end(), ordinary.begin() + 1));
    queue.push_back(b);
    CHECK(turn.grant(queue, b.get(), b.get()) == 1);
    CHECK(queue.front() == ordinary[1]);
    CHECK(queue[1] == b);
    CHECK(std::count(queue.begin(), queue.end(), b) == 1);
}
