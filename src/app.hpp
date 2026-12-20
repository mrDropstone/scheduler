#include "csv.hpp"
#include <algorithm>
#include "portable-file-dialogs.h"
#include "private/slint_models.h"
#include "scheduler.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include "main.h"
#include <iostream>
#include <tuple>
#include <string_view>
#include <charconv>

int slint_string_to_int(const slint::SharedString& string) {
    std::string_view s = string;
    int value = 0;
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec == std::errc()) {
        return value;
    }
    return 0; // TODO : DO NOT FORGET THIS
}


class App {
private:
    slint::ComponentHandle<MainWindow> ui = MainWindow::create();
    const AppData& app_data = ui->global<AppData>();
    const AppActions& app_actions = ui->global<AppActions>();
    std::shared_ptr<slint::VectorModel<Subject>> subjects_model = std::make_shared<slint::VectorModel<Subject>>();
    std::shared_ptr<slint::VectorModel<slint::SharedString>> subjects_combo_model = std::make_shared<slint::VectorModel<slint::SharedString>>();
    std::shared_ptr<slint::VectorModel<Teacher>> teachers_model = std::make_shared<slint::VectorModel<Teacher>>();
    std::shared_ptr<slint::VectorModel<slint::SharedString>> teachers_combo_model = std::make_shared<slint::VectorModel<slint::SharedString>>();
    std::shared_ptr<slint::VectorModel<Class>> classes_model = std::make_shared<slint::VectorModel<Class>>();
    Timetable timetable_model; 

    Scheduler::Timetable timetable;

public:
    App() {
        timetable_model.classes = std::make_shared<slint::VectorModel<TimetableEntry>>();
        timetable_model.teachers = std::make_shared<slint::VectorModel<TimetableEntry>>();

        app_data.set_subjects(subjects_model);
        app_data.set_subject_combo_box(subjects_combo_model);
        app_data.set_teachers(teachers_model);
        app_data.set_teacher_combo_box(teachers_combo_model);
        app_data.set_classes(classes_model);
        app_data.set_timetable(timetable_model);

        app_actions.on_trigger([this](AppAction action) {
            switch (action) {
                case AppAction::Generate: 
                    generate();
                    break;
                case AppAction::UpdatedSubjects:
                    update_subjects_combo();
                    break;
                case AppAction::UpdatedTeachers:
                    update_teachers_combo();
                    break;
                case AppAction::ExportTimetable: {
                    auto file = select_file();
                    if (file) {
                        export_timetable(timetable, file.value());
                    }
                    break;
                }
                case AppAction::ImportTimetable: {
                    auto file = select_file();
                    if (file) {
                        import_timetable(file.value());
                    }
                    break;
                }
                case AppAction::CreateClass:
                    create_class();
                    break;
            }
        });

        import_constraints("bench/5.json");

        ui->run();
    }
    void generate() {
        auto constraints = get_constraints();
        auto timetable = Scheduler::build_timetable(constraints);
        load_timetable(timetable);
        return;
        std::ofstream output("result.csv");
        output << timetable.to_csv().dump();
        load_timetable(timetable);
    }
    void import_timetable(const std::string& name) {
        load_timetable(Scheduler::Timetable(parse_csv(name)));
    }
    void export_timetable(const Scheduler::Timetable& timetable, const std::string& path) {
        std::ofstream output(path);
        assert(output.is_open());
        output << timetable.to_csv().dump();
    }
    void import_constraints(const std::string& path) {
        std::ifstream source(path);
        assert(source.is_open());
        json data = json::parse(source);
        Scheduler::Constraints constraints = Scheduler::extract_constraints(data);
        load_constraints(constraints);
    }

    std::optional<std::string> select_file() {
        auto selection = pfd::open_file(
            "Выберите файл",
            ".",
            { ".csv" },
            pfd::opt::none
        ).result();

        if (!selection.empty()) {
            return selection[0];
        }
        return {};
    }
    void create_class() {
        Class slint_class;
        slint_class.preferences = std::make_shared<slint::VectorModel<LessonLayout>>();
        slint_class.undesirables = std::make_shared<slint::VectorModel<LessonLayout>>();
        classes_model->push_row(slint_class);
    }

