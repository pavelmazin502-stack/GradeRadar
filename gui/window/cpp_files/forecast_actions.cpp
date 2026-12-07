#include "forecast_actions.hpp"

#include "regression.hpp"
#include "storage.hpp"
#include "student_dialogs.hpp"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QString>
#include <QStringList>

#include <cmath>
#include <cstddef>
#include <exception>
#include <vector>
#include <string>

// subject — прогнозируемый предмет, sample — запись, которую заполняем.
static bool readTrainingSampleFromDialog(QWidget& window,ForecastSubject subject,InfoSample& sample) {

    QString target;         // Название предмета на 4-м семестре.
    QStringList inputNames; // Входные предметы в порядке хранения оценок.

    switch (subject) {
        case ForecastSubject::Circuitry:
            target = QStringLiteral("Электротехника и схемотехника");
            inputNames = {
                QStringLiteral("Электротехника — 3-й семестр")
            };
            break;

        case ForecastSubject::Programming:
            target = QStringLiteral("Технологии и методы программирования");
            inputNames = {
                QStringLiteral("Программирование — 2-й семестр"),
                QStringLiteral("Программирование — 3-й семестр")
            };
            break;

        case ForecastSubject::MathLogic:
            target = QStringLiteral("Математическая логика и теория алгоритмов");
            inputNames = {
                QStringLiteral("Матанализ — 1-й семестр"),
                QStringLiteral("Матанализ — 2-й семестр"),
                QStringLiteral("Теория вероятностей и матстатистика — 2-й семестр")
            };
            break;

        case ForecastSubject::OsSecurity:
            target = QStringLiteral("Безопасность операционных систем");
            inputNames = {
                QStringLiteral("ОИБ — 3-й семестр"),
                QStringLiteral("Электротехника — 3-й семестр")
            };
            break;
    }

    QDialog dialog(&window);
    dialog.setWindowTitle(QStringLiteral("Обучающая запись — %1").arg(target));

    auto* form = new QFormLayout(&dialog);

    // label — подпись поля. В списке храним числовые оценки от 2 до 5.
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

    std::vector<QComboBox*> inputFields; // Поля для входных оценок.
    for (const QString& inputName : inputNames) {
        inputFields.push_back(addGradeField(inputName));
    }

    auto* actualField =
        addGradeField(QStringLiteral("Фактическая оценка за 4-й семестр"));

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog
    );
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

// Порядок названий совпадает со значениями ForecastSubject.
static const QStringList& trainingSubjects() {
    static const QStringList subjects = {
        QStringLiteral("Электротехника и схемотехника"),
        QStringLiteral("Технологии и методы программирования"),
        QStringLiteral("Математическая логика и теория алгоритмов"),
        QStringLiteral("Безопасность операционных систем")
    };

    return subjects;
}

static bool chooseTrainingSubject(QWidget& window,const QString& title,ForecastSubject& subject) {

    const QStringList& subjects = trainingSubjects();
    bool accepted = false;

    const QString choice = QInputDialog::getItem(
        &window, title, QStringLiteral("Выберите дисциплину:"),
        subjects, 0, false, &accepted
    );

    const auto position = subjects.indexOf(choice);
    if (!accepted || position < 0) {
        return false;
    }

    subject = static_cast<ForecastSubject>(position);
    return true;
}

static QStringList formatTrainingSamples(const std::vector<InfoSample>& samples) {
    QStringList choices;

    for (const InfoSample& sample : samples) {
        QStringList grades;
        for (int grade : sample.Grades) {
            grades.append(QString::number(grade));
        }

        choices.append(
            QStringLiteral("%1. %2 → %3")
                .arg(choices.size() + 1)
                .arg(grades.join(QStringLiteral(", ")))
                .arg(sample.actualGrade)
        );
    }

    return choices;
}

