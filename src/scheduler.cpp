#include <algorithm>
#include <fstream>
#include <cassert>
#include <iterator>
#include <map>
#include <iostream>
#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"
#include <string>
#include <utility>
#include <vector>
#include "ortools/sat/cp_model.h"
#include "ortools/sat/cp_model_solver.h"
#include "csv.hpp"
#include "scheduler.hpp"
#include "utils.hpp"

using nlohmann::json;

namespace Scheduler {
Constraints::Class::Class(const std::string& name) : name(name) {}
Constraints::Class::Class() {}

json Constraints::to_json() const {
    json result;
    result = json::object();
    result = std::map<std::string, std::map<std::string, std::vector<std::vector<int>>>>();
    auto& json_subjects_ref = result["subjects"];
    for (auto& subject : subjects) {
        json_subjects_ref[subject.name] = json::object();
        json_subjects_ref[subject.name]["difficulty"] = subject.difficulty;
    }

    auto& json_teachers_ref = result["teachers"];
    for (auto& teacher : teachers) {
        json_teachers_ref[teacher.name] = json::object();
        json_teachers_ref[teacher.name]["unavailability"] = teacher.unavailability;
    }
    result["classes"] = json::object();
    auto& json_classes_ref = result["classes"];
    for (auto& school_class : classes) {
        auto& json_school_class_ref = json_classes_ref[school_class.name];
        json_school_class_ref["max_periods"] = school_class.max_periods;
        json_school_class_ref["undesirables"] = school_class.undesirables;
        json_school_class_ref["days"] = school_class.days;
        std::map<std::string, std::vector<std::string>> subject_teachers;
        for (auto& [subject_id, teacher_ids] : school_class.teachers) {
            std::vector<std::string> teacher_names;
            for (int teacher_id : teacher_ids) {
                teacher_names.emplace_back(teachers.at(teacher_id).name);
            }
            subject_teachers[subjects.at(subject_id).name] = teacher_names;
        }
        json_school_class_ref["teachers"] = subject_teachers;
        std::map<std::string, int> course;
        for (auto& [subject_id, lessons] : school_class.course) {
            course[subjects.at(subject_id).name] = lessons;
        }
        json_school_class_ref["course"] = course;
    }
    return result;
}
int Constraints::get_subject_id(const std::string& name) const {
    return std::distance(subjects.begin(), std::find_if(subjects.begin(), subjects.end(), [name](const Subject& subject) {
            return name == subject.name;
        }
    ));
}

// For debugging
Constraints extract_constraints(const json& data) {
    Constraints constraints;
    assert(data.contains("teachers"));
    assert(data.contains("difficulties"));
    assert(data.contains("classes"));

    for (auto& [teacher, teacher_constraints] : data["teachers"].items()) {
        assert(teacher_constraints["unavailability"].is_array());
        std::vector<std::vector<int>> unavailability;
        for (auto& day : teacher_constraints["unavailability"]) {
            assert(day.is_array());
            unavailability.emplace_back(day.get<std::vector<int>>());
        }
        constraints.teachers.emplace_back(Constraints::Teacher(teacher, std::move(unavailability)));
    }

    for (auto& [subject, difficulty] : data["difficulties"].items()) {
        constraints.subjects.emplace_back(Constraints::Subject(subject, difficulty));
    }

    for (const auto& [class_name, config] : data["classes"].items()) {
        assert(config.contains("course"));
        assert(config.contains("teachers"));
        assert(config.contains("max_periods"));
        assert(config.contains("days"));
        assert(config.contains("max_daily_difficulty"));
        assert(config.contains("undesirables"));
        assert(config.contains("preferences"));

        assert(config["undesirables"].is_array());
        assert(config["preferences"].is_array());
        assert(config["teachers"].is_object());

        constraints.classes.emplace_back(Constraints::Class(class_name));
        constraints.classes.back().max_periods = config["max_periods"];
        constraints.classes.back().days = config["days"];
        constraints.classes.back().max_daily_difficulty = config["max_daily_difficulty"];

        for (auto& day : config["undesirables"]) {
            constraints.classes.back().undesirables.emplace_back(std::vector<std::vector<int>>());
            for (auto& period : day) {
                std::vector<Constraints::SubjectId> subjects;
                for (auto& subject_name : period) {
                    Constraints::SubjectId subject_id = constraints.get_subject_id(subject_name);
                    subjects.emplace_back(subject_id);
                }
                constraints.classes.back().undesirables.back().emplace_back(subjects);
            }
        }

        for (auto& day : config["preferences"]) {
            constraints.classes.back().preferences.emplace_back(std::vector<std::vector<int>>());
            assert(day.is_array());
            for (auto period : day) {
                if (period.is_string()) {
                    auto subject_name = period.get<std::string>();
                    Constraints::SubjectId subject_id = constraints.get_subject_id(subject_name);
                    constraints.classes.back().preferences.back().emplace_back(std::vector<int>(subject_id));
                } else if (period.is_null()) {
                    constraints.classes.back().preferences.back().emplace_back();
                } else {
                    assert("Fumble town!!");
                }
            }
        }

        for (auto& [subject_name, teachers] : config["teachers"].items()) {
            Constraints::SubjectId subject_id = std::distance(constraints.subjects.begin(), std::find_if(constraints.subjects.begin(), constraints.subjects.end(), [subject_name](const Constraints::Subject& subject) {
                return subject_name == subject.name;
            }));
            std::vector<Constraints::TeacherId> teacher_ids;
            for (int i = 0; i < teachers.size(); i++) {
                auto teacher_name = teachers.at(i).get<std::string>();
                teacher_ids.emplace_back(std::distance(constraints.teachers.begin(), std::find_if(constraints.teachers.begin(), constraints.teachers.end(), [teacher_name](const Constraints::Teacher& teacher) {
                    return teacher.name == teacher_name;
                })));
            }
            constraints.classes.back().teachers.emplace(subject_id,  teacher_ids);
        }
        for (const auto& [subject_name, load] : config["course"].items()) {
            Constraints::SubjectId subject_id = constraints.get_subject_id(subject_name);
            constraints.classes.back().course.emplace(subject_id, load);
        }
    }
    return constraints;
}


const std::vector<std::string> kDays = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday"};

Timetable::Timetable() {}
Timetable::Timetable(const CSV& csv) {
    // TODO : this
    for (int row = 0; row < csv.size_y(); row++) {
        auto it = std::find(kDays.begin(), kDays.end(), csv.at(1, row));
        if (it == kDays.end()) {
            continue;
        }
        int day = std::distance(kDays.begin(), it);

        const std::string& class_name = csv.at(0, row);
        auto class_it = std::find_if(classes.begin(), classes.end(), [class_name](const Timetable::Class& school_class) {
            return class_name == school_class.name;
        });

        if (class_it == classes.end()) {
            classes.emplace_back();
            class_it = --classes.end();
        }
        class_it->name = class_name;
        class_it->timetable.resize(day + 1);
        int period = std::stoi(csv.at(2, row));
        class_it->timetable.at(day).resize(period + 1);
        auto subject_it = std::find(subjects.begin(), subjects.end(), csv.at(3, row));
        if (subject_it == subjects.end()) {
            subjects.emplace_back(csv.at(3, row));
            subject_it = --subjects.end();
        }
        class_it->timetable.at(day).at(period) = std::distance(subjects.begin(), subject_it);

        continue;
        std::vector<std::string_view> views = slice_by(csv.at(4, row).c_str(), ';');
        for (auto teacher_name : views) {
            auto teacher_it = std::find_if(teachers.begin(), teachers.end(), [teacher_name](const Teacher& teacher) {
                return teacher_name == teacher.name;
            });
            if (teacher_it == teachers.end()) {
                teachers.emplace_back(Teacher{std::string(teacher_name)});
                teacher_it = --teachers.end();
            }
        }
    }
}


CSV Timetable::to_csv() const {
    CSV csv;
    csv.resize(4, 0);
    for (const auto& school_class : classes) {
        for (int day_id = 0; day_id < school_class.timetable.size(); day_id++) {
            for (int lesson_id = 0; lesson_id < school_class.timetable.at(day_id).size(); lesson_id++) {
                int subject_id = school_class.timetable.at(day_id).at(lesson_id);
                if (subject_id == -1) {
                    continue;
                }
                csv.add_row();
                csv.at(0, csv.size_y() - 1) = school_class.name;
                csv.at(1, csv.size_y() - 1) = kDays.at(day_id);
                csv.at(2, csv.size_y() - 1) = std::to_string(lesson_id);
                csv.at(3, csv.size_y() - 1) = subjects.at(subject_id);
            }
        }
    }
    return csv;
}


Timetable import_timetable(const std::string& name) {
    return Scheduler::Timetable(parse_csv(name));
}
void export_timetable(const Scheduler::Timetable& timetable, const std::string& path) {
    std::ofstream output(path);
    assert(output.is_open());
    output << timetable.to_csv().dump();
}
Constraints import_constraints(const std::string& path) {
    std::ifstream source(path);
    assert(source.is_open());
    json data = json::parse(source);
    return Scheduler::extract_constraints(data);
}
void export_constraints(const Constraints& constraints, const std::string& path) {
    std::ofstream output(path);
    assert(output.is_open());
    output << constraints.to_json().dump(4);
}




namespace sat = operations_research::sat;


// This is the biggest nonsense I've ever written but it works for now
Timetable build_timetable(const Constraints& constraints) {
    int max_days = 0;
    int max_periods = 0;
    for (auto& school_class : constraints.classes) {
        max_periods = std::max(max_periods, school_class.max_periods);
        max_days = std::max(max_days, school_class.days);
    }

    using TimeSlot = std::vector<std::vector<sat::BoolVar>>;
    struct Lesson {
        TimeSlot timeslot;
        std::vector<sat::BoolVar> day_table;
        int subject_id;
    };
    struct Teacher {
        std::vector<std::vector<std::vector<sat::BoolVar>>> booking;
    };

    sat::CpModelBuilder cp_model;
    std::vector<std::vector<Lesson>> lessons;
    std::vector<Teacher> teacher_booking;
    std::vector<sat::LinearExpr> soft_constraints;

    auto gen_timeslot = [&cp_model](int days, int periods) {
        std::vector<sat::BoolVar> exactly_one;
        TimeSlot timeslot;
        timeslot.reserve(days);
        for (int day = 0; day < days; day++) {
            timeslot.emplace_back();
            timeslot.back().reserve(periods);
            for (int period = 0; period < periods; period++) {
                auto var = cp_model.NewBoolVar();
                exactly_one.emplace_back(var);
                timeslot.back().emplace_back(var);
            }
        }
        return timeslot;
    };


    // Generate teacher timeslots
    for (auto& teacher : constraints.teachers) {
        teacher_booking.emplace_back(Teacher(std::vector<std::vector<std::vector<sat::BoolVar>>>(max_days, std::vector<std::vector<sat::BoolVar>>(max_periods, std::vector<sat::BoolVar>()))));
    }

    for (auto& school_class : constraints.classes) {
        lessons.emplace_back();

        int lessons_per_week = 0;
        for (auto& [subject_id, lessons] : school_class.course) {
            lessons_per_week += lessons;
        }
        //int max_periods = school_class.max_periods;
        int periods_mean = lessons_per_week / school_class.max_periods;
        // Make lessons
        for (auto& [subject_id, weekly_lessons] : school_class.course) {
            for (int i = 0; i < weekly_lessons; i++) {
                // Create slot takble
                std::vector<sat::BoolVar> exactly_one;
                TimeSlot timeslot(school_class.days, std::vector<sat::BoolVar>());
                std::vector<sat::BoolVar> day_table;
                for (int day = 0; day < school_class.days; day++) {
                    for (int period = 0; period < school_class.max_periods; period++) {
                        auto& teacher_ids = school_class.teachers.at(subject_id);
                        bool is_unavailable = false;
                        /*for (auto& teacher_id : teacher_ids) {
                            auto& unavailability = constraints.teachers.at(teacher_id).unavailability.at(day);
                            if (std::find(unavailability.begin(), unavailability.end(), period) != unavailability.end()) {
                                is_unavailable = true;
                                break;
                            }
                        }*/
                        if (is_unavailable) {
                            timeslot.at(day).emplace_back(cp_model.FalseVar());
                            exactly_one.emplace_back(cp_model.FalseVar());
                            continue;
                        }
                        auto var = cp_model.NewBoolVar();
                        exactly_one.emplace_back(var);
                        timeslot.at(day).emplace_back(var);
                        for (auto& teacher_id : teacher_ids) {
                            teacher_booking.at(teacher_id).booking.at(day).at(period).emplace_back(var);
                        }
                        continue;
                        // Undesired
                        auto& undesirables = school_class.undesirables.at(day).at(period);
                        if (std::find(undesirables.begin(), undesirables.end(), subject_id) != undesirables.end()) {
                            soft_constraints.emplace_back(50 * var);
                        }
                        // Preferred
                        auto preferences = school_class.preferences.at(day).at(period);
                        if (std::find(preferences.begin(), preferences.end(), subject_id) != preferences.end()) {
                            soft_constraints.emplace_back(-50 * var);
                        }
                    }
                    auto var = cp_model.NewBoolVar();
                    day_table.emplace_back(var);
                    cp_model.AddEquality(var, sat::LinearExpr::Sum(timeslot.back()));
                }
                cp_model.AddExactlyOne(exactly_one);
                lessons.back().emplace_back(Lesson(std::move(timeslot), std::move(day_table), subject_id));
            }
        }
        // Prevent class double-booking
        for (int day_index = 0; day_index < school_class.days; day_index++) {
            for (int period_index = 0; period_index < school_class.max_periods; period_index++) {
                std::vector<sat::BoolVar> at_most_one_lesson; // To prevent two classes having two lessons at the same time.
                for (auto& lesson : lessons.back()) {
                    at_most_one_lesson.emplace_back(lesson.timeslot.at(day_index).at(period_index));
                }
                cp_model.AddAtMostOne(at_most_one_lesson);
            }
        }

        // Prevent gaps between lessons for students
        for (int day_index = 0; day_index < school_class.days; day_index++) {
            std::vector<sat::BoolVar> lesson_map;
            for (int i = 0; i < school_class.max_periods; i++) {
                lesson_map.emplace_back(cp_model.NewBoolVar());
            }
            for (int period_index = 0; period_index < school_class.max_periods; period_index++) {
                std::vector<sat::BoolVar> slot_vars;
                for (auto& subject : lessons.back()) {
                    slot_vars.emplace_back(subject.timeslot.at(day_index).at(period_index));
                }
                cp_model.AddEquality(lesson_map.at(period_index), sat::LinearExpr::Sum(slot_vars));
                if (period_index >= periods_mean) {
                    for (int i = 0; i < period_index + periods_mean + 1; i++) {
                        soft_constraints.emplace_back(lesson_map.at(period_index));
                    }
                }
            }
            for (int period_index = school_class.max_periods - 1; period_index > 0; period_index--) {
                cp_model.AddImplication(lesson_map.at(period_index), lesson_map.at(period_index - 1));
            }
        }

        // Ensure first lesson is always present
        for (int day_index = 0; day_index < school_class.days; day_index++) {
            std::vector<sat::BoolVar> first_period;
            for (auto& lesson : lessons.back()) {
                first_period.emplace_back(lesson.timeslot.at(day_index).front());
            }
            cp_model.AddExactlyOne(first_period);
        }

        // max daily difficulty limit
        for (int day = 0; day < school_class.days; day++) {
            std::vector<sat::LinearExpr> difficulty;
            for (auto& lesson : lessons.back()) {
                difficulty.emplace_back(constraints.subjects.at(lesson.subject_id).difficulty * lesson.day_table.at(day));
            }
        }
    }
    // Prevent teacher double-booking
    for (auto& teacher : teacher_booking) {
        for (int day_index = 0; day_index < max_days; day_index++) {
            for (int period_index = 0; period_index < max_periods; period_index++) {
                cp_model.AddAtMostOne(teacher.booking.at(day_index).at(period_index));
            }
        }
    }

    sat::LinearExpr soft_constraints_sum = 0;
    for (auto& constraint : soft_constraints) {
        soft_constraints_sum += constraint;
    }
    cp_model.Minimize(soft_constraints_sum);
    auto response = sat::Solve(cp_model.Build());
    if (response.status() == sat::CpSolverStatus::OPTIMAL) {
        std::cout << "Optimal" << "\n";
    } else if (response.status() == sat::CpSolverStatus::FEASIBLE) {
        std::cout << "Feasible" << "\n";
    } else if (response.status() == sat::CpSolverStatus::INFEASIBLE) {
        std::cout << "Infeasible" << "\n";
        return Timetable();
    } else {
        std::cout << "Other" << "\n";
        return Timetable();
    }

    //std::cout << sat::SolutionIntegerValue(response, soft_constraints_sum);

    Timetable timetable;
    for (auto& subject : constraints.subjects) {
        timetable.subjects.emplace_back(subject.name);
    }
    for (auto& teacher : constraints.subjects) {
        timetable.teachers.emplace_back(teacher.name, std::vector<std::vector<std::pair<int, int>>>(max_days,
            std::vector<std::pair<int, int>>(max_periods, std::pair<int, int>(-1, -1))
        ));
    }

    for (int class_id = 0; class_id < constraints.classes.size(); class_id++) {
        const Constraints::Class& school_class = constraints.classes.at(class_id);
        int max_periods = school_class.max_periods;
        int days = school_class.days;
        timetable.classes.emplace_back(school_class.name, std::vector<std::vector<int>>(days, std::vector<int>(max_periods, -1)));
        int lesson_index = 0;
        for (auto& [subject_id, weekly_lessons] : school_class.course) {
            for (int i = 0; i < weekly_lessons; i++) {
                for (int day_index = 0; day_index < days; day_index++) {
                    bool found_timeslot = false;
                    for (int period_index = 0; period_index < max_periods; period_index++) {
                        if (sat::SolutionBooleanValue(response, lessons.at(class_id).at(lesson_index).timeslot.at(day_index).at(period_index))) {
                            timetable.classes.at(class_id).timetable.at(day_index).at(period_index) = subject_id;

                            for (const auto& teacher_id : school_class.teachers.at(subject_id)) {
                                timetable.teachers.at(teacher_id).timetable.at(day_index).at(period_index) =
                                    std::pair<int, int>(subject_id, class_id);
                            }
                            found_timeslot = true;
                            break;
                        }
                    }
                    if (found_timeslot) {
                        break;
                    }
                }
                lesson_index++;
            }
        }
    }
    return timetable;
}
}
