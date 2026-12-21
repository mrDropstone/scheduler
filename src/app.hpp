#include "private/slint_models.h"
#include "scheduler.hpp"
#include <cassert>
#include <memory>
#include <string>
#include "main.h"

int slint_string_to_int(const slint::SharedString& string);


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
    App();
    void generate();
    void import_timetable(const std::string& name);
    void export_timetable(const Scheduler::Timetable& timetable, const std::string& path);
    void import_constraints(const std::string& path);

    std::optional<std::string> select_file();
    void create_class();

    void update_subjects_combo();
    void update_teachers_combo();


    void load_timetable(const Scheduler::Timetable& timetable);
    Scheduler::Constraints get_constraints();
    void load_constraints(const Scheduler::Constraints& constraints);
};