void showTrainingSamplesFromDialog(QWidget& window, QPlainTextEdit& output) {

    ForecastSubject subject{};
    if (!chooseTrainingSubject(window, QStringLiteral("Обучающие записи"), subject)) {
        return;
    }

    try {
        const auto samples = readTrainingSamples("data/training.bin", subject);
        output.setPlainText(trainingSubjects().at(static_cast<qsizetype>(subject)));

        if (samples.empty()) {
            output.appendPlainText(QStringLiteral("Для этой дисциплины пока нет записей."));
            return;
        }

        output.appendPlainText(QStringLiteral("Входные оценки → фактическая оценка"));
        output.appendPlainText(formatTrainingSamples(samples).join(QLatin1Char('\n')));
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}

void removeTrainingSampleFromDialog(QWidget& window) {
    const QString title = QStringLiteral("Удалить обучающую запись");
    ForecastSubject subject{};

    if (!chooseTrainingSubject(window, title, subject)) {
        return;
    }

    try {
        const std::string path = "data/training.bin";
        const auto samples = readTrainingSamples(path, subject);

        if (samples.empty()) {
            QMessageBox::information(
                &window, title, QStringLiteral("Для этой дисциплины пока нет записей.")
            );
            return;
        }

        const QStringList choices = formatTrainingSamples(samples);
        bool accepted = false;
        const QString selected = QInputDialog::getItem(
            &window, title, QStringLiteral("Выберите запись для удаления:"),
            choices, 0, false, &accepted
        );

        const auto position = choices.indexOf(selected);
        if (!accepted || position < 0) {
            return;
        }

        if (QMessageBox::question(
                &window, title, QStringLiteral("Удалить запись «%1»?").arg(selected),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No
            ) != QMessageBox::Yes) {
            return;
        }

        const auto index = static_cast<std::size_t>(position);
        if (!removeTrainingSample(path, subject, index, samples[index])) {
            QMessageBox::warning(
                &window, title,
                QStringLiteral("Выбранная запись уже изменилась. Откройте список заново.")
            );
            return;
        }

        QMessageBox::information(&window, title, QStringLiteral("Запись удалена."));
    } catch (const std::exception& error) {
        QMessageBox::warning(&window, title, QString::fromUtf8(error.what()));
    }
}

void addTrainingSampleFromDialog(QWidget& window) {
    
    ForecastSubject subject{};
    
    if (!chooseTrainingSubject(window, QStringLiteral("Обучающая запись"), subject)) {
        return;
    }

    InfoSample sample{}; // Запись, которую заполнит форма.
    if (!readTrainingSampleFromDialog(window, subject, sample)) {
        return;
    }

    try {
        appendTrainingSample("data/training.bin", subject, sample);
        QMessageBox::information(
            &window,
            QStringLiteral("Обучающая запись"),
            QStringLiteral("Запись сохранена в data/training.bin.")
        );
    } catch (const std::exception& error) {
        QMessageBox::warning(
            &window,
            QStringLiteral("Ошибка сохранения"),
            QString::fromUtf8(error.what())
        );
    }
}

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

void showStudentForecast(QWidget& window,QPlainTextEdit& output,const QString& groupCode) {

    try {
        Group group("", 0); // Сюда читаем выбранную группу.

        if (!findGroup("data/groups.bin", groupCode.toStdString(), group)) {
            output.setPlainText(
                QStringLiteral("Группа %1 не найдена.").arg(groupCode)
            );
            return;
        }

        const auto& students = group.getStudents();
        std::size_t studentIndex = 0;

        if (!chooseStudent(window, students, studentIndex)) {
            return;
        }

        const Student& student = students[studentIndex];

        output.setPlainText(QStringLiteral("%1 — группа %2\nПрогноз на 4-й семестр").arg(QString::fromStdString(student.fullname)).arg(groupCode));

        appendForecast(window, output, student, ForecastSubject::Circuitry,QStringLiteral("Электротехника и схемотехника"),{QStringLiteral("Электротехника — 3-й семестр")},{1.0});

        appendForecast(window, output, student, ForecastSubject::Programming,QStringLiteral("Технологии и методы программирования"),{QStringLiteral("Программирование — 2-й семестр"),QStringLiteral("Программирование — 3-й семестр")},{0.4, 0.6});

        appendForecast(
            window, output, student, ForecastSubject::MathLogic,
            QStringLiteral("Математическая логика и теория алгоритмов"),
            {
            QStringLiteral("Матанализ — 1-й семестр"),
            QStringLiteral("Матанализ — 2-й семестр"),
            QStringLiteral("Теория вероятностей — 2-й семестр")
        },
        {0.3, 0.5, 0.2}
        );

        appendForecast(
            window, output, student, ForecastSubject::OsSecurity,
            QStringLiteral("Безопасность операционных систем"),
            {
            QStringLiteral("ОИБ — 3-й семестр"),
            QStringLiteral("Электротехника — 3-й семестр")
        },
        {0.6, 0.4}
        );
    } catch (const std::exception& error) {
        output.setPlainText(QString::fromUtf8(error.what()));
    }
}
