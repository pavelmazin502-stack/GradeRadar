#include "student_dialogs.hpp"

#include <QInputDialog>
#include <QMessageBox>
#include <QString>
#include <QStringList>

// students — студенты выбранной группы.
// studentIndex — сюда запишем индекс выбранного студента.
bool chooseStudent(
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
