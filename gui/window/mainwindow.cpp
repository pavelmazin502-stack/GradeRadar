#include "mainwindow.hpp"
#include "storage.hpp"
#include "analysis.hpp"
#include "regression.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QTabWidget>

#include <initializer_list>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QStringList>
#include <QLabel>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QTableWidget>

#include <QApplication>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>
#include <QStackedWidget>

#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>
#include <exception>
#include <fstream>
#include <algorithm>// std::sort
#include <cstddef>// std::size_t и std::ptrdiff_t
#include <limits>// std::numeric_limits

static const QStringList groupCodes = {
    QStringLiteral("АБ-520"),
    QStringLiteral("АБ-521"),
    QStringLiteral("АБ-522"),
    QStringLiteral("АБс-524"),
    QStringLiteral("АБс-525"),
    QStringLiteral("АБс-526"),
    QStringLiteral("АБс-527")
};

static const QStringList tableHeaders = {
        QStringLiteral("ФИО"),
        QStringLiteral("Матанализ\n1-й семестр"),
        QStringLiteral("Линейная алгебра\n1-й семестр"),
        QStringLiteral("Информатика\n1-й семестр"),
        QStringLiteral("История России\n1-й семестр"),
        QStringLiteral("Теорвер и матстатистика\n2-й семестр"),
        QStringLiteral("Программирование\n2-й семестр"),
        QStringLiteral("Матанализ\n2-й семестр"),
        QStringLiteral("Программирование\n3-й семестр"),
        QStringLiteral("Электротехника\n3-й семестр"),
        QStringLiteral("Английский язык\n3-й семестр"),
        QStringLiteral("ОИБ\n3-й семестр")
    };

// output — область вывода, group — группа со студентами и оценками.
static void showOneGroup(QPlainTextEdit& output, const Group& group) {
    
    // semester — номер семестра, grades — его массив оценок.
    const auto showGrades = [&output](int semester, const auto& grades) {
        QString line = QStringLiteral("%1-й семестр:").arg(semester);

        for (int grade : grades) {
            if (grade == 0) {
                line += QStringLiteral(" —");
            } else {
                line += QStringLiteral(" %1").arg(grade);
            }
        }

        output.appendPlainText(line);
    };

    output.appendPlainText(
        QStringLiteral("Группа %1").arg(QString::fromStdString(group.getCode()))
    );

    for (const Student& student : group.getStudents()) {
        output.appendPlainText(QString::fromStdString(student.fullname));
        showGrades(1, student.First);
        showGrades(2, student.Second);
        showGrades(3, student.Third);
    }

    output.appendPlainText(QString());
}

