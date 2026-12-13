#pragma once

#include "regression.hpp"
#include <QDialog>
#include <functional>

class QComboBox;
class QLabel;
class QTableWidget;
class QPushButton;

class TrainingWindow final : public QDialog {
public:
    TrainingWindow(QWidget* parent, std::function<void()> onChanged);
    void openList();

private:
    ForecastSubject subject() const;
    void reload();
    void add();
    void remove();
    std::function<void()> changed;
    std::vector<InfoSample> samples;
    QComboBox* subjects;
    QTableWidget* table;
    QLabel* status;
    QPushButton* removeButton;
};
