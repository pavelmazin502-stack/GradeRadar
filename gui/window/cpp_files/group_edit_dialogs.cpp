#include "group_edit_dialogs.hpp"

#include "grade_tables.hpp"
#include "group_actions.hpp"
#include "storage.hpp"
#include <filesystem>
#include <stdexcept>
#include <system_error>
#include "student_dialogs.hpp"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <cstddef>
#include <exception>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

static bool checkNameField(QLineEdit* field, const QString& label, bool optional = false) {
    const QString value = field->text().trimmed();
    static const QRegularExpression pattern(
        QStringLiteral(R"(^[\p{L}][\p{L}\p{M}]*(?:[ ’'-]\p{L}[\p{L}\p{M}]*)*$)"));
    if ((optional && value.isEmpty()) || pattern.match(value).hasMatch()) {
        return true;
    }
    QMessageBox::warning(field->window(), QStringLiteral("Проверьте ФИО"),
        QStringLiteral("Проверьте поле «%1». Введите буквы. Между частями имени "
                       "допускаются пробел, дефис или апостроф.").arg(label));
    field->setFocus();
    field->selectAll();
    return false;
}

// parent — главное окно, student — объект, который заполним из формы.
static bool readStudentFromDialog(QWidget& parent, Student& student, int completedSemesters) {
    QDialog dialog(&parent);
    dialog.setWindowTitle(QStringLiteral("Данные студента"));

    auto* form = new QFormLayout(&dialog);
    auto* surname = new QLineEdit(&dialog);
    auto* firstName = new QLineEdit(&dialog);
    auto* patronymic = new QLineEdit(&dialog);

    form->addRow(QStringLiteral("Фамилия"), surname);
    form->addRow(QStringLiteral("Имя"), firstName);
    form->addRow(QStringLiteral("Отчество (если есть)"), patronymic);

    // Для каждого предмета создаём список допустимых оценок.
    const auto addGradeFields = [form, &dialog, completedSemesters](int semester, const QStringList& subjects) {
        std::vector<QComboBox*> fields; // Поля в порядке предметов.

        for (const QString& subject : subjects) {
            auto* field = new QComboBox(&dialog);
            field->addItem(QStringLiteral("Нет оценки"), 0);
            if (semester > completedSemesters) {
                field->setEnabled(false);
                field->setToolTip(QStringLiteral("Семестр ещё не завершён"));
            }

            for (int grade = 2; grade <= 5; ++grade) {
                field->addItem(QString::number(grade), grade);
            }

            form->addRow(subject, field);
            fields.push_back(field);
        }

        return fields;
    };

    form->addRow(new QLabel(QStringLiteral("1-й семестр"), &dialog));
    const auto first = addGradeFields(1, {
        QStringLiteral("Математический анализ"),
        QStringLiteral("Линейная алгебра"),
        QStringLiteral("Информатика"),
        QStringLiteral("История России")
    });

    form->addRow(new QLabel(QStringLiteral("2-й семестр"), &dialog));
    const auto second = addGradeFields(2, {
        QStringLiteral("Теория вероятностей и матстатистика"),
        QStringLiteral("Программирование"),
        QStringLiteral("Математический анализ")
    });

    form->addRow(new QLabel(QStringLiteral("3-й семестр"), &dialog));
    const auto third = addGradeFields(3, {
        QStringLiteral("Программирование"),
        QStringLiteral("Электротехника"),
        QStringLiteral("Английский язык"),
        QStringLiteral("ОИБ")
    });

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog
    );
    form->addRow(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (!checkNameField(surname, QStringLiteral("Фамилия")) ||
            !checkNameField(firstName, QStringLiteral("Имя")) ||
            !checkNameField(patronymic, QStringLiteral("Отчество"), true)) {
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    QString fullname = surname->text().trimmed() + QStringLiteral(" ")
                     + firstName->text().trimmed();
    const QString middleName = patronymic->text().trimmed();

    if (!middleName.isEmpty()) {
        fullname += QStringLiteral(" ") + middleName;
    }

    student.fullname = fullname.toStdString();

    // Переносим значения из списков в массив выбранного семестра.
    const auto copyGrades = [](auto& grades, const std::vector<QComboBox*>& fields) {
        for (std::size_t index = 0; index < grades.size(); ++index) {
            grades[index] = fields[index]->currentData().toInt();
        }
    };

    copyGrades(student.First, first);
    copyGrades(student.Second, second);
    copyGrades(student.Third, third);

    return true;
}

bool addGroupFromDialog(QWidget& window, QPlainTextEdit& output) {
    bool accepted = false; // Пользователь подтвердил ввод или отменил его.

    const QString groupCode = QInputDialog::getItem(
        &window, QStringLiteral("Добавить группу"),
        QStringLiteral("Выберите группу:"), availableGroupCodes(), 0, false, &accepted
    );
    if (!accepted) {
        return false;
    }

    const std::string path = "data/groups.bin";
    bool firstFile = false;
    try {
        std::error_code error;
        const bool exists = std::filesystem::exists(path, error);
        if (error) {
            throw std::runtime_error("Не удалось проверить файл групп. Проверьте путь и права доступа.");
        }
        firstFile = !exists;
        Group existing("", 0);
        if (!firstFile && findGroup(path, groupCode.toStdString(), existing)) {
            QMessageBox::information(&window, QStringLiteral("Добавить группу"),
                QStringLiteral("Группа %1 уже существует.").arg(groupCode));
            return false;
        }
    } catch (const std::exception& error) {
        QMessageBox::warning(&window, QStringLiteral("Ошибка чтения"), QString::fromUtf8(error.what()));
        return false;
    }

    const int completedSemesters = QInputDialog::getInt(
        &window, QStringLiteral("Добавить группу"),
        QStringLiteral("Число завершённых семестров:"), 2, 0, 3, 1, &accepted
    );
    if (!accepted) {
        return false;
    }

    const int studentCount = QInputDialog::getInt(
        &window, QStringLiteral("Добавить группу"),
        QStringLiteral("Количество студентов:"), 1, 0,
        std::numeric_limits<int>::max(), 1, &accepted
    );
    if (!accepted) {
        return false;
    }

    Group group(groupCode.toStdString(), completedSemesters);

    for (int index = 0; index < studentCount; ++index) {
        Student student{};
        if (!readStudentFromDialog(window, student, completedSemesters)) {
            return false;
        }

        group.addStudent(student);
    }

    try {
        appendGroup(path, group);
        QMessageBox::information(&window, QStringLiteral("Добавить группу"),
            firstFile ? QStringLiteral("Файл groups.bin создан. Группа %1 добавлена.").arg(groupCode)
                      : QStringLiteral("Группа %1 добавлена.").arg(groupCode));
        showGroups(output);
        return true;
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window, QStringLiteral("Ошибка сохранения"),
            QString::fromUtf8(error.what())
        );
        return false;
    }
}

