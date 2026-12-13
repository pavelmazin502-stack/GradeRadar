#include "report_window.hpp"
#include "storage.hpp"
#include <filesystem>
#include <system_error>

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <stdexcept>

ReportWindow::ReportWindow(QWidget* parent, const QString& title, bool allowTotals): QDialog(parent), totals(allowTotals) {

    setWindowTitle(title + QStringLiteral(" — GradeRadar"));
    resize(760, 490);

    auto* layout = new QVBoxLayout(this);
    auto* heading = new QLabel(title, this);
    heading->setObjectName(QStringLiteral("resultsTitle"));
    layout->addWidget(heading);

    auto* form = new QFormLayout;
    groups = new QComboBox(this);
    students = new QComboBox(this);
    form->addRow(QStringLiteral("Группа"), groups);
    form->addRow(QStringLiteral("Студент"), students);

    layout->addLayout(form);

    actions = new QWidget(this);
    controls = new QHBoxLayout(actions);
    controls->setContentsMargins(0, 0, 0, 0);

    layout->addWidget(actions);

    output = new QPlainTextEdit(this);
    output->setReadOnly(true);
    output->setStyleSheet(QStringLiteral("QPlainTextEdit { padding: 8px; font-size: 14px; }"));
    
    layout->addWidget(output, 1);

    connect(groups, &QComboBox::currentIndexChanged, this, &ReportWindow::loadGroup);
    connect(students, &QComboBox::currentIndexChanged, this, [this] { updateReport(); });
}

void ReportWindow::openFor(const QString& code) {
    if (!isVisible() || (!code.isEmpty() && groups->currentData().toString() != code)) {
        loadGroups(code);
    }
    showNormal();
    raise();
    activateWindow();
}

void ReportWindow::refresh() {
    if (isVisible()) loadGroups(groups->currentData().toString());
}

void ReportWindow::loadGroups(const QString& preferred) {
    const QSignalBlocker block(groups);
    groups->clear();
    try {

        std::error_code error;
        const bool exists = std::filesystem::exists("data/groups.bin", error);

        if (error) {
            throw std::runtime_error("Не удалось проверить файл групп. Проверьте путь и права доступа.");
        }
        if (exists) {
            for (const auto& summary : readGroupSummaries("data/groups.bin")) {
                const auto code = QString::fromStdString(summary.code);
                groups->addItem(code, code);
            }
        }

        if (groups->count() && totals) {
            groups->insertItem(0, QStringLiteral("Все группы"), QString());
        }
        const int index = groups->findData(preferred);
        if (index >= 0) groups->setCurrentIndex(index);
        loadGroup();

    } catch (const std::exception& error) {
        groups->clear();
        loadGroup();
        output->setPlainText(QString::fromUtf8(error.what()));
    }
}

void ReportWindow::loadGroup() {

    const QSignalBlocker block(students);
    students->clear();
    students->setEnabled(false);
    group = Group("", 0);
    actions->setEnabled(false);

    if (groups->currentIndex() < 0) {

        output->setPlainText(QStringLiteral("Сначала добавьте учебную группу в главном окне."));
        return;
    }

    const auto code = groups->currentData().toString();
    if (!code.isEmpty()) {
        try {
            if (!findGroup("data/groups.bin", code.toStdString(), group)) {
                throw std::runtime_error("Группа больше не существует. Откройте окно заново.");
            }

            if (totals){
                students->addItem(QStringLiteral("Вся группа"), -1);
            }

            int index = 0;

            for (const auto& student : group.getStudents()) {
                students->addItem(QStringLiteral("%1. %2").arg(index + 1).arg(QString::fromStdString(student.fullname)), index);
                ++index;
            }
            students->setEnabled(index > 0);

        } catch (const std::exception& error) {

            output->setPlainText(QString::fromUtf8(error.what()));
            return;
        }
    }
    actions->setEnabled(true);
    updateReport();
}

const Student* ReportWindow::selectedStudent() const {
    if (students->currentIndex() < 0){
        return nullptr;
    }
    
    const int index = students->currentData().toInt();
    return index < 0 ? nullptr : &group.getStudents().at(static_cast<std::size_t>(index));
}
