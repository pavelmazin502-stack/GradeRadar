#include "analysis_actions.hpp"
#include "analysis.hpp"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QStringList>

AnalysisWindow::AnalysisWindow(QWidget* parent)
    : ReportWindow(parent, QStringLiteral("Анализ успеваемости"), true) {
    period = new QComboBox(this);
    period->addItems({QStringLiteral("Все семестры"), QStringLiteral("1-й семестр"),
                      QStringLiteral("2-й семестр"), QStringLiteral("3-й семестр")});
    controls->addWidget(new QLabel(QStringLiteral("Период"), this));
    controls->addWidget(period, 1);
    connect(period, &QComboBox::currentIndexChanged, this, &AnalysisWindow::updateReport);
}

static void appendStatistics(QPlainTextEdit& out, const GradeStatistics& stats) {
    if (!stats.hasGrades()) {
        out.appendPlainText(QStringLiteral("За выбранный период нет оценок."));
        return;
    }
    out.appendPlainText(QStringLiteral("Средний балл: %1").arg(stats.average(), 0, 'f', 2));
    out.appendPlainText(QStringLiteral("Успеваемость: %1%").arg(stats.examRate(), 0, 'f', 2));
    out.appendPlainText(QStringLiteral("Качество знаний: %1%").arg(stats.GradeGoodRate(), 0, 'f', 2));
}

// При выборе всего периода не повторяем один и тот же показатель.
static QString debts(int semester, int selected, int total) {
    if (semester == 0) return QStringLiteral("Задолженности за все семестры: %1").arg(total);
    return QStringLiteral("Задолженности за %1-й семестр: %2\nЗа все семестры: %3")
        .arg(semester).arg(selected).arg(total);
}

static void appendStudentDebts(QPlainTextEdit& out, const Student& student, int semester,
                               const QString& prefix = {}) {
    const int total = countDebts(student);
    const int selected = semester ? collectStatistics(student, semester).failedExams() : total;
    out.appendPlainText(prefix + debts(semester, selected, total));
    if (total >= 4) out.appendPlainText(QStringLiteral("Существует риск отчисления за академическую неуспеваемость."));
}

static void appendRanking(QPlainTextEdit& out, const QString& title, double average,
                          const std::vector<std::string>& names) {
    QStringList students;
    for (const auto& name : names) students << QString::fromStdString(name);
    out.appendPlainText(QStringLiteral("%1 (%2): %3").arg(title).arg(average, 0, 'f', 2)
                        .arg(students.join(QStringLiteral(", "))));
}

void AnalysisWindow::updateReport() {
    const int semester = period->currentIndex();
    const Student* student = selectedStudent();
    const bool all = group.getCode().empty();
    const auto code = all ? QStringLiteral("Все группы") : QString::fromStdString(group.getCode());
    try {
        const auto stats = [&](int periodNumber) {
            if (all) return collectAllGroupsStatistics("data/groups.bin", periodNumber);
            if (student) return collectStatistics(*student, periodNumber);
            return collectGroupStatistics(group, periodNumber);
        };
        const auto selected = stats(semester);
        output->setPlainText(code + QStringLiteral(" · ") + period->currentText());
        if (student) output->appendPlainText(QString::fromStdString(student->fullname));
        appendStatistics(*output, selected);
        if (student) {
            appendStudentDebts(*output, *student, semester);
        } else {
            const int total = semester ? stats(0).failedExams() : selected.failedExams();
            output->appendPlainText(debts(semester, selected.failedExams(), total));
            if (!all) {
                const auto ranking = findStudentAverageExtremes(group, semester);
                if (!ranking.bestStudents.empty()) {
                    appendRanking(*output, QStringLiteral("\nЛучшие студенты"),
                                  ranking.highestAverage, ranking.bestStudents);
                    appendRanking(*output, QStringLiteral("Худшие студенты"),
                                  ranking.lowestAverage, ranking.worstStudents);
                }
                for (const auto& member : group.getStudents()) {
                    appendStudentDebts(*output, member, semester,
                        QStringLiteral("\n%1\n").arg(QString::fromStdString(member.fullname)));
                }
            }
        }
        output->moveCursor(QTextCursor::Start);
    } catch (const std::exception& error) {
        output->setPlainText(QString::fromUtf8(error.what()));
    }
}
