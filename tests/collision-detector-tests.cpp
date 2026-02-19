#include "../src/collision_detector.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <vector>

using namespace collision_detector;
using Catch::Matchers::WithinAbs;

class TestProvider : public ItemGathererProvider {
public:
    std::vector<Item> items;
    std::vector<Gatherer> gatherers;
    
    size_t ItemsCount() const override { return items.size(); }
    Item GetItem(size_t idx) const override { return items.at(idx); }
    size_t GatherersCount() const override { return gatherers.size(); }
    Gatherer GetGatherer(size_t idx) const override { return gatherers.at(idx); }
};

// 1. Базовый тест - сбор одного предмета
TEST_CASE("Single item collection") {
    TestProvider provider;
    provider.items = {{geom::Point2D{5.0, 0.0}, 0.5}};
    provider.gatherers = {{geom::Point2D{0.0, 0.0}, geom::Point2D{10.0, 0.0}, 0.5}};
    
    auto events = FindGatherEvents(provider);
    
    REQUIRE(events.size() == 1);
    CHECK(events[0].item_id == 0);
    CHECK(events[0].gatherer_id == 0);
    CHECK_THAT(events[0].time, WithinAbs(0.5, 1e-10));
    CHECK_THAT(events[0].sq_distance, WithinAbs(0.0, 1e-10));
}

// 2. Тест - предмет не на пути
TEST_CASE("Item not in path") {
    TestProvider provider;
    provider.items = {{geom::Point2D{5.0, 10.0}, 0.5}};
    provider.gatherers = {{geom::Point2D{0.0, 0.0}, geom::Point2D{10.0, 0.0}, 0.5}};
    
    auto events = FindGatherEvents(provider);
    REQUIRE(events.empty());
}

// 3. Тест - неподвижный собиратель
TEST_CASE("Stationary gatherer") {
    TestProvider provider;
    provider.items = {{geom::Point2D{0.0, 0.0}, 0.5}};
    provider.gatherers = {{geom::Point2D{0.0, 0.0}, geom::Point2D{0.0, 0.0}, 0.5}};
    
    auto events = FindGatherEvents(provider);
    REQUIRE(events.empty());
}

// 4. Тест - несколько собирателей и предметов
TEST_CASE("Multiple gatherers and items") {
    TestProvider provider;
    provider.items = {
        {{2.0, 0.0}, 0.5},
        {{5.0, 0.0}, 0.5},
        {{8.0, 0.0}, 0.5}
    };
    provider.gatherers = {
        {{0.0, 0.0}, {10.0, 0.0}, 0.5},
        {{10.0, 0.0}, {0.0, 0.0}, 0.5}
    };
    
    auto events = FindGatherEvents(provider);
    
    REQUIRE(events.size() == 6); // 3 предмета × 2 собирателя
    
    // Проверяем хронологический порядок
    for (size_t i = 1; i < events.size(); ++i) {
        CHECK(events[i].time >= events[i-1].time - 1e-10);
    }
}

// 5. Тест - порядок событий
TEST_CASE("Chronological order") {
    TestProvider provider;
    provider.items = {
        {{1.0, 0.0}, 0.1},
        {{5.0, 0.0}, 0.1},
        {{9.0, 0.0}, 0.1}
    };
    provider.gatherers = {
        {{0.0, 0.0}, {10.0, 0.0}, 0.5}
    };
    
    auto events = FindGatherEvents(provider);
    
    REQUIRE(events.size() == 3);
    CHECK_THAT(events[0].time, WithinAbs(0.1, 1e-10));
    CHECK_THAT(events[1].time, WithinAbs(0.5, 1e-10));
    CHECK_THAT(events[2].time, WithinAbs(0.9, 1e-10));
}

// 6. Тест - предмет на границе радиуса
TEST_CASE("Item at edge of radius") {
    // Расстояние от пути до центра: 2.0
    // Сумма радиусов: 0.5 + 1.5 = 2.0
    // Квадрат расстояния: 4.0
    TestProvider provider;
    provider.items = {{geom::Point2D{5.0, 2.0}, 1.5}};
    provider.gatherers = {{geom::Point2D{0.0, 0.0}, geom::Point2D{10.0, 0.0}, 0.5}};
    
    auto events = FindGatherEvents(provider);
    
    REQUIRE(events.size() == 1);
    CHECK_THAT(events[0].sq_distance, WithinAbs(4.0, 1e-10));
}

// 7. Тест - вертикальное движение
TEST_CASE("Vertical movement") {
    TestProvider provider;
    provider.items = {{geom::Point2D{0.0, 5.0}, 0.5}};
    provider.gatherers = {{geom::Point2D{0.0, 0.0}, geom::Point2D{0.0, 10.0}, 0.5}};
    
    auto events = FindGatherEvents(provider);
    
    REQUIRE(events.size() == 1);
    CHECK_THAT(events[0].time, WithinAbs(0.5, 1e-10));
}

// 8. Тест - проекция вне отрезка
TEST_CASE("Projection outside segment") {
    TestProvider provider;
    provider.items = {{geom::Point2D{15.0, 0.0}, 0.5}}; // После конца пути
    provider.gatherers = {{geom::Point2D{0.0, 0.0}, geom::Point2D{10.0, 0.0}, 0.5}};
    
    auto events = FindGatherEvents(provider);
    REQUIRE(events.empty());

}
