#pragma once

#include <QDialog>
#include "structure.hpp"

class QComboBox;
class QHBoxLayout;
class QPlainTextEdit;

// Общее окно выбора группы и студента. В памяти держим только выбранную группу.
class ReportWindow : public QDialog {
public:
    void openFor(const QString& code);
    void refresh();

protected:
    ReportWindow(QWidget* parent, const QString& title, bool allowTotals);
    virtual void updateReport() = 0;

    Group group{"", 0};
    const Student* selectedStudent() const;
    QHBoxLayout* controls;
    QPlainTextEdit* output;

private:
    void loadGroup();
    void loadGroups(const QString& preferred);
    QWidget* actions;
    QComboBox* groups;
    QComboBox* students;
    bool totals;
};
