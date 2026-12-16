#pragma once

#include <cassert>
#include <map>
#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"
#include <string>
#include <vector>
#include <optional>
#include "csv.hpp"

using nlohmann::json;

namespace Scheduler {
std::string multiply_string(const std::string& string, int times);

struct Constraints {
    struct Teacher {
        std::string name;
        std::vector<std::vector<int>> unavailability;
    };
    struct Subject {
        std::string name;
        int difficulty;
    };
    using SubjectId = int;
    using TeacherId = int;
    struct Class {
        std::string name;
        std::map<SubjectId, std::vector<TeacherId>> teachers;
        std::map<SubjectId, int> course;
        std::vector<std::vector<std::vector<SubjectId>>> undesired;
        std::vector<std::vector<std::optional<SubjectId>>> preferred;
        int max_daily_difficulty;
        int max_periods;
        int days;

        Class();
        Class(const std::string& name);
    };

    std::vector<Subject> subjects;
    std::vector<Teacher> teachers;
    std::vector<Class> classes;

    json to_json() const;
    int get_subject_id(const std::string& name) const;
};


Constraints extract_constraints(const json& data);

struct Timetable {
    using SubjectId = int;
    using ClassId = int;

    struct Class {
        std::string name;
        std::vector<std::vector<int>> timetable;
    };
    struct Teacher {
        std::string name;
        std::vector<std::vector<std::pair<SubjectId, ClassId>>> timetable;
    };

    std::vector<std::string> subjects;
    std::vector<Class> classes;
    std::vector<Teacher> teachers;

    Timetable();
    Timetable(const CSV& csv);
    CSV to_csv() const;
};

Timetable build_timetable(const Constraints& constraints);
}
