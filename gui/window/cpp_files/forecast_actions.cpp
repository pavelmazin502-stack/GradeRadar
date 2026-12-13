#include "forecast_actions.hpp"
#include "forecast_subjects.hpp"
#include "storage.hpp"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>

#include <cmath>

// inputNames — названия входных предметов в порядке оценок.
// weights — начальные веса. После подтверждения сюда попадут выбранные веса.
static bool readForecastWeights(QWidget& window,const QString& title,const QStringList& inputNames, std::vector<double>& weights) {

    if (weights.size() == 1) {
        return true; // Для единственной оценки вес равен 1.
    }

    QDialog dialog(&window);
    dialog.setWindowTitle(title);

    auto* form = new QFormLayout(&dialog);
    std::vector<QDoubleSpinBox*> fields; // По одному полю на вес.

    for (std::size_t index = 0; index < weights.size(); ++index) {
        auto* field = new QDoubleSpinBox(&dialog);
        field->setRange(0.0, 1.0);
        field->setDecimals(3);
        field->setSingleStep(0.1);
        field->setValue(weights[index]);

        form->addRow(
            QStringLiteral("Выберите вес от 0 до 1 — %1")
                .arg(inputNames[static_cast<qsizetype>(index)]),
            field
        );
        fields.push_back(field);
    }

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog
    );
    form->addRow(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        double total = 0.0; // Сумма введённых весов.
        for (const QDoubleSpinBox* field : fields) {
            total += field->value();
        }

        if (std::abs(total - 1.0) > 1e-9) {
            QMessageBox::warning(
                &dialog, QStringLiteral("Проверьте веса"),
                QStringLiteral("Сумма весов должна быть равна 1.")
            );
            return;
        }

        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    for (std::size_t index = 0; index < weights.size(); ++index) {
        weights[index] = fields[index]->value();
    }

    return true;
}

static void appendForecast(
    QWidget& window,
    QPlainTextEdit& output,
    const Student& student,
    ForecastSubject subject,
    const QString& title,
    const QStringList& inputNames,
    std::vector<double> weights
) {
    try {
        const std::vector<int> grades = getForecastGrades(student, subject);

        for (std::size_t index = 0; index < grades.size(); ++index) {
            if (grades[index] == 0) {
                output.appendPlainText(
                    QStringLiteral("%1 — не выставлена оценка по предмету «%2».")
                        .arg(title)
                        .arg(inputNames[static_cast<qsizetype>(index)])
                );
                return;
            }
        }

        const std::vector<InfoSample> samples =
            readTrainingSamples("data/training.bin", subject);

        if (samples.size() < 2) {
            output.appendPlainText(
                QStringLiteral("%1 — нужны хотя бы две обучающие записи.").arg(title)
            );
            return;
        }

        if (!readForecastWeights(window, title, inputNames, weights)) {
            output.appendPlainText(
                QStringLiteral("%1 — расчёт отменён.").arg(title)
            );
            return;
        }

        const RegressionModel model = RegressionModel::StudyModel(samples, weights);
        const double forecast = model.gradeReturn(grades);

        output.appendPlainText(
            QStringLiteral("%1 — прогноз: %2").arg(title).arg(forecast, 0, 'f', 2)
        );
    } catch (const std::exception& error) {
        output.appendPlainText(
            QStringLiteral("%1 — %2").arg(title).arg(QString::fromUtf8(error.what()))
        );
    }
}

ForecastWindow::ForecastWindow(QWidget* parent)
    : ReportWindow(parent, QStringLiteral("Прогноз на 4-й семестр"), false) {
    calculateButton = new QPushButton(QStringLiteral("Рассчитать прогноз"), this);
    controls->addWidget(calculateButton);
    connect(calculateButton, &QPushButton::clicked, this, &ForecastWindow::calculate);
}

void ForecastWindow::updateReport() {
    const bool ready = selectedStudent() != nullptr;
    calculateButton->setEnabled(ready);
    output->setPlainText(ready
        ? QStringLiteral("Нажмите «Рассчитать прогноз». Для каждой дисциплины нужны "
                         "входные оценки и минимум две обучающие записи.")
        : QStringLiteral("В выбранной группе пока нет студентов."));
}

void ForecastWindow::trainingChanged() {
    if (isVisible() && selectedStudent()) {
        output->setPlainText(QStringLiteral("Обучающие записи изменились. Рассчитайте прогноз заново."));
    }
}

void ForecastWindow::calculate() {
    const auto* student = selectedStudent();
    if (!student) return;
    output->setPlainText(QStringLiteral("%1 · %2\n").arg(QString::fromStdString(group.getCode()))
                         .arg(QString::fromStdString(student->fullname)));
    for (const auto& settings : forecastSettings()) {
        appendForecast(*this, *output, *student, settings.subject,
                       settings.name, settings.inputs, settings.weights);
    }
}
