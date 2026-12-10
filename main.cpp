#include "Algorithms.h"
#include <iostream>
using std::vector;
void printCourse(const Course& c) {
    std::cout << c.id << ' ' << c.start << ' ' << c.finish << ' ' << c.enrollments << '\n';
}
void printSelection(const char* title, const vector<Course>& courses) {
    long long total = 0;
    for (const Course& c : courses) total += c.enrollments;
    std::cout << title << '\n' << courses.size() << ' ' << total << '\n';
    for (const Course& c : courses) printCourse(c);
}
int main() {
    std::size_t n;
    if (!(std::cin >> n)) return 0;
    vector<Course> original(n);
    for (Course& c : original) std::cin >> c.id >> c.start >> c.finish >> c.enrollments;
    vector<Course> sorted = original;
    mergeSort(sorted);
    auto count = selectCourses(sorted);
    auto rooms = allocateClassrooms(original);
    auto enrollments = selectCoursesDP(sorted);
    printSelection("COUNT", count);
    std::cout << "ROOMS\n" << rooms.size() << '\n';
    for (std::size_t i = 0; i < rooms.size(); ++i)
        for (const Course& c : rooms[i]) {
            std::cout << i + 1 << ' ';
            printCourse(c);
        }
    printSelection("ENROLLMENTS", enrollments);
}
