#include "scheduler.hpp"
#include <fstream>
#include <string>
#include "main.h"
#include <iostream>
#include <tuple>


class App {
private:
    slint::ComponentHandle<MainWindow> ui = MainWindow::create();
    const AppData& app_data = ui->global<AppData>();
    const AppActions& app_actions = ui->global<AppActions>();
    std::shared_ptr<slint::VectorModel<Subject>> subjects_model = std::make_shared<slint::VectorModel<Subject>>();
    std::shared_ptr<slint::VectorModel<Teacher>> teachers_model = std::make_shared<slint::VectorModel<Teacher>>();
    std::shared_ptr<slint::VectorModel<Class>> classes_model = std::make_shared<slint::VectorModel<Class>>();
    Timetable timetable_model; 

public:
    App() {
        timetable_model.classes = std::make_shared<slint::VectorModel<TimetableEntry>>();
        timetable_model.teachers = std::make_shared<slint::VectorModel<TimetableEntry>>();
        app_data.set_subjects(subjects_model);
        app_data.set_teachers(teachers_model);
        app_data.set_classes(classes_model);
        app_data.set_timetable(timetable_model);

        app_actions.on_trigger([this](AppAction action) {
            generate();
        });

        ui->run();
    }
    void generate() {
        auto constraints = extract_constraints();
        std::cout << constraints.to_json().dump(4);
        auto timetable = Scheduler::build_timetable(constraints);
        std::ofstream output("result.csv");
        output << timetable.to_csv().dump();

        return;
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
    }
    Scheduler::Constraints extract_constraints() {
        Scheduler::Constraints constraints;

        auto subjects = app_data.get_subjects();
        for (int i = 0; i < subjects->row_count(); i++) {
            Scheduler::Constraints::Subject subject;
            subject.name = subjects->row_data(i)->name;
            subject.difficulty = std::stoi(std::string(subjects->row_data(i)->difficulty));
            constraints.subjects.emplace_back(subject);
        }
        auto teachers = app_data.get_teachers();
        for (int i = 0; i < teachers->row_count(); i++) {
            Scheduler::Constraints::Teacher teacher;
            teacher.name = teachers->row_data(i)->name;
            // Ignored for now
        }

        auto classes = app_data.get_classes();
        for (int i = 0; i < classes->row_count(); i++) {
            Scheduler::Constraints::Class school_class;
            school_class.name = classes->row_data(i)->name;
        }
        /*const auto& classes = app_data.get_classes();
        for (int i = 0; i < classes->size(); i++) {}
            
        }*/
        return constraints;
    }
};


int main() {
    App app;
    return 0;
}
