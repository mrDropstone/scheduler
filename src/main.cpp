#include "app.hpp"

int main() {
    App app;
    return 0;

    std::ifstream source("bench/5.json");
    assert(source.is_open());
    json data = json::parse(source);
    Scheduler::Constraints constraints = Scheduler::extract_constraints(data);
    auto timetable = Scheduler::build_timetable(constraints);
    std::ofstream output("result.csv");
    output << timetable.to_csv().dump();
    return 0;
}
