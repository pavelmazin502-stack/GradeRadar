#include "group_actions.hpp"

#include "grade_tables.hpp"
#include "storage.hpp"

#include <QInputDialog>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QString>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <fstream>
#include <limits>
#include <vector>

const QStringList& availableGroupCodes() {
    static const QStringList codes = {
        QStringLiteral("АБ-520"),
        QStringLiteral("АБ-521"),
        QStringLiteral("АБ-522"),
        QStringLiteral("АБс-524"),
        QStringLiteral("АБс-525"),
        QStringLiteral("АБс-526"),
        QStringLiteral("АБс-527")
    };
    return codes;
}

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
        output.appendPlainText(QString()); // Пустая строка перед ФИО.
        output.appendPlainText(QString::fromStdString(student.fullname));
        showGrades(1, student.First);
        showGrades(2, student.Second);
        showGrades(3, student.Third);
    }

    output.appendPlainText(QString());
}

// функция которая заполняет окно данными из файла
void showGroups(QPlainTextEdit& output) {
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

void findGroupFromDialog(QWidget& window, QPlainTextEdit& output) {

    bool accepted = false; // Подтвердил ли пользователь выбор группы.

    const QString groupCode = QInputDialog::getItem(
        &window,
        QStringLiteral("Найти группу"),
        QStringLiteral("Выберите группу:"),
        availableGroupCodes(),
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

void exportSelectedGroup(QWidget& window, const QString& groupCode) {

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

void showExportedGroup(QWidget& window) {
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

void showSortedGroups(QWidget& window, QPlainTextEdit& output) {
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
