#pragma once

#include "report_window.hpp"

class QPushButton;

class ForecastWindow final : public ReportWindow {
public:
    explicit ForecastWindow(QWidget* parent);
    void trainingChanged();
private:
    void updateReport() override;
    void calculate();
    QPushButton* calculateButton;
};