bool removeGroupFromDialog(QWidget& window, const QString& groupCode) {
    if (groupCode.isEmpty()) return false;

    const auto answer = QMessageBox::question(
        &window,
        QStringLiteral("Подтверждение удаления"),
        QStringLiteral("Удалить группу %1 со всеми студентами?").arg(groupCode),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No // По умолчанию выбран отказ.
    );

    if (answer != QMessageBox::Yes) {
        return false;
    }

    try {
        const bool removed = removeGroup("data/groups.bin", groupCode.toStdString());

        if (!removed) {
            QMessageBox::information(
                &window,
                QStringLiteral("Удаление группы"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return false;
        }

        QMessageBox::information(&window, QStringLiteral("Удаление группы"),
            QStringLiteral("Группа %1 удалена.").arg(groupCode));
        return true;
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window,
            QStringLiteral("Ошибка удаления"),
            QString::fromUtf8(error.what())
        );
        return false;
    }
}

bool editSelectedGroupGrade(QWidget& window, const QString& groupCode) {

    bool accepted = false;
    const QString title = QStringLiteral("Изменить оценку — %1").arg(groupCode);

    try {

        Group group("", 0); // Сюда прочитаем группу из файла.

        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            QMessageBox::information(
                &window, QStringLiteral("Изменить оценку"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return false;
        }

        const auto& students = group.getStudents();
        if (students.empty()) {
            QMessageBox::information(
                &window, QStringLiteral("Изменить оценку"),
                QStringLiteral("В группе пока нет студентов.")
            );
            return false;
        }

        const int completed = group.getCompletedSemesters();
        if (completed == 0) {
            QMessageBox::information(&window, title, QStringLiteral(
                "Нет завершённых семестров. Укажите их число в разделе «Редактировать группу»."));
            return false;
        }

        QStringList studentChoices; // Номера и ФИО студентов для выбора.
        for (const Student& student : students) {
            studentChoices.append(
                QStringLiteral("%1. %2").arg(studentChoices.size() + 1).arg(QString::fromStdString(student.fullname))
            );
        }

        const QString selectedStudent = QInputDialog::getItem(
            &window, QStringLiteral("Изменить оценку"),
            QStringLiteral("Выберите студента:"),
            studentChoices, 0, false, &accepted
        );

        if (!accepted) {
            return false;
        }

        const auto studentIndex = static_cast<std::size_t>(studentChoices.indexOf(selectedStudent));
        Student editedStudent = students[studentIndex]; // Копия выбранного студента.

        // В заголовках предметы сгруппированы по семестрам.
        auto count = editedStudent.First.size();
        if (completed >= 2) count += editedStudent.Second.size();
        if (completed >= 3) count += editedStudent.Third.size();
        QStringList subjects = gradeTableHeaders().mid(1, static_cast<qsizetype>(count));
        for (QString& subject : subjects) {
            subject.replace('\n', QStringLiteral(" — "));
        }

        const QString selectedSubject = QInputDialog::getItem(
            &window, QStringLiteral("Изменить оценку"),
            QStringLiteral("Выберите предмет:"), subjects, 0, false, &accepted
        );

        if (!accepted) {
            return false;
        }

        std::size_t index = static_cast<std::size_t>(subjects.indexOf(selectedSubject));

        // grade указывает на оценку в нужном массиве.
        int* grade = nullptr;
        if (index < editedStudent.First.size()) {
            grade = &editedStudent.First[index];
        } else {
            index -= editedStudent.First.size();

            if (index < editedStudent.Second.size()) {
                grade = &editedStudent.Second[index];
            } else {
                index -= editedStudent.Second.size();
                grade = &editedStudent.Third[index];
            }
        }

        const QStringList gradeOptions = {
            QStringLiteral("Нет оценки"),
            QStringLiteral("2"), QStringLiteral("3"),
            QStringLiteral("4"), QStringLiteral("5")
        };

        const int currentOption = (*grade == 0) ? 0 : *grade - 1;
        const QString selectedGrade = QInputDialog::getItem(
            &window, QStringLiteral("Изменить оценку"),
            QStringLiteral("Выберите новую оценку:"),
            gradeOptions, currentOption, false, &accepted
        );

        if (!accepted) {
            return false;
        }

        const int newGrade =
            (selectedGrade == gradeOptions[0]) ? 0 : selectedGrade.toInt();

        const auto answer = QMessageBox::question(
            &window, QStringLiteral("Подтвердите изменение"),
            QStringLiteral("%1\n%2\nОценка: %3 → %4")
                .arg(selectedStudent)
                .arg(selectedSubject)
                .arg(gradeOptions[currentOption])
                .arg(selectedGrade),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );

        if (answer != QMessageBox::Yes) {
            return false;
        }

        *grade = newGrade;

        Group updatedGroup(group.getCode(), group.getCompletedSemesters());
        for (std::size_t i = 0; i < students.size(); ++i) {
            if (i == studentIndex) {
                updatedGroup.addStudent(editedStudent);
            } else {
                updatedGroup.addStudent(students[i]);
            }
        }

        if (replaceGroup("data/groups.bin", updatedGroup)) {
            QMessageBox::information(&window, title, QStringLiteral("Оценка сохранена."));
            return true;
        }

        QMessageBox::information(&window,title,QStringLiteral("Группа %1 не найдена.").arg(groupCode));

    } catch (const std::exception& error) {
        QMessageBox::warning(&window,QStringLiteral("Ошибка сохранения"),QString::fromUtf8(error.what()));

    }

    return false;
}

// fullname — текущее ФИО. После подтверждения сюда запишем новое.
static bool readUpdatedName(QWidget& window, std::string& fullname) {
    QDialog dialog(&window);
    dialog.setWindowTitle(QStringLiteral("Изменить ФИО"));

    auto* form = new QFormLayout(&dialog);
    auto* surname = new QLineEdit(&dialog);
    auto* firstName = new QLineEdit(&dialog);
    auto* patronymic = new QLineEdit(&dialog);

    form->addRow(
        QStringLiteral("Текущее ФИО"),
        new QLabel(QString::fromStdString(fullname), &dialog)
    );
    form->addRow(QStringLiteral("Новая фамилия"), surname);
    form->addRow(QStringLiteral("Новое имя"), firstName);
    form->addRow(QStringLiteral("Новое отчество (если есть)"), patronymic);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog
    );
    form->addRow(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (!checkNameField(surname, QStringLiteral("Фамилия")) ||
            !checkNameField(firstName, QStringLiteral("Имя")) ||
            !checkNameField(patronymic, QStringLiteral("Отчество"), true)) {
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    QString name = surname->text().trimmed() + QStringLiteral(" ")
                 + firstName->text().trimmed();
    const QString middleName = patronymic->text().trimmed();

    if (!middleName.isEmpty()) {
        name += QStringLiteral(" ") + middleName;
    }

    fullname = name.toStdString();
    return true;
}

bool editSelectedGroup(QWidget& window, const QString& groupCode) {

    bool accepted = false;
    const QString title = QStringLiteral("Редактировать группу — %1").arg(groupCode);

    try {
        
        Group group("", 0); // Исходная группа из файла.
        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {

            QMessageBox::information(&window,QStringLiteral("Редактировать группу"),QStringLiteral("Группа %1 не найдена.").arg(groupCode));
            return false;
        }

        const QStringList actions = {
            QStringLiteral("Изменить число завершённых семестров"),
            QStringLiteral("Изменить ФИО студента"),
            QStringLiteral("Добавить студента"),
            QStringLiteral("Удалить студента")
        };

        const QString action = QInputDialog::getItem(
            &window,
            QStringLiteral("Редактировать группу"),
            QStringLiteral("Выберите действие:"),
            actions,
            0,
            false,
            &accepted
        );

        if (!accepted) {
            return false;
        }

        int completedSemesters = group.getCompletedSemesters();
        std::vector<Student> students = group.getStudents(); // Копия состава группы.
        QString details = action;

        switch (actions.indexOf(action)) {
            case 0: {
                completedSemesters = QInputDialog::getInt(
                    &window,
                    QStringLiteral("Изменить группу"),
                    QStringLiteral("Число завершённых семестров:"),
                    completedSemesters, 0, 3, 1, &accepted
                );

                if (!accepted) {
                    return false;
                }

                if (group.hasGradesAfter(completedSemesters)) {
                    QMessageBox::warning(&window, title, QStringLiteral(
                        "За более поздние семестры уже есть оценки. "
                        "Сначала снимите их через «Изменить оценку студента». Данные не изменены."));
                    return false;
                }
                details += QStringLiteral("\nНовое значение: %1").arg(completedSemesters);
                break;
            }

            case 1: {
                std::size_t index = 0;
                if (!chooseStudent(window, students, index)) {
                    return false;
                }

                const QString oldName = QString::fromStdString(students[index].fullname);

                if (!readUpdatedName(window, students[index].fullname)) {
                    return false;
                }

                details += QStringLiteral("\n%1 → %2").arg(oldName).arg(QString::fromStdString(students[index].fullname));
                break;
            }

            case 2: {
                Student student{};
                if (!readStudentFromDialog(window, student, completedSemesters)) {
                    return false;
                }

                details += QStringLiteral("\n%1").arg(QString::fromStdString(student.fullname));students.push_back(student);
                break;
            }

            case 3: {
                std::size_t index = 0;
                if (!chooseStudent(window, students, index)) {
                    return false;
                }

                details += QStringLiteral("\n%1").arg(QString::fromStdString(students[index].fullname));
                students.erase(students.begin() + static_cast<std::ptrdiff_t>(index));

                break;
            }

            default:
                return false;
        }

        const auto answer = QMessageBox::question(
            &window,
            QStringLiteral("Подтвердите изменение"),
            QStringLiteral("Группа %1\n%2\n\nСохранить изменения?")
                .arg(groupCode)
                .arg(details),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );

        if (answer != QMessageBox::Yes) {
            return false;
        }

        Group updatedGroup(group.getCode(), completedSemesters);
        for (const Student& student : students) {
            updatedGroup.addStudent(student);
        }

        if (!replaceGroup("data/groups.bin", updatedGroup)) {

            QMessageBox::information(&window,title,QStringLiteral("Группа %1 не найдена.").arg(groupCode));
            return false;
        }

        QMessageBox::information(&window, title, QStringLiteral("Изменения группы сохранены."));
        return true;

    } catch (const std::exception& error) {
        QMessageBox::warning(&window,QStringLiteral("Ошибка сохранения"),QString::fromUtf8(error.what()));

    }

    return false;
}