// функция которая заполняет окно данными из файла
static void showGroups(QPlainTextEdit& output) {
    output.clear();

    try {
        std::ifstream input("data/groups.bin", std::ios::binary);
        if (!input) {
            output.setPlainText(QStringLiteral("Не удалось открыть data/groups.bin."));
            return;
        }

        readFileHeader(input); // Проверка сигнатуры и версии формата файла

        Group group("", 0);     // Сюда читаем очередную группу.
        bool hasGroups = false; // Нашли ли хотя бы одну запись.

        while (readNextGroup(input, group)) {
            hasGroups = true;
            showOneGroup(output, group);
        }

        if (!hasGroups) {
            output.setPlainText(QStringLiteral("В файле пока нет групп."));
        }
    } catch (const std::exception& error) {

        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

// parent — главное окно, student — объект, который заполним из формы.
static bool readStudentFromDialog(QWidget& parent, Student& student) {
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
    const auto addGradeFields = [form, &dialog](const QStringList& subjects) {
        std::vector<QComboBox*> fields; // Поля в порядке предметов.

        for (const QString& subject : subjects) {
            auto* field = new QComboBox(&dialog);
            field->addItem(QStringLiteral("Нет оценки"), 0);

            for (int grade = 2; grade <= 5; ++grade) {
                field->addItem(QString::number(grade), grade);
            }

            form->addRow(subject, field);
            fields.push_back(field);
        }

        return fields;
    };

    form->addRow(new QLabel(QStringLiteral("1-й семестр"), &dialog));
    const auto first = addGradeFields({
        QStringLiteral("Математический анализ"),
        QStringLiteral("Линейная алгебра"),
        QStringLiteral("Информатика"),
        QStringLiteral("История России")
    });

    form->addRow(new QLabel(QStringLiteral("2-й семестр"), &dialog));
    const auto second = addGradeFields({
        QStringLiteral("Теория вероятностей и матстатистика"),
        QStringLiteral("Программирование"),
        QStringLiteral("Математический анализ")
    });

    form->addRow(new QLabel(QStringLiteral("3-й семестр"), &dialog));
    const auto third = addGradeFields({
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
        if (surname->text().trimmed().isEmpty() ||
            firstName->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog, QStringLiteral("Проверьте ФИО"),
                QStringLiteral("Введите фамилию и имя.")
            );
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

static void addGroupFromDialog(QWidget& window, QPlainTextEdit& output) {
    const QStringList groupCodes = {
        QStringLiteral("АБ-520"), QStringLiteral("АБ-521"), QStringLiteral("АБ-522"),
        QStringLiteral("АБс-524"), QStringLiteral("АБс-525"),
        QStringLiteral("АБс-526"), QStringLiteral("АБс-527")
    };

    bool accepted = false; // Пользователь подтвердил ввод или отменил его.

    const QString groupCode = QInputDialog::getItem(
        &window, QStringLiteral("Добавить группу"),
        QStringLiteral("Выберите группу:"), groupCodes, 0, false, &accepted
    );
    if (!accepted) {
        return;
    }

    const int completedSemesters = QInputDialog::getInt(
        &window, QStringLiteral("Добавить группу"),
        QStringLiteral("Число завершённых семестров:"), 2, 0, 3, 1, &accepted
    );
    if (!accepted) {
        return;
    }

    const int studentCount = QInputDialog::getInt(
        &window, QStringLiteral("Добавить группу"),
        QStringLiteral("Количество студентов:"), 1, 0,
        std::numeric_limits<int>::max(), 1, &accepted
    );
    if (!accepted) {
        return;
    }

    Group group(groupCode.toStdString(), completedSemesters);

    for (int index = 0; index < studentCount; ++index) {
        Student student{};
        if (!readStudentFromDialog(window, student)) {
            return;
        }

        group.addStudent(student);
    }

    try {
        appendGroup("data/groups.bin", group);
        showGroups(output);
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window, QStringLiteral("Ошибка сохранения"),
            QString::fromUtf8(error.what())
        );
    }
}

// parent — главное окно, group — группа, которую нашли в файле.
static void showGroupTable(QWidget& parent, const Group& group) {
    QDialog dialog(&parent);
    dialog.setWindowTitle(
        QStringLiteral("Группа %1").arg(QString::fromStdString(group.getCode()))
    );
    dialog.resize(1050, 400);

    auto* layout = new QVBoxLayout(&dialog);
    auto* table = new QTableWidget(&dialog);

    table->setColumnCount(static_cast<int>(tableHeaders.size()));
    table->setHorizontalHeaderLabels(tableHeaders);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    for (const Student& student : group.getStudents()) {
        const int row = table->rowCount(); // Номер новой строки.
        table->insertRow(row);

        table->setItem(
            row, 0, new QTableWidgetItem(QString::fromStdString(student.fullname))
        );

        int column = 1; // Первый столбец после ФИО.

        const auto putGrades = [&](const auto& grades) {
            for (int grade : grades) {
                auto* cell = new QTableWidgetItem(
                    grade == 0 ? QStringLiteral("—") : QString::number(grade)
                );

                cell->setTextAlignment(Qt::AlignCenter);
                table->setItem(row, column, cell);
                ++column;
            }
        };

        putGrades(student.First);
        putGrades(student.Second);
        putGrades(student.Third);
    }

    layout->addWidget(table);
    dialog.exec();
}

static void findGroupFromDialog(QWidget& window, QPlainTextEdit& output) {

    bool accepted = false; // Подтвердил ли пользователь выбор группы.

    const QString groupCode = QInputDialog::getItem(
        &window,
        QStringLiteral("Найти группу"),
        QStringLiteral("Выберите группу:"),
        groupCodes,
        0,        // Изначально выделена первая группа.
        false,    // Код выбирается из списка.
        &accepted
    );

    if (!accepted) {
        return;
    }

    try {
        Group group("", 0); // Сюда findGroup() запишет результат.

        if (findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            showGroupTable(window, group);
        } else {
            output.setPlainText(
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
        }
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

static void exportGroupFromDialog(QWidget& window) {

    bool accepted = false; // Пользователь подтвердил выбор группы.

    const QString groupCode = QInputDialog::getItem(
        &window,
        QStringLiteral("Выгрузить группу"),
        QStringLiteral("Выберите группу:"),
        groupCodes,
        0,
        false,
        &accepted
    );

    if (!accepted) {
        return;
    }

    try {
        const bool saved = exportGroup(
            "data/groups.bin",
            groupCode.toStdString(),
            "data/selected_group.bin"
        );

        if (!saved) {
            QMessageBox::information(
                &window,
                QStringLiteral("Выгрузка группы"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        QMessageBox::information(
            &window,
            QStringLiteral("Выгрузка группы"),
            QStringLiteral("Группа %1 сохранена в data/selected_group.bin.")
                .arg(groupCode)
        );
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window,
            QStringLiteral("Ошибка выгрузки"),
            QString::fromUtf8(error.what())
        );
    }
}

static void showExportedGroup(QWidget& window) {
    try {
        std::ifstream input("data/selected_group.bin", std::ios::binary);

        if (!input) {
            QMessageBox::information(
                &window,
                QStringLiteral("Просмотр выгрузки"),
                QStringLiteral("Не удалось открыть data/selected_group.bin. "
                               "Сначала выгрузите группу.")
            );
            return;
        }

        readFileHeader(input);

        Group group("", 0); // Сюда прочитаем группу из второго файла.
        if (!readNextGroup(input, group)) {
            QMessageBox::information(
                &window,
                QStringLiteral("Просмотр выгрузки"),
                QStringLiteral("В файле выгрузки нет группы.")
            );
            return;
        }

        showGroupTable(window, group);
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window,
            QStringLiteral("Ошибка чтения выгрузки"),
            QString::fromUtf8(error.what())
        );
    }
}

static void removeGroupFromDialog(QWidget& window, QPlainTextEdit& output) {
    bool accepted = false; // Подтвердил ли пользователь выбор группы.

    const QString groupCode = QInputDialog::getItem(
        &window,
        QStringLiteral("Удалить группу"),
        QStringLiteral("Выберите группу:"),
        groupCodes,
        0,
        false,
        &accepted
    );

    if (!accepted) {
        return;
    }

    const auto answer = QMessageBox::question(
        &window,
        QStringLiteral("Подтверждение удаления"),
        QStringLiteral("Удалить группу %1 со всеми студентами?").arg(groupCode),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No // По умолчанию выбран отказ.
    );

    if (answer != QMessageBox::Yes) {
        return;
    }

    try {
        const bool removed = removeGroup("data/groups.bin", groupCode.toStdString());

        if (!removed) {
            QMessageBox::information(
                &window,
                QStringLiteral("Удаление группы"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        showGroups(output); // Читаем обновлённый файл и показываем список.
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window,
            QStringLiteral("Ошибка удаления"),
            QString::fromUtf8(error.what())
        );
    }
}

static void editGradeFromDialog(QWidget& window, QPlainTextEdit& output) {
    bool accepted = false; // Подтвердил ли пользователь выбор.

    const QString groupCode = QInputDialog::getItem(
        &window, QStringLiteral("Изменить оценку"),
        QStringLiteral("Выберите группу:"), groupCodes, 0, false, &accepted
    );

    if (!accepted) {
        return;
    }

    try {
        Group group("", 0); // Сюда прочитаем группу из файла.

        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            QMessageBox::information(
                &window, QStringLiteral("Изменить оценку"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        const auto& students = group.getStudents();
        if (students.empty()) {
            QMessageBox::information(
                &window, QStringLiteral("Изменить оценку"),
                QStringLiteral("В группе пока нет студентов.")
            );
            return;
        }

        QStringList studentChoices; // Номера и ФИО студентов для выбора.
        for (const Student& student : students) {
            studentChoices.append(
                QStringLiteral("%1. %2")
                    .arg(studentChoices.size() + 1)
                    .arg(QString::fromStdString(student.fullname))
            );
        }

        const QString selectedStudent = QInputDialog::getItem(
            &window, QStringLiteral("Изменить оценку"),
            QStringLiteral("Выберите студента:"),
            studentChoices, 0, false, &accepted
        );

        if (!accepted) {
            return;
        }

        const auto studentIndex =
            static_cast<std::size_t>(studentChoices.indexOf(selectedStudent));
        Student editedStudent = students[studentIndex]; // Копия выбранного студента.

        QStringList subjects = tableHeaders.mid(1); // Берём столбцы после ФИО.
        for (QString& subject : subjects) {
            subject.replace('\n', QStringLiteral(" — "));
        }

        const QString selectedSubject = QInputDialog::getItem(
            &window, QStringLiteral("Изменить оценку"),
            QStringLiteral("Выберите предмет:"), subjects, 0, false, &accepted
        );

        if (!accepted) {
            return;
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
            return;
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
            return;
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
            showGroups(output);
        } else {
            QMessageBox::information(
                &window, QStringLiteral("Изменить оценку"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
        }
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window, QStringLiteral("Ошибка сохранения"),
            QString::fromUtf8(error.what())
        );
    }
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
        if (surname->text().trimmed().isEmpty() ||
            firstName->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Проверьте ФИО"),
                QStringLiteral("Введите фамилию и имя.")
            );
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

// students — студенты выбранной группы.
// studentIndex — сюда запишем индекс выбранного студента.
static bool chooseStudent(
    QWidget& window,
    const std::vector<Student>& students,
    std::size_t& studentIndex
) {
    if (students.empty()) {
        QMessageBox::information(
            &window,
            QStringLiteral("Выбор студента"),
            QStringLiteral("В группе пока нет студентов.")
        );
        return false;
    }

    QStringList choices; // Номера и ФИО студентов.
    for (const Student& student : students) {
        choices.append(
            QStringLiteral("%1. %2")
                .arg(choices.size() + 1)
                .arg(QString::fromStdString(student.fullname))
        );
    }

    bool accepted = false;
    const QString selected = QInputDialog::getItem(
        &window,
        QStringLiteral("Выбор студента"),
        QStringLiteral("Выберите студента:"),
        choices,
        0,
        false,
        &accepted
    );

    if (!accepted) {
        return false;
    }

    const auto position = choices.indexOf(selected);
    if (position < 0) {
        return false;
    }

    studentIndex = static_cast<std::size_t>(position);
    return true;
}

static void editGroupFromDialog(QWidget& window, QPlainTextEdit& output) {
    bool accepted = false;

    const QString groupCode = QInputDialog::getItem(
        &window,
        QStringLiteral("Редактировать группу"),
        QStringLiteral("Выберите группу:"),
        groupCodes,
        0,
        false,
        &accepted
    );

    if (!accepted) {
        return;
    }

    try {
        Group group("", 0); // Исходная группа из файла.
        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            QMessageBox::information(
                &window,
                QStringLiteral("Редактировать группу"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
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
            return;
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
                    return;
                }

                details += QStringLiteral("\nНовое значение: %1")
                               .arg(completedSemesters);
                break;
            }

            case 1: {
                std::size_t index = 0;
                if (!chooseStudent(window, students, index)) {
                    return;
                }

                const QString oldName =
                    QString::fromStdString(students[index].fullname);

                if (!readUpdatedName(window, students[index].fullname)) {
                    return;
                }

                details += QStringLiteral("\n%1 → %2")
                               .arg(oldName)
                               .arg(QString::fromStdString(students[index].fullname));
                break;
            }

            case 2: {
                Student student{};
                if (!readStudentFromDialog(window, student)) {
                    return;
                }

                details += QStringLiteral("\n%1")
                               .arg(QString::fromStdString(student.fullname));
                students.push_back(student);
                break;
            }

            case 3: {
                std::size_t index = 0;
                if (!chooseStudent(window, students, index)) {
                    return;
                }

                details += QStringLiteral("\n%1")
                               .arg(QString::fromStdString(students[index].fullname));
                students.erase(students.begin() + static_cast<std::ptrdiff_t>(index));
                break;
            }

            default:
                return;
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
            return;
        }

        Group updatedGroup(group.getCode(), completedSemesters);
        for (const Student& student : students) {
            updatedGroup.addStudent(student);
        }

        if (!replaceGroup("data/groups.bin", updatedGroup)) {
            QMessageBox::information(
                &window,
                QStringLiteral("Редактировать группу"),
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        showGroups(output);
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window,
            QStringLiteral("Ошибка сохранения"),
            QString::fromUtf8(error.what())
        );
    }
}

static void showSortedGroups(QWidget& window, QPlainTextEdit& output) {
    const QStringList sortModes = {
        QStringLiteral("По коду — по возрастанию"),
        QStringLiteral("По коду — по убыванию"),
        QStringLiteral("По числу студентов — по возрастанию"),
        QStringLiteral("По числу студентов — по убыванию")
    };

    bool accepted = false;

    const QString sortMode = QInputDialog::getItem(
        &window,
        QStringLiteral("Сортировка групп"),
        QStringLiteral("Выберите порядок:"),
        sortModes,
        0,
        false,
        &accepted
    );

    if (!accepted) {
        return;
    }

    const int minimum = QInputDialog::getInt(
        &window,
        QStringLiteral("Фильтр групп"),
        QStringLiteral("Минимальное число студентов:"),
        0, 0, std::numeric_limits<int>::max(), 1, &accepted
    );

    if (!accepted) {
        return;
    }

    try {
        std::vector<GroupSummary> summaries = readGroupSummaries("data/groups.bin");

        const auto mode = sortModes.indexOf(sortMode);
        const bool byStudentCount = mode >= 2;
        const bool descending = mode == 1 || mode == 3;

        std::sort(
            summaries.begin(), summaries.end(),
            [byStudentCount, descending](const GroupSummary& a, const GroupSummary& b) {
                if (byStudentCount) {
                    if (a.studentCount != b.studentCount) {
                        return descending
                            ? a.studentCount > b.studentCount
                            : a.studentCount < b.studentCount;
                    }

                    return a.code < b.code; // При равном числе студентов сравниваем коды.
                }

                return descending ? a.code > b.code : a.code < b.code;
            }
        );

        output.clear();
        bool hasMatches = false;

        for (const GroupSummary& summary : summaries) {
            if (summary.studentCount < static_cast<std::size_t>(minimum)) {
                continue;
            }

            output.appendPlainText(
                QStringLiteral("%1 — студентов: %2")
                    .arg(QString::fromStdString(summary.code))
                    .arg(static_cast<qulonglong>(summary.studentCount))
            );
            hasMatches = true;
        }

        if (!hasMatches) {
            output.setPlainText(QStringLiteral("Нет групп, подходящих под фильтр."));
        }
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

// output — область вывода, stats — уже рассчитанные показатели.
static void appendStatistics(QPlainTextEdit& output, const GradeStatistics& stats) {
    if (!stats.hasGrades()) {
        output.appendPlainText(QStringLiteral("За выбранный период нет оценок."));
        return;
    }

    output.appendPlainText(QStringLiteral("Средний балл: %1").arg(stats.average(), 0, 'f', 2));
    output.appendPlainText(QStringLiteral("Успеваемость: %1%").arg(stats.examRate(), 0, 'f', 2));
    output.appendPlainText(QStringLiteral("Качество знаний: %1%").arg(stats.GradeGoodRate(), 0, 'f', 2));
}

static void showGroupAnalysis(QWidget& window, QPlainTextEdit& output, const QString& groupCode) {

    bool accepted = false; // Подтвердил ли пользователь выбор.

    const int semester = QInputDialog::getInt(&window,QStringLiteral("Период анализа"),QStringLiteral("Введите номер семестра (0 — все семестры):"),0, 0, 3, 1, &accepted);

    if (!accepted) {
        return;
    }

    try {
        Group group("", 0); // Сюда прочитаем выбранную группу.

        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            output.setPlainText(
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        const GradeStatistics stats = collectGroupStatistics(group, semester);
        const QString period = semester == 0
            ? QStringLiteral("все семестры")
            : QStringLiteral("%1-й семестр").arg(semester);

        output.setPlainText(
            QStringLiteral("Группа %1 — %2").arg(groupCode).arg(period)
        );

        appendStatistics(output, stats);

        output.appendPlainText(QStringLiteral("\nЗадолженности за все семестры"));

        for (const Student& student : group.getStudents()) {
            const int debts = countDebts(student);
            QString line = QStringLiteral("%1 — долгов: %2")
                .arg(QString::fromStdString(student.fullname))
                .arg(debts);

            if (debts >= 4) {
                line += QStringLiteral(" — Готовиться к отчислению");
            }

            output.appendPlainText(line);
        }
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

static void showStudentAnalysis(QWidget& window, QPlainTextEdit& output, const QString& groupCode) {
    bool accepted = false;

    try {
        Group group("", 0); // Сюда прочитаем выбранную группу.

        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            output.setPlainText(
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        const auto& students = group.getStudents();
        std::size_t studentIndex = 0; // Позиция выбранного студента.

        if (!chooseStudent(window, students, studentIndex)) {
            return;
        }

        const int semester = QInputDialog::getInt(
            &window,
            QStringLiteral("Период анализа"),
            QStringLiteral("Введите номер семестра (0 — все семестры):"),
            0, 0, 3, 1, &accepted
        );

        if (!accepted) {
            return;
        }

        const Student& student = students[studentIndex];
        const GradeStatistics stats = collectStatistics(student, semester);

        const QString period = semester == 0
            ? QStringLiteral("все семестры")
            : QStringLiteral("%1-й семестр").arg(semester);

        output.setPlainText(
            QStringLiteral("%1 — группа %2\nПериод: %3")
                .arg(QString::fromStdString(student.fullname))
                .arg(groupCode)
                .arg(period)
        );

        appendStatistics(output, stats);

        const int debts = countDebts(student);
        output.appendPlainText(
            QStringLiteral("Задолженностей за все семестры: %1").arg(debts)
        );

        if (debts >= 4) {
            output.appendPlainText(QStringLiteral("Готовиться к отчислению"));
        }
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

static void showAllGroupsAnalysis(QWidget& window, QPlainTextEdit& output) {

    bool accepted = false; // Подтвердил ли пользователь выбор периода

    const int semester = QInputDialog::getInt(
        &window,
        QStringLiteral("Анализ всех групп"),
        QStringLiteral("Введите номер семестра (0 — все семестры):"),
        0, 0, 3, 1, &accepted
    );

    if (!accepted) {
        return;
    }

    try {
        const GradeStatistics stats =
            collectAllGroupsStatistics("data/groups.bin", semester);

        const QString period = semester == 0
            ? QStringLiteral("все семестры")
            : QStringLiteral("%1-й семестр").arg(semester);

        output.setPlainText(QStringLiteral("Все группы — %1").arg(period));
        appendStatistics(output, stats);
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

// subject — прогнозируемый предмет, sample — запись, которую заполняем.
static bool readTrainingSampleFromDialog(
    QWidget& window,
    ForecastSubject subject,
    InfoSample& sample
) {
    QString target;         // Название предмета на 4-м семестре.
    QStringList inputNames; // Входные предметы в порядке хранения оценок.

    switch (subject) {
        case ForecastSubject::Circuitry:
            target = QStringLiteral("Электротехника и схемотехника");
            inputNames = {
                QStringLiteral("Электротехника — 3-й семестр")
            };
            break;

        case ForecastSubject::Programming:
            target = QStringLiteral("Технологии и методы программирования");
            inputNames = {
                QStringLiteral("Программирование — 2-й семестр"),
                QStringLiteral("Программирование — 3-й семестр")
            };
            break;

        case ForecastSubject::MathLogic:
            target = QStringLiteral("Математическая логика и теория алгоритмов");
            inputNames = {
                QStringLiteral("Матанализ — 1-й семестр"),
                QStringLiteral("Матанализ — 2-й семестр"),
                QStringLiteral("Теория вероятностей и матстатистика — 2-й семестр")
            };
            break;

        case ForecastSubject::OsSecurity:
            target = QStringLiteral("Безопасность операционных систем");
            inputNames = {
                QStringLiteral("ОИБ — 3-й семестр"),
                QStringLiteral("Электротехника — 3-й семестр")
            };
            break;
    }

    QDialog dialog(&window);
    dialog.setWindowTitle(QStringLiteral("Обучающая запись — %1").arg(target));

    auto* form = new QFormLayout(&dialog);

    // label — подпись поля. В списке храним числовые оценки от 2 до 5.
    const auto addGradeField = [form, &dialog](const QString& label) {
        auto* field = new QComboBox(&dialog);

        for (int grade = 2; grade <= 5; ++grade) {
            field->addItem(QString::number(grade), grade);
        }

        field->setPlaceholderText(QStringLiteral("Выберите оценку"));
        field->setCurrentIndex(-1);
        form->addRow(label, field);
        return field;
    };

    std::vector<QComboBox*> inputFields; // Поля для входных оценок.
    for (const QString& inputName : inputNames) {
        inputFields.push_back(addGradeField(inputName));
    }

    auto* actualField =
        addGradeField(QStringLiteral("Фактическая оценка за 4-й семестр"));

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog
    );
    form->addRow(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        bool allGradesSelected = actualField->currentIndex() >= 0;

        for (const QComboBox* field : inputFields) {
            allGradesSelected = allGradesSelected && field->currentIndex() >= 0;
        }

        if (!allGradesSelected) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Обучающая запись"),
                QStringLiteral("Выберите все оценки, включая фактическую.")
            );
            return;
        }

        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    sample.Grades.clear();
    for (const QComboBox* field : inputFields) {
        sample.Grades.push_back(field->currentData().toInt());
    }
    sample.actualGrade = actualField->currentData().toInt();

    return true;
}

static void addTrainingSampleFromDialog(QWidget& window) {
    // Порядок совпадает с номерами ForecastSubject в файле.
    const QStringList subjects = {
        QStringLiteral("Электротехника и схемотехника"),
        QStringLiteral("Технологии и методы программирования"),
        QStringLiteral("Математическая логика и теория алгоритмов"),
        QStringLiteral("Безопасность операционных систем")
    };

    bool accepted = false;
    const QString selected = QInputDialog::getItem(
        &window,
        QStringLiteral("Обучающая запись"),
        QStringLiteral("Выберите предмет на 4-м семестре:"),
        subjects, 0, false, &accepted
    );

    if (!accepted) {
        return;
    }

    const auto position = subjects.indexOf(selected);
    const auto subject = static_cast<ForecastSubject>(position);

    InfoSample sample{}; // Запись, которую заполнит форма.
    if (!readTrainingSampleFromDialog(window, subject, sample)) {
        return;
    }

    try {
        appendTrainingSample("data/training.bin", subject, sample);
        QMessageBox::information(
            &window,
            QStringLiteral("Обучающая запись"),
            QStringLiteral("Запись сохранена в data/training.bin.")
        );
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window,
            QStringLiteral("Ошибка сохранения"),
            QString::fromUtf8(error.what())
        );
    }
}

// inputNames — названия входных предметов в порядке оценок.
// weights — начальные веса. После подтверждения сюда попадут выбранные веса.
static bool readForecastWeights(QWidget& window,const QString& title,const QStringList& inputNames, std::vector<double>& weights) {

    if (weights.size() == 1) {
        return true; // Для единственной оценки вес равен 1.
    }

    QDialog dialog(&window);
    dialog.setWindowTitle(title);

    auto* form = new QFormLayout(&dialog);
    std::vector<QDoubleSpinBox*> fields; // По одному полю на вес.

    for (std::size_t index = 0; index < weights.size(); ++index) {
        auto* field = new QDoubleSpinBox(&dialog);
        field->setRange(0.0, 1.0);
        field->setDecimals(3);
        field->setSingleStep(0.1);
        field->setValue(weights[index]);

        form->addRow(
            QStringLiteral("Выберите вес от 0 до 1 — %1")
                .arg(inputNames[static_cast<qsizetype>(index)]),
            field
        );
        fields.push_back(field);
    }

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog
    );
    form->addRow(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        double total = 0.0; // Сумма введённых весов.
        for (const QDoubleSpinBox* field : fields) {
            total += field->value();
        }

        if (std::abs(total - 1.0) > 1e-9) {
            QMessageBox::warning(
                &dialog, QStringLiteral("Проверьте веса"),
                QStringLiteral("Сумма весов должна быть равна 1.")
            );
            return;
        }

        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    for (std::size_t index = 0; index < weights.size(); ++index) {
        weights[index] = fields[index]->value();
    }

    return true;
}

static void appendForecast(
    QWidget& window,
    QPlainTextEdit& output,
    const Student& student,
    ForecastSubject subject,
    const QString& title,
    const QStringList& inputNames,
    std::vector<double> weights
) {
    try {
        const std::vector<int> grades = getForecastGrades(student, subject);

        for (std::size_t index = 0; index < grades.size(); ++index) {
            if (grades[index] == 0) {
                output.appendPlainText(
                    QStringLiteral("%1 — не выставлена оценка по предмету «%2».")
                        .arg(title)
                        .arg(inputNames[static_cast<qsizetype>(index)])
                );
                return;
            }
        }

        const std::vector<InfoSample> samples =
            readTrainingSamples("data/training.bin", subject);

        if (samples.size() < 2) {
            output.appendPlainText(
                QStringLiteral("%1 — нужны хотя бы две обучающие записи.").arg(title)
            );
            return;
        }

        if (!readForecastWeights(window, title, inputNames, weights)) {
            output.appendPlainText(
                QStringLiteral("%1 — расчёт отменён.").arg(title)
            );
            return;
        }

        const RegressionModel model = RegressionModel::StudyModel(samples, weights);
        const double forecast = model.gradeReturn(grades);

        output.appendPlainText(
            QStringLiteral("%1 — прогноз: %2").arg(title).arg(forecast, 0, 'f', 2)
        );
    } catch (const std::exception& error) {
        output.appendPlainText(
            QStringLiteral("%1 — %2").arg(title).arg(QString::fromUtf8(error.what()))
        );
    }
}

static void showStudentForecast(QWidget& window,QPlainTextEdit& output,const QString& groupCode) {

    try {
        Group group("", 0); // Сюда читаем выбранную группу.

        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            output.setPlainText(
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        const auto& students = group.getStudents();
        std::size_t studentIndex = 0;

        if (!chooseStudent(window, students, studentIndex)) {
            return;
        }

        const Student& student = students[studentIndex];

        output.setPlainText(QStringLiteral("%1 — группа %2\nПрогноз на 4-й семестр").arg(QString::fromStdString(student.fullname)).arg(groupCode));

        appendForecast(window, output, student, ForecastSubject::Circuitry,QStringLiteral("Электротехника и схемотехника"),{QStringLiteral("Электротехника — 3-й семестр")},{1.0});

        appendForecast(window, output, student, ForecastSubject::Programming,QStringLiteral("Технологии и методы программирования"),{QStringLiteral("Программирование — 2-й семестр"),QStringLiteral("Программирование — 3-й семестр")},{0.4, 0.6});

        appendForecast(
            window, output, student, ForecastSubject::MathLogic,
            QStringLiteral("Математическая логика и теория алгоритмов"),
            {
            QStringLiteral("Матанализ — 1-й семестр"),
            QStringLiteral("Матанализ — 2-й семестр"),
            QStringLiteral("Теория вероятностей — 2-й семестр")
        },
        {0.3, 0.5, 0.2}
        );

        appendForecast(
            window, output, student, ForecastSubject::OsSecurity,
            QStringLiteral("Безопасность операционных систем"),
            {
            QStringLiteral("ОИБ — 3-й семестр"),
            QStringLiteral("Электротехника — 3-й семестр")
        },
        {0.6, 0.4}
        );
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

static void fillSemesterTable(QTableWidget& table, const Group& group, int semester) {
    // После ФИО предметы начинаются со столбцов 1, 5 и 8.
    const int firstColumns[] = {1, 5, 8};
    const int gradeCounts[] = {4, 3, 4};
    const int semesterIndex = semester - 1; // Номер семестра переводим в индекс.

    QStringList headers{QStringLiteral("ФИО")};

    for (int index = 0; index < gradeCounts[semesterIndex]; ++index) {
        const QString heading = tableHeaders[firstColumns[semesterIndex] + index];
        // В старом заголовке после переноса строки указан семестр.
        headers.append(heading.section(QLatin1Char('\n'), 0, 0));
    }

    table.setRowCount(0);
    table.setColumnCount(static_cast<int>(headers.size()));
    table.setHorizontalHeaderLabels(headers);

    for (const Student& student : group.getStudents()) {
        const int row = table.rowCount();
        table.insertRow(row);
        table.setItem(
            row, 0, new QTableWidgetItem(QString::fromStdString(student.fullname))
        );

        int column = 1; // Столбец 0 уже занят ФИО.
        const auto putGrades = [&](const auto& grades) {
            for (int grade : grades) {
                auto* item = new QTableWidgetItem(
                    grade == 0 ? QStringLiteral("—") : QString::number(grade)
                );
                item->setTextAlignment(Qt::AlignCenter);
                table.setItem(row, column, item);
                ++column;
            }
        };

        if (semester == 1) {
            putGrades(student.First);
        } else if (semester == 2) {
            putGrades(student.Second);
        } else {
            putGrades(student.Third);
        }
    }
}

MainWindow::MainWindow() {
    setWindowTitle(QStringLiteral("GradeRadar"));
    resize(640, 420);

    resize(1000, 600);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);

    auto* showButton = new QPushButton(QStringLiteral("Показать группы"), this);
    auto* addButton = new QPushButton(QStringLiteral("Добавить группу"), this);
    auto* findButton = new QPushButton(QStringLiteral("Найти группу"), this);
    auto* groupsOutput = new QPlainTextEdit(this); // Область вывода групп.
    auto* exportButton = new QPushButton(QStringLiteral("Выгрузить группу"), this);
    auto* showExportButton = new QPushButton(QStringLiteral("Показать выгрузку"), this);
    auto* removeButton = new QPushButton(QStringLiteral("Удалить группу"), this);
    auto* editButton = new QPushButton(QStringLiteral("Изменить оценку"), this);
    auto* editGroupButton = new QPushButton(QStringLiteral("Редактировать группу"), this);
    auto* sortButton = new QPushButton(QStringLiteral("Сортировка и фильтрация"), this);
    auto* analysisButton = new QPushButton(QStringLiteral("Анализ группы"), this);
    auto* studentAnalysisButton = new QPushButton(QStringLiteral("Анализ студента"), this);
    auto* allGroupsAnalysisButton = new QPushButton(QStringLiteral("Анализ всех групп"), this);
    auto* trainingButton = new QPushButton(QStringLiteral("Добавить обучающую запись"), this);
    auto* circuitryForecastButton = new QPushButton(QStringLiteral("Прогноз по схемотехнике"), this);

    groupsOutput->setReadOnly(true);

    auto* sidebar = new QWidget(this);
    sidebar->setFixedWidth(320);

    auto* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(10);

    auto* groupList = new QListWidget(sidebar);
    groupList->setMaximumHeight(220);

    sidebarLayout->addWidget(new QLabel(QStringLiteral("Учебные группы"), sidebar));
    sidebarLayout->addWidget(groupList);

    auto* tabs = new QTabWidget(sidebar);
    sidebarLayout->addWidget(tabs, 1);

    // actions — кнопки, которые разместим на одной вкладке.
    const auto addTab = [tabs](const QString& title,std::initializer_list<QPushButton*> actions) {

        auto* page = new QWidget(tabs);
        auto* pageLayout = new QVBoxLayout(page);

        for (QPushButton* button : actions) {
            button->setMinimumHeight(32);
            pageLayout->addWidget(button);
        }

        pageLayout->addStretch();
        tabs->addTab(page, title);
    };

    addTab(QStringLiteral("Группы"), {showButton, findButton, addButton, editGroupButton, editButton, sortButton, removeButton});
    addTab(QStringLiteral("Выгрузка"), {exportButton, showExportButton});
    addTab(QStringLiteral("Анализ"), {studentAnalysisButton, analysisButton, allGroupsAnalysisButton  });
    addTab(QStringLiteral("Прогноз"), {trainingButton, circuitryForecastButton});

    auto* resultsLayout = new QVBoxLayout;
    auto* resultsTitle = new QLabel(QStringLiteral("Результаты"), this);
    resultsTitle->setObjectName(QStringLiteral("resultsTitle"));

    resultsLayout->addWidget(resultsTitle);
    auto* resultPages = new QStackedWidget(this);

    auto* gradesPage = new QWidget(resultPages);
    auto* gradesLayout = new QVBoxLayout(gradesPage);

    auto* semesterBox = new QComboBox(gradesPage);
    semesterBox->addItems({QStringLiteral("1-й семестр"),QStringLiteral("2-й семестр"),QStringLiteral("3-й семестр")});

    auto* gradesTable = new QTableWidget(gradesPage);
    gradesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    gradesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    gradesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    gradesLayout->addWidget(semesterBox);
    gradesLayout->addWidget(gradesTable, 1);

    resultPages->addWidget(gradesPage);
    resultPages->addWidget(groupsOutput);
    resultPages->setCurrentWidget(groupsOutput);

    resultsLayout->addWidget(resultPages, 1);

    layout->addWidget(sidebar);
    layout->addLayout(resultsLayout, 1);

    // Заполняет список слева кодами уже сохранённых групп.
    const auto refreshGroupList = [groupList, groupsOutput] {
        groupList->clear();

        try {
            for (const GroupSummary& summary : readGroupSummaries("data/groups.bin")) {
                groupList->addItem(QString::fromStdString(summary.code));
            }
        } catch (const std::exception& error) {
            groupsOutput->setPlainText(QString::fromUtf8(error.what()));
        }
    };

    const auto refreshGrades = [groupList, semesterBox, gradesTable, resultPages,gradesPage, groupsOutput, resultsTitle] {
        const QListWidgetItem* selected = groupList->currentItem();
        if (selected == nullptr) {
            return;
        }

        const QString code = selected->text();

        try {
            Group group("", 0);
            if (!findGroup("data/groups.bin", code.toStdString(), group)) {
                groupsOutput->setPlainText(
                    QStringLiteral("Группа %1 не найдена.").arg(code)
                );
                return;
            }

            // У списка индексы 0–2, а номера семестров — 1–3.
            const int semester = semesterBox->currentIndex() + 1;

            fillSemesterTable(*gradesTable, group, semester);
            resultsTitle->setText(QStringLiteral("Группа %1").arg(code));
            resultPages->setCurrentWidget(gradesPage);
        } catch (const std::exception& error) {
            groupsOutput->setPlainText(QString::fromUtf8(error.what()));
        }
    };

    QObject::connect(groupList, &QListWidget::currentTextChanged,this, refreshGrades);

    QObject::connect(semesterBox, &QComboBox::currentIndexChanged,this, refreshGrades);

    QObject::connect(groupsOutput, &QPlainTextEdit::textChanged, this,[resultPages, groupsOutput, resultsTitle] {
        resultsTitle->setText(QStringLiteral("Результаты"));
        resultPages->setCurrentWidget(groupsOutput);
    });

    refreshGroupList();
    
    if (groupList->count() > 0){
        groupList -> setCurrentRow(0);
    }

    QObject::connect(showButton, &QPushButton::clicked, this, [groupsOutput] {
        showGroups(*groupsOutput);
    });

    QObject::connect(addButton, &QPushButton::clicked, this,[this, groupsOutput, refreshGroupList] {
        addGroupFromDialog(*this, *groupsOutput);
        refreshGroupList();
    });

    QObject::connect(findButton, &QPushButton::clicked, this, [this, groupsOutput] {
    findGroupFromDialog(*this, *groupsOutput);
    });
    QObject::connect(exportButton, &QPushButton::clicked, this, [this] {
    exportGroupFromDialog(*this);
    });

    QObject::connect(showExportButton, &QPushButton::clicked, this, [this] {
    showExportedGroup(*this);
    });
    QObject::connect(removeButton, &QPushButton::clicked, this,[this, groupsOutput, refreshGroupList] {
    removeGroupFromDialog(*this, *groupsOutput);
    refreshGroupList();
    });
    QObject::connect(editButton, &QPushButton::clicked, this, [this, groupsOutput] {
    editGradeFromDialog(*this, *groupsOutput);
    });
    QObject::connect(editGroupButton, &QPushButton::clicked, this, [this, groupsOutput] {
    editGroupFromDialog(*this, *groupsOutput);
    });

    QObject::connect(sortButton, &QPushButton::clicked, this, [this, groupsOutput] {
    showSortedGroups(*this, *groupsOutput);
    });
    QObject::connect(analysisButton, &QPushButton::clicked, this,[this, groupList, groupsOutput] {
        const QListWidgetItem* selected = groupList->currentItem();

        if (selected == nullptr) {
            groupsOutput->setPlainText(QStringLiteral("Сначала выберите группу в списке слева."));
            return;
        }
        showGroupAnalysis(*this, *groupsOutput, selected->text());
    }); 
    QObject::connect(studentAnalysisButton, &QPushButton::clicked, this,[this, groupList, groupsOutput] {
        const QListWidgetItem* selected = groupList->currentItem();

        if (selected == nullptr) {
            groupsOutput->setPlainText(QStringLiteral("Сначала выберите группу в списке слева."));
            return;
        }

        showStudentAnalysis(*this, *groupsOutput, selected->text());
    });     
    QObject::connect(allGroupsAnalysisButton, &QPushButton::clicked, this,[this, groupsOutput] { showAllGroupsAnalysis(*this, *groupsOutput);});
    QObject::connect(trainingButton, &QPushButton::clicked, this, [this] {
    addTrainingSampleFromDialog(*this);
    });
    QObject::connect(circuitryForecastButton, &QPushButton::clicked, this,[this, groupList, groupsOutput] {
        const QListWidgetItem* selected = groupList->currentItem();

        if (selected == nullptr) {
            groupsOutput->setPlainText(QStringLiteral("Сначала выберите группу в списке слева."));
            return;
        }

        showStudentForecast(*this, *groupsOutput, selected->text());
    });
    QObject::connect(groupList, &QListWidget::itemClicked, this, refreshGrades);

    setStyleSheet(QStringLiteral(R"(QWidget {
        background: #151D2B;
        color: #E8EEF7;
    }
    QListWidget, QPlainTextEdit, QTabWidget::pane {
        background: #1D283A;
        border: 1px solid #34445C;
        border-radius: 6px;
    }
    QListWidget::item {
        padding: 7px 10px;
    }
    QListWidget::item:selected, QTabBar::tab:selected {
        background: #156E75;
        color: #FFFFFF;
    }
    QTabBar::tab, QPushButton {
        background: #26354B;
        color: #E8EEF7;
        border: 1px solid #425370;
        padding: 6px 9px;
    }
    QPushButton:hover {
        background: #344762;
    }
    QLabel#resultsTitle {
        font-size: 20px;
        font-weight: bold;
    }
    )"));
}