    void update_subjects_combo() {
        subjects_combo_model->clear();
        for (int i = 0; i < app_data.get_subjects()->row_count(); i++) {
            subjects_combo_model->push_row(subjects_model->row_data(i)->name);
        }
    }
    void update_teachers_combo() {
        teachers_combo_model->clear();
        for (int i = 0; i < app_data.get_teachers()->row_count(); i++) {
            teachers_combo_model->push_row(teachers_model->row_data(i)->name);
        }
    }


    void load_timetable(const Scheduler::Timetable& timetable) {
        this->timetable = timetable;
        // TODO : fix this
        //timetable_model.classes = std::make_shared<slint::VectorModel<TimetableEntry>>();
        timetable_model.classes = std::make_shared<slint::VectorModel<TimetableEntry>>();
        for (const auto& [name, schedule] : timetable.classes) {
            TimetableEntry entry;
            entry.name = name;
            entry.timetable = std::make_shared<slint::VectorModel<std::shared_ptr<slint::Model<slint::SharedString>>>>();

            for (const auto& day : schedule) {
                auto day_model = std::make_shared<slint::VectorModel<slint::SharedString>>();
                for (const auto& subject_id : day) {
                    if (subject_id == -1) {
                        day_model->push_row(slint::SharedString(""));
                    } else {
                        day_model->push_row(slint::SharedString(timetable.subjects.at(subject_id)));
                    }
                }
                entry.timetable->push_row(day_model);
            }
            assert(timetable_model.classes != nullptr);
            timetable_model.classes->push_row(std::move(entry));
        }

        timetable_model.teachers = std::make_shared<slint::VectorModel<TimetableEntry>>();
        app_data.set_timetable(timetable_model);

        for (const auto& [name, schedule] : timetable.teachers) {
            TimetableEntry entry;
            entry.name = name;
            entry.timetable = std::make_shared<slint::VectorModel<std::shared_ptr<slint::Model<slint::SharedString>>>>();

            for (const auto& day : schedule) {
                auto day_model = std::make_shared<slint::VectorModel<slint::SharedString>>();
                for (const auto& [subject_id, class_id] : day) {
                    if (subject_id == -1) {
                        day_model->push_row("");
                    } else {
                        day_model->push_row(slint::SharedString(timetable.subjects.at(subject_id) + " - " + timetable.classes.at(class_id).name));
                    }
                }
                entry.timetable->push_row(day_model);
            }
            timetable_model.teachers->push_row(std::move(entry));
        }
    }
    Scheduler::Constraints get_constraints() {
        std::cout << "EMAN" << std::endl;
        Scheduler::Constraints constraints;
        std::ifstream source("bench/5.json");
        assert(source.is_open());
        json data = json::parse(source);

        auto subjects = app_data.get_subjects();
        for (int i = 0; i < subjects->row_count(); i++) {
            Scheduler::Constraints::Subject subject;
            subject.name = subjects->row_data(i)->name;
            subject.difficulty = std::stoi(std::string(subjects->row_data(i)->difficulty));
            constraints.subjects.emplace_back(std::move(subject));
        }
        auto teachers = app_data.get_teachers();
        for (int i = 0; i < teachers->row_count(); i++) {
            Scheduler::Constraints::Teacher teacher;
            teacher.name = teachers->row_data(i)->name;

            // Ignored unavailability for now
            constraints.teachers.emplace_back(std::move(teacher));
            std::cout << teacher.name << std::endl;
        }

        const auto& classes = app_data.get_classes();
        for (int i = 0; i < classes->row_count(); i++) {
            const auto& slint_class = classes->row_data(i); 
            Scheduler::Constraints::Class school_class;
            school_class.name = slint_class->name;
            school_class.days = slint_string_to_int(slint_class->days);
            school_class.max_periods = slint_string_to_int(slint_class->max_periods);
            school_class.max_daily_difficulty = slint_string_to_int(slint_class->max_difficulty);

            /*assert(slint_class->preferences != nullptr);
            school_class.preferences.resize(school_class.days);
            school_class.preferences.at(school_class.days).resize(school_class.max_periods);
            std::cout << "E" << std::endl;

            //assert(slint_class->undesirables != nullptr);
            //school_class.undesirables.resize(school_class.days);
            //school_class.undesirables.at(school_class.days).resize(school_class.max_periods);
            for (int j = 0; j < slint_class->preferences->row_count(); i++) {
                const auto& preference = slint_class->preferences->row_data(i);
                auto it = std::find_if(constraints.subjects.begin(), constraints.subjects.end(), [preference](const Scheduler::Constraints::Subject& subject) {
                    return std::string(preference->subject) == subject.name;
                });
                assert(it != constraints.subjects.end());
                size_t subject_id = std::distance(constraints.subjects.begin(), it);
                school_class.preferences.at(preference->day).at(preference->period).emplace_back(subject_id);
            }*/

            for (int j = 0; j < slint_class->info->row_count(); j++) {
                const auto& info = slint_class->info->row_data(j);
                const std::string subject_name(std::get<1>(*info));
                auto subject_it = std::find_if(constraints.subjects.begin(), constraints.subjects.end(),
                    [subject_name](const Scheduler::Constraints::Subject& subject) {
                        return subject_name == subject.name;
                    }
                );
                assert(subject_it != constraints.subjects.end());
                size_t subject_id = std::distance(constraints.subjects.begin(), subject_it);
                school_class.course[subject_id] = std::get<0>(*info);

                const auto& slint_teachers = std::get<2>(*info);
                std::vector<int> teacher_ids;
                for (int k = 0; k < slint_teachers->row_count(); k++) {
                    std::string teacher_name(*slint_teachers->row_data(k));
                    std::cout << teacher_name << std::endl;
                    auto teacher_it = std::find_if(constraints.teachers.begin(), constraints.teachers.end(),
                        [teacher_name](const Scheduler::Constraints::Teacher& teacher) {
                            return teacher_name == teacher.name;
                        }
                    );
                    assert(teacher_it != constraints.teachers.end());
                    teacher_ids.emplace_back(std::distance(constraints.teachers.begin(), teacher_it));
                }
                school_class.teachers[subject_id] = teacher_ids;
            }
            constraints.classes.emplace_back(std::move(school_class));
        }
        std::cout << constraints.to_json().dump(4) << std::endl;

        return constraints;
    }
    void load_constraints(const Scheduler::Constraints& constraints) {
        classes_model->clear();
        teachers_model->clear();
        subjects_model->clear();
        
        for (auto& subject : constraints.subjects) {
            Subject slint_subject;
            slint_subject.name = subject.name;
            slint_subject.difficulty = std::to_string(subject.difficulty);
            subjects_model->push_back(std::move(slint_subject));
        }

        for (auto& teacher : constraints.teachers) {
            Teacher slint_teacher;
            slint_teacher.name = teacher.name;
            // slint_teacher.unavailability = teacher.unavailability; Ignored for now
            teachers_model->push_back(std::move(slint_teacher));
        }

        for (auto& school_class : constraints.classes) {
            Class slint_class;
            using InfoType = slint::VectorModel<std::tuple<
                int,
                slint::SharedString,
                std::shared_ptr<slint::Model<slint::SharedString>>
            >>;
            auto info_model = std::make_shared<InfoType>();
            slint_class.info = info_model;
            slint_class.name = school_class.name;
            slint_class.days = std::to_string(school_class.days);
            slint_class.max_periods = std::to_string(school_class.max_periods);
            slint_class.max_difficulty = std::to_string(school_class.max_daily_difficulty);

            for (const auto& [subject_id, teacher_ids] : school_class.teachers) {
                auto data = std::make_shared<slint::VectorModel<slint::SharedString>>();
                for (int teacher_id : teacher_ids) {
                    data->push_back(slint::SharedString(constraints.teachers.at(teacher_id).name));
                }

                info_model->push_row(std::tuple<int, slint::SharedString, std::shared_ptr<slint::VectorModel<slint::SharedString>>>(
                    school_class.course.at(subject_id), slint::SharedString(constraints.subjects.at(subject_id).name), data)
                );
            }
            slint_class.preferences = std::make_shared<slint::VectorModel<LessonLayout>>();
            for (const auto& preference : school_class.preferences) {
            }
            slint_class.undesirables = std::make_shared<slint::VectorModel<LessonLayout>>();
            for (const auto& undesirable : school_class.undesirables) {
            }
            classes_model->push_back(std::move(slint_class));
        }
    }
};
