#include "analysis_actions.hpp"

#include "analysis.hpp"
#include "storage.hpp"
#include "student_dialogs.hpp"

#include <QInputDialog>
#include <QPlainTextEdit>
#include <QString>

#include <cstddef>
#include <exception>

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

void showGroupAnalysis(QWidget& window, QPlainTextEdit& output, const QString& groupCode) {

    bool accepted = false; // Подтвердил ли пользователь выбор.

    const int semester = QInputDialog::getInt(
        &window,
        QStringLiteral("Период анализа"),
        QStringLiteral("Введите номер семестра (0 — все семестры):"),
        0, 0, 3, 1, &accepted
    );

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

        const StudentAverageExtremes ranking = findStudentAverageExtremes(group, semester);
        
        if (!ranking.bestStudents.empty()) {
            const auto appendStudents = [&output](
                const QString& title,
                double average,
                const std::vector<std::string>& names
            ) {
                output.appendPlainText(
                    QStringLiteral("\n%1 (средний балл: %2)")
                        .arg(title)
                        .arg(average, 0, 'f', 2)
                );
                for (const std::string& name : names) {
                    output.appendPlainText(QString::fromStdString(name));
                }
            };

            appendStudents(
                QStringLiteral("Лучшие студенты"),
                ranking.highestAverage,
                ranking.bestStudents
            );
            appendStudents(
                QStringLiteral("Худшие студенты"),
                ranking.lowestAverage,
                ranking.worstStudents
            );
        }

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

void showStudentAnalysis(QWidget& window, QPlainTextEdit& output, const QString& groupCode) {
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

void showAllGroupsAnalysis(QWidget& window, QPlainTextEdit& output) {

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
