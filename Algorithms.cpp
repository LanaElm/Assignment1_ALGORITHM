#include "Algorithms.h"
#include <algorithm>
#include <limits>
#include <utility>
using std::vector;
using std::size_t;

namespace {
bool before(const Course& a, const Course& b, bool byStart) {
    if (byStart) {
        if (a.start != b.start) return a.start < b.start;
        if (a.finish != b.finish) return a.finish < b.finish;
    } else {
        if (a.finish != b.finish) return a.finish < b.finish;
        if (a.start != b.start) return a.start < b.start;
    }
    return a.id < b.id;
}

// Sort the half-open range [left, right) using one shared buffer.
void mergeRange(vector<Course>& a, vector<Course>& buffer,
                size_t left, size_t right, bool byStart) {
    if (right - left <= 1) return;
    size_t mid = left + (right - left) / 2;
    mergeRange(a, buffer, left, mid, byStart);
    mergeRange(a, buffer, mid, right, byStart);
    size_t i = left, j = mid, k = left;
    while (i < mid && j < right) {
        if (before(a[j], a[i], byStart)) buffer[k++] = std::move(a[j++]);
        else buffer[k++] = std::move(a[i++]);
    }
    while (i < mid) buffer[k++] = std::move(a[i++]);
    while (j < right) buffer[k++] = std::move(a[j++]);
    for (k = left; k < right; ++k) a[k] = std::move(buffer[k]);
}
void sortCourses(vector<Course>& a, bool byStart) {
    vector<Course> buffer(a.size());
    mergeRange(a, buffer, 0, a.size(), byStart);
}
bool overlaps(const Course& a, const Course& b) {
    return a.start < b.finish && b.start < a.finish;
}
bool validSubset(const vector<Course>& a, size_t mask) {
    for (size_t i = 0; i < a.size(); ++i) {
        if (!(mask & (size_t{1} << i))) continue;
        for (size_t j = i + 1; j < a.size(); ++j)
            if ((mask & (size_t{1} << j)) && overlaps(a[i], a[j])) return false;
    }
    return true;
}
// Enumerate partitions, ignoring permutations of classroom labels.
void partitions(const vector<Course>& a, size_t i, vector<vector<size_t>>& rooms,
                size_t& best) {
    if (i == a.size()) {
        best = std::min(best, rooms.size());
        return;
    }
    for (size_t r = 0; r < rooms.size(); ++r) {
        bool valid = true;
        for (size_t j : rooms[r]) if (overlaps(a[i], a[j])) { valid = false; break; }
        if (valid) {
            rooms[r].push_back(i);
            partitions(a, i + 1, rooms, best);
            rooms[r].pop_back();
        }
    }
    rooms.push_back({i});
    partitions(a, i + 1, rooms, best);
    rooms.pop_back();
}
}

void mergeSort(vector<Course>& courses) { sortCourses(courses, false); }

vector<Course> selectCourses(const vector<Course>& sortedCourses) {
    vector<Course> result;
    for (const Course& c : sortedCourses)
        if (result.empty() || result.back().finish <= c.start) result.push_back(c);
    return result;
}

vector<vector<Course>> allocateClassrooms(const vector<Course>& courses) {
    vector<Course> sorted = courses;
    sortCourses(sorted, true);
    vector<vector<Course>> rooms;
    for (const Course& c : sorted) {
        size_t best = rooms.size();
        for (size_t r = 0; r < rooms.size(); ++r) {
            int last = rooms[r].back().finish;
            if (last <= c.start && (best == rooms.size() || last < rooms[best].back().finish))
                best = r;
        }
        if (best == rooms.size()) rooms.push_back({});
        rooms[best].push_back(c);
    }
    return rooms;
}

vector<Course> selectCoursesDP(const vector<Course>& sortedCourses) {
    size_t n = sortedCourses.size();
    // prev[j] is the number of courses in the compatible prefix, or zero.
    vector<size_t> prev(n, 0);
    vector<long long> dp(n + 1, 0);
    for (size_t j = 0; j < n; ++j) {
        for (size_t k = j; k > 0; --k) {
            if (sortedCourses[k - 1].finish <= sortedCourses[j].start) {
                prev[j] = k;
                break;
            }
        }
        dp[j + 1] = std::max(dp[j], sortedCourses[j].enrollments + dp[prev[j]]);
    }
    vector<Course> result;
    size_t k = n;
    while (k > 0) {
        size_t j = k - 1;
        if (sortedCourses[j].enrollments + dp[prev[j]] > dp[j]) {
            result.push_back(sortedCourses[j]);
            k = prev[j];
        } else --k; // Exclude the current course on a tie.
    }
    std::reverse(result.begin(), result.end());
    return result;
}

size_t optimalCountExhaustive(const vector<Course>& courses) {
    size_t best = 0;
    for (size_t mask = 0; mask < (size_t{1} << courses.size()); ++mask) {
        if (!validSubset(courses, mask)) continue;
        size_t count = 0;
        for (size_t i = 0; i < courses.size(); ++i) if (mask & (size_t{1} << i)) ++count;
        best = std::max(best, count);
    }
    return best;
}
long long optimalEnrollmentsExhaustive(const vector<Course>& courses) {
    long long best = 0;
    for (size_t mask = 0; mask < (size_t{1} << courses.size()); ++mask) {
        if (!validSubset(courses, mask)) continue;
        long long sum = 0;
        for (size_t i = 0; i < courses.size(); ++i) if (mask & (size_t{1} << i)) sum += courses[i].enrollments;
        best = std::max(best, sum);
    }
    return best;
}
size_t minClassroomsExhaustive(const vector<Course>& courses) {
    vector<vector<size_t>> rooms;
    rooms.reserve(courses.size());
    size_t best = courses.size();
    partitions(courses, 0, rooms, best);
    return best;
}
