#pragma once

#include "report_window.hpp"

class AnalysisWindow final : public ReportWindow {
public:
    explicit AnalysisWindow(QWidget* parent);
private:
    void updateReport() override;
    QComboBox* period;
};
