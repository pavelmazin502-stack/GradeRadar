#include "training_window.hpp"
#include "forecast_subjects.hpp"
#include "storage.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <utility>

static bool readTrainingSampleFromDialog(QWidget& window, const ForecastSettings& settings,InfoSample& sample) {

    const auto& target = settings.name;
    const auto& inputNames = settings.inputs;

    QDialog dialog(&window);
    dialog.setWindowTitle(QStringLiteral("Обучающая запись — %1").arg(target));

    auto* form = new QFormLayout(&dialog);

    // label — подпись поля. В списке храним числовые оценки от 2 до 5
    const auto addGradeField = [form, &dialog](const QString& label) {
        auto* field = new QComboBox(&dialog);

        for (int grade = 2; grade <= 5; ++grade) {
            field->addItem(QString::number(grade), grade);
        }

        field->setPlaceholderText(QStringLiteral("Выберите оценку"));
        field->setCurrentIndex(-1);
        form->addRow(label, field);

        return field;
    };

    std::vector<QComboBox*> inputFields; // Поля для входных оценок
    for (const QString& inputName : inputNames) {
        inputFields.push_back(addGradeField(inputName));
    }

    auto* actualField = addGradeField(QStringLiteral("Фактическая оценка за 4-й семестр"));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        bool allGradesSelected = actualField->currentIndex() >= 0;

        for (const QComboBox* field : inputFields) {
            allGradesSelected = allGradesSelected && field->currentIndex() >= 0;
        }

        if (!allGradesSelected) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Обучающая запись"),
                QStringLiteral("Выберите все оценки, включая фактическую.")
            );
            return;
        }

        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    sample.Grades.clear();
    for (const QComboBox* field : inputFields) {
        sample.Grades.push_back(field->currentData().toInt());
    }

    sample.actualGrade = actualField->currentData().toInt();

    return true;
}

TrainingWindow::TrainingWindow(QWidget* parent, std::function<void()> onChanged) : QDialog(parent), changed(std::move(onChanged)) {

    setWindowTitle(QStringLiteral("Обучающие записи — GradeRadar"));
    resize(840, 470);

    auto* layout = new QVBoxLayout(this);
    auto* heading = new QLabel(QStringLiteral("Обучающие записи"), this);

    heading->setObjectName(QStringLiteral("resultsTitle"));
    layout->addWidget(heading);
    subjects = new QComboBox(this);

    for (const auto& settings : forecastSettings()){
        subjects->addItem(settings.name);
    }

    layout->addWidget(subjects);
    table = new QTableWidget(this);

    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setMinimumHeight(58);
    layout->addWidget(table, 1);

    status = new QLabel(this);
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(status);

    auto* buttons = new QHBoxLayout;
    auto* addButton = new QPushButton(QStringLiteral("Добавить запись"), this);
    removeButton = new QPushButton(QStringLiteral("Удалить выбранную запись"), this);

    removeButton->setEnabled(false);
    buttons->addWidget(addButton);
    buttons->addWidget(removeButton);
    layout->addLayout(buttons);
    
    connect(subjects, &QComboBox::currentIndexChanged, this, &TrainingWindow::reload);
    connect(table, &QTableWidget::itemSelectionChanged, this, [this] {
        removeButton->setEnabled(!table->selectedItems().empty());
    });
    connect(addButton, &QPushButton::clicked, this, &TrainingWindow::add);
    connect(removeButton, &QPushButton::clicked, this, &TrainingWindow::remove);
}

void TrainingWindow::openList() {
    reload();
    showNormal();
    raise();
    activateWindow();
}

ForecastSubject TrainingWindow::subject() const {

    return forecastSettings().at(subjects->currentIndex()).subject;
}

void TrainingWindow::reload() {

    samples.clear();
    table->setRowCount(0);
    removeButton->setEnabled(false);
    auto headers = forecastSettings().at(subjects->currentIndex()).inputs;

    for (auto& label : headers){
        label.replace(QStringLiteral(" — "), QStringLiteral("\n"));
    }

    headers << QStringLiteral("Факт за 4-й семестр");
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);

    try {
        samples = readTrainingSamples("data/training.bin", subject());
        table->setRowCount(static_cast<int>(samples.size()));

        for (int row = 0; row < table->rowCount(); ++row) {
            const auto& sample = samples[row];
            for (int col = 0; col < table->columnCount(); ++col) {

                const int grade = col == table->columnCount() - 1 ? sample.actualGrade : sample.Grades.at(col);
                auto* item = new QTableWidgetItem(QString::number(grade));

                item->setTextAlignment(Qt::AlignCenter);
                table->setItem(row, col, item);
            }
        }
        status->setText(samples.empty() ? QStringLiteral("По этой дисциплине записей пока нет.") : QStringLiteral("Обучающих записей: %1").arg(samples.size()));
    } catch (const std::exception& error) {

        status->setText(QString::fromUtf8(error.what()));
    }
}

void TrainingWindow::add() {
    InfoSample sample{};

    if (!readTrainingSampleFromDialog(*this, forecastSettings().at(subjects->currentIndex()), sample)){
        return;
    }

    try {
        appendTrainingSample("data/training.bin", subject(), sample);
        reload();
        table->scrollToBottom();
        changed();

    } catch (const std::exception& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка сохранения"), QString::fromUtf8(error.what()));
    }
}

void TrainingWindow::remove() {

    const int row = table->currentRow();

    if (row < 0 || table->selectedItems().empty()){
        return;
    }

    if (QMessageBox::question(this, QStringLiteral("Удалить запись"),
            QStringLiteral("Удалить запись № %1 по дисциплине «%2»?").arg(row + 1)
                .arg(subjects->currentText()), QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes){
                return;
            }
    try {
        if (!removeTrainingSample("data/training.bin", subject(), row, samples.at(row))) {

            QMessageBox::information(this, QStringLiteral("Запись не удалена"), QStringLiteral("Список записей изменился. Выберите запись заново."));
        }
        
        reload();
        changed();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка удаления"), QString::fromUtf8(error.what()));
        reload();
    }
}
