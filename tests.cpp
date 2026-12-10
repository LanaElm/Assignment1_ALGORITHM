#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "Algorithms.h"
#include <random>
#include <set>
#include <tuple>
#include <iostream>
#include <sstream>
using std::vector;

static long long total(const vector<Course>& a) {
    long long sum = 0;
    for (const auto& c : a) sum += c.enrollments;
    return sum;
}
static bool same(const Course& a, const Course& b) {
    return std::tie(a.id, a.start, a.finish, a.enrollments) ==
           std::tie(b.id, b.start, b.finish, b.enrollments);
}
static bool original(const vector<Course>& input, const Course& c) {
    for (const auto& x : input) if (same(x, c)) return true;
    return false;
}
static void checkSelection(const vector<Course>& input, const vector<Course>& result) {
    std::set<std::string> ids;
    for (std::size_t i = 0; i < result.size(); ++i) {
        CHECK(original(input, result[i]));
        CHECK(ids.insert(result[i].id).second);
        if (i) CHECK(result[i-1].finish <= result[i].start);
    }
}
static void verify(const vector<Course>& input) {
    auto sorted = input;
    mergeSort(sorted);
    REQUIRE(sorted.size() == input.size());
    std::set<std::string> sortedIds;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        CHECK(original(input, sorted[i]));
        CHECK(sortedIds.insert(sorted[i].id).second);
        if (i) CHECK(std::tie(sorted[i-1].finish, sorted[i-1].start, sorted[i-1].id) <
                     std::tie(sorted[i].finish, sorted[i].start, sorted[i].id));
    }
    auto count = selectCourses(sorted);
    auto dp = selectCoursesDP(sorted);
    auto rooms = allocateClassrooms(input);
    checkSelection(input, count);
    checkSelection(input, dp);
    std::set<std::string> ids;
    for (const auto& room : rooms) {
        CHECK(!room.empty());
        checkSelection(input, room);
        for (const auto& c : room) CHECK(ids.insert(c.id).second);
    }
    CHECK(ids.size() == input.size());
    if (input.size() <= 5) {
        CHECK(count.size() == optimalCountExhaustive(input));
        CHECK(total(dp) == optimalEnrollmentsExhaustive(input));
        CHECK(rooms.size() == minClassroomsExhaustive(input));
    }
}
TEST_CASE("Empty and single course") {
    verify({});
    verify({{"A", 540, 600, 3000000000LL}});
}
TEST_CASE("Touching endpoints and different objectives") {
    vector<Course> a{{"Algorithms",540,600,4},{"Databases",600,660,4},{"Operating_Systems",540,660,11}};
    verify(a);
    mergeSort(a);
    CHECK(selectCourses(a).size() == 2);
    CHECK(total(selectCoursesDP(a)) == 11);
    CHECK(allocateClassrooms(a).size() == 2);
}
TEST_CASE("All overlap and exact ties") {
    vector<Course> a{{"Z",540,600,5},{"A",540,600,5},{"M",550,590,7}};
    verify(a);
    CHECK(allocateClassrooms(a).size() == 3);
    vector<Course> b{{"Databases",540,600,5},{"Algorithms",540,600,5},{"Operating_Systems",600,660,2}};
    verify(b);
    mergeSort(b);
    auto count = selectCourses(b);
    auto dp = selectCoursesDP(b);
    REQUIRE(count.size() == 2);
    REQUIRE(dp.size() == 2);
    CHECK(count[0].id == "Algorithms");
    CHECK(dp[0].id == "Algorithms");
    auto rooms = allocateClassrooms(b);
    REQUIRE(rooms.size() == 2);
    REQUIRE(rooms[0].size() == 2);
    CHECK(rooms[0][1].id == "Operating_Systems");
}
TEST_CASE("Unsorted input, equal ends, equal starts and room reuse") {
    vector<Course> a{{"E",620,660,5},{"D",600,620,4},{"B",540,600,8},{"C",550,580,1},{"A",530,600,7}};
    verify(a);
    auto rooms = allocateClassrooms(a);
    REQUIRE(rooms.size() == 3);
    REQUIRE(rooms[2].size() == 2);
    CHECK(rooms[2][1].id == "D"); // Earliest free finish, not smallest room number.
    REQUIRE(rooms[0].size() == 2);
    CHECK(rooms[0][1].id == "E"); // Earliest finish tie uses smallest room number.
}
TEST_CASE("Nonadjacent compatible predecessor regression") {
    vector<Course> a{{"C",560,600,10},{"B",550,580,1},{"A",540,560,6}};
    verify(a);
    mergeSort(a);
    auto dp = selectCoursesDP(a);
    REQUIRE(dp.size() == 2);
    CHECK(dp[0].id == "A");
    CHECK(dp[1].id == "C");
    CHECK(total(dp) == 16);
}
TEST_CASE("DP tie excludes current course even with fewer courses") {
    vector<Course> a{{"Long",540,600,10},{"Short1",550,580,5},{"Short2",580,610,5}};
    verify(a);
    mergeSort(a);
    auto dp = selectCoursesDP(a);
    REQUIRE(dp.size() == 1);
    CHECK(dp[0].id == "Long");
}
TEST_CASE("Large enrollment sum") {
    vector<Course> a{{"A",540,600,3000000000LL},{"B",600,660,4000000000LL}};
    verify(a);
    mergeSort(a);
    CHECK(total(selectCoursesDP(a)) == 7000000000LL);
}
TEST_CASE("Reproducible random cases compared with independent exhaustive search") {
    std::mt19937 rng(20261210);
    for (int t = 0; t < 600; ++t) {
        vector<Course> a;
        int n = t % 6;
        for (int i = 0; i < n; ++i) {
            int start = 480 + 10 * (rng() % 13);
            int finish = start + 10 * (1 + rng() % 6);
            a.push_back({"C" + std::to_string(i),start,finish,1 + static_cast<long long>(rng() % 100)});
        }
        INFO("seed=20261210, trial=" << t);
        std::ostringstream inputText;
        inputText << a.size() << '\n';
        for (const auto& c : a) inputText << c.id << ' ' << c.start << ' ' << c.finish << ' ' << c.enrollments << '\n';
        INFO(inputText.str());
        verify(a);
    }
}
TEST_CASE("Larger inputs only validate feasibility and preservation") {
    std::mt19937 rng(20261211);
    for (int n : {6, 25, 100}) {
        vector<Course> a;
        for (int i = 0; i < n; ++i) {
            int start = 480 + 10 * (rng() % 61);
            a.push_back({"C" + std::to_string(i),start,start + 10 * (1 + static_cast<int>(rng() % 6)),1 + static_cast<long long>(rng() % 100)});
        }
        verify(a);
    }
}
