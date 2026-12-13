#include "grade_tables.hpp"

#include "structure.hpp"
#include "storage.hpp"

#include <fstream>
#include <stdexcept>

#include <QAbstractItemView>
#include <QDialog>
#include <QHeaderView>
#include <QString>
#include <QTableWidget>
#include <QVBoxLayout>

const QStringList& gradeTableHeaders() {
    static const QStringList headers = {
        QStringLiteral("ФИО"),
        QStringLiteral("Математический анализ\n1-й семестр"),
        QStringLiteral("Линейная алгебра\n1-й семестр"),
        QStringLiteral("Информатика\n1-й семестр"),
        QStringLiteral("История России\n1-й семестр"),
        QStringLiteral("Теория вероятностей и математическая статистика\n2-й семестр"),
        QStringLiteral("Программирование\n2-й семестр"),
        QStringLiteral("Математический анализ\n2-й семестр"),
        QStringLiteral("Программирование\n3-й семестр"),
        QStringLiteral("Электротехника\n3-й семестр"),
        QStringLiteral("Английский язык\n3-й семестр"),
        QStringLiteral("Основы информационной безопасности\n3-й семестр")
    };
    return headers;
}

// parent — главное окно, group — группа, которую нашли в файле.
void showGroupTable(QWidget& parent, const Group& group) {
    QDialog dialog(&parent);
    dialog.setWindowTitle(
        QStringLiteral("Группа %1").arg(QString::fromStdString(group.getCode()))
    );
    dialog.resize(1050, 400);

    auto* layout = new QVBoxLayout(&dialog);
    auto* table = new QTableWidget(&dialog);

    table->setColumnCount(static_cast<int>(gradeTableHeaders().size()));
    table->setHorizontalHeaderLabels(gradeTableHeaders());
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

    table->sortItems(0, Qt::AscendingOrder);

    layout->addWidget(table);
    dialog.exec();
}

void fillSemesterTable(QTableWidget& table, const Group& group, int semester) {
    // После ФИО предметы начинаются со столбцов 1, 5 и 8.
    const int firstColumns[] = {1, 5, 8};
    const int gradeCounts[] = {4, 3, 4};
    const int semesterIndex = semester - 1; // Номер семестра переводим в индекс.

    QStringList headers{QStringLiteral("ФИО")};

    for (int index = 0; index < gradeCounts[semesterIndex]; ++index) {
        const QString heading = gradeTableHeaders()[firstColumns[semesterIndex] + index];
        // В старом заголовке после переноса строки указан семестр.
        QString title = heading.section(QLatin1Char('\n'), 0, 0);
        if (title.size() > 18) {
            const auto split = title.lastIndexOf(' ', title.size() / 2 + 2);
            if (split > 0) title[split] = QLatin1Char('\n');
        }
        headers.append(title);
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
    table.sortItems(0, Qt::AscendingOrder);
}

void fillAllStudentsTable(QTableWidget& table) {
    std::ifstream input("data/groups.bin", std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть data/groups.bin.");
    }

    readFileHeader(input);
    table.setRowCount(0);

    Group group("", 0);
    while (readNextGroup(input, group)) {
        const QString code = QString::fromStdString(group.getCode());

        for (const Student& student : group.getStudents()) {
            const int row = table.rowCount();
            table.insertRow(row);
            table.setItem(row, 0, new QTableWidgetItem(code));
            table.setItem(
                row, 1, new QTableWidgetItem(QString::fromStdString(student.fullname))
            );
        }
    }

    table.sortItems(1, Qt::AscendingOrder);
    table.sortItems(0, Qt::AscendingOrder);
}