#include "scheduler.hpp"
#include <fstream>
#include "main.h"
#include <iostream>
#include <tuple>

int main() {
    std::ifstream source("bench/5.json");
    assert(source.is_open());
    json data = json::parse(source);
    auto constraints = Scheduler::extract_constraints(data);
    auto timetable = Scheduler::build_timetable(constraints);
    //std::cout << timetable.to_csv().dump() << std::endl;
    std::ofstream output("result.csv");
    output << timetable.to_csv().dump();


    auto ui = MainWindow::create();
    const auto& actions = ui->global<AppActions>();
    const auto& app_data = ui->global<AppData>();
    auto subjects_model = std::make_shared<slint::VectorModel<Subject>>();
    app_data.set_subjects(subjects_model);
    auto teachers_model = std::make_shared<slint::VectorModel<Teacher>>();
    app_data.set_teachers(teachers_model);
    auto classes_model = std::make_shared<slint::VectorModel<Class>>();
    app_data.set_classes(classes_model);

    Timetable timetable_model;
    timetable_model.classes = std::make_shared<slint::VectorModel<TimetableEntry>>();

    app_data.set_timetable(timetable_model);
    for (auto& [name, schedule] : timetable.classes) {
        TimetableEntry entry;
        entry.name = name;
        entry.timetable = std::make_shared<slint::VectorModel<std::shared_ptr<slint::Model<slint::SharedString>>>>();

        for (const auto& day : schedule) {
            auto day_model = std::make_shared<slint::VectorModel<slint::SharedString>>();
            for (const auto& period : day) {
                day_model->push_row(slint::SharedString(period));
            }
            entry.timetable->push_row(day_model);
        }
        timetable_model.classes->push_row(std::move(entry));
    }

    ui->run();
    return 0;
}
