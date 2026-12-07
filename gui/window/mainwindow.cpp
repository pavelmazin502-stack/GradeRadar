#include "mainwindow.hpp"

#include "analysis_actions.hpp"
#include "forecast_actions.hpp"
#include "grade_tables.hpp"
#include "group_actions.hpp"
#include "group_edit_dialogs.hpp"
#include "storage.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QString>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QSize>

#include <exception>
#include <initializer_list>
#include <filesystem>

MainWindow::MainWindow() {
    setWindowTitle(QStringLiteral("GradeRadar"));
    resize(640, 420);

    resize(1000, 600);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);

    auto* showButton = new QPushButton(QStringLiteral("Список всех студентов "), this);
    auto* addButton = new QPushButton(QStringLiteral("Добавить группу"), this);
    auto* findButton = new QPushButton(QStringLiteral("Найти группу"), this);
    auto* groupsOutput = new QPlainTextEdit(this); // Область вывода групп.
    auto* exportButton = new QPushButton(QStringLiteral("Выгрузить группу"), this);
    auto* showExportButton = new QPushButton(QStringLiteral("Показать выгрузку"), this);
    auto* removeButton = new QPushButton(QStringLiteral("Удалить группу"), this);
    auto* editButton = new QPushButton(QStringLiteral("Изменить оценку студента"), this);
    auto* editGroupButton = new QPushButton(QStringLiteral("Редактировать группу"), this);
    auto* sortButton = new QPushButton(QStringLiteral("Сортировка и фильтрация"), this);
    auto* analysisButton = new QPushButton(QStringLiteral("Анализ группы"), this);
    auto* studentAnalysisButton = new QPushButton(QStringLiteral("Анализ студента"), this);
    auto* allGroupsAnalysisButton = new QPushButton(QStringLiteral("Анализ всех групп"), this);
    auto* trainingButton = new QPushButton(QStringLiteral("Добавить обучающую запись"), this);
    auto* showTrainingButton = new QPushButton(QStringLiteral("Показать обучающие записи"), this);
    auto* removeTrainingButton = new QPushButton(QStringLiteral("Удалить обучающую запись"), this);
    auto* exitButton = new QPushButton(QStringLiteral("Выход"), this);
    auto* circuitryForecastButton = new QPushButton(QStringLiteral("Прогноз на 4 семестр "), this);

    groupsOutput->setReadOnly(true);

    auto* sidebar = new QWidget(this);
    sidebar->setFixedWidth(320);

    auto* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(10);

    auto* groupList = new QListWidget(sidebar);
    groupList->setMaximumHeight(220);

    sidebarLayout->addWidget(new QLabel(QStringLiteral("Учебные группы"), sidebar));
    sidebarLayout->addWidget(groupList);

    auto* tabs = new QTabWidget(sidebar);
    sidebarLayout->addWidget(tabs, 1);
    sidebarLayout->addWidget(exitButton);

    // actions — кнопки, которые разместим на одной вкладке.
    const auto addTab = [tabs](const QString& title,std::initializer_list<QPushButton*> actions) {

        auto* page = new QWidget(tabs);
        auto* pageLayout = new QVBoxLayout(page);

        for (QPushButton* button : actions) {
            button->setMinimumHeight(32);
            pageLayout->addWidget(button);
        }

        pageLayout->addStretch();
        tabs->addTab(page, title);
    };

    addTab(QStringLiteral("Группы"), {showButton, findButton, addButton, editGroupButton, editButton, sortButton, removeButton});
    addTab(QStringLiteral("Выгрузка"), {exportButton, showExportButton});
    addTab(QStringLiteral("Анализ"), {studentAnalysisButton, analysisButton, allGroupsAnalysisButton  });
    addTab(QStringLiteral("Прогноз"), {trainingButton,showTrainingButton,removeTrainingButton,circuitryForecastButton});

    auto* resultsLayout = new QVBoxLayout;
    auto* resultsTitle = new QLabel(QStringLiteral("Результаты"), this);
    resultsTitle->setObjectName(QStringLiteral("resultsTitle"));

    resultsLayout->addWidget(resultsTitle);
    auto* resultPages = new QStackedWidget(this);

    auto* gradesPage = new QWidget(resultPages);
    auto* gradesLayout = new QVBoxLayout(gradesPage);

    auto* semesterBox = new QComboBox(gradesPage);
    semesterBox->addItems({QStringLiteral("1-й семестр"),QStringLiteral("2-й семестр"),QStringLiteral("3-й семестр")});

    auto* gradesTable = new QTableWidget(gradesPage);
    gradesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    gradesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    gradesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    gradesLayout->addWidget(semesterBox);
    gradesLayout->addWidget(gradesTable, 1);

    resultPages->addWidget(gradesPage);
    resultPages->addWidget(groupsOutput);
    resultPages->setCurrentWidget(groupsOutput);

    auto* allStudentsTable = new QTableWidget(resultPages);
    allStudentsTable->setColumnCount(2);
    allStudentsTable->setHorizontalHeaderLabels({QStringLiteral("Номер группы"), QStringLiteral("ФИО")});
    allStudentsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    allStudentsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    allStudentsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    allStudentsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    resultPages->addWidget(allStudentsTable);

    resultsLayout->addWidget(resultPages, 1);

    layout->addWidget(sidebar);
    layout->addLayout(resultsLayout, 1);

    const auto refreshGroupList = [groupList, groupsOutput] {
        groupList->clear();

        try {
            const char* groupsFile = "data/groups.bin";

            if (std::filesystem::exists(groupsFile)) {
                for (const GroupSummary& summary : readGroupSummaries(groupsFile)) {
                    auto* item = new QListWidgetItem(QString::fromStdString(summary.code));
                    item->setSizeHint(QSize(0, 32));
                    groupList->addItem(item);
                }
            }

            if (groupList->count() == 0) {
                groupsOutput->setPlainText(QStringLiteral("Групп пока нет. Нажмите «Добавить группу»."));
                return;
            }

            groupList->sortItems(Qt::AscendingOrder);
        } catch (const std::exception& error) {
            groupsOutput->setPlainText(QString::fromUtf8(error.what()));
        }
    };

    const auto refreshGrades = [groupList, semesterBox, gradesTable, resultPages,gradesPage, groupsOutput, resultsTitle] {
        const QListWidgetItem* selected = groupList->currentItem();
        if (selected == nullptr) {
            return;
        }

        const QString code = selected->text();

        try {
            Group group("", 0);
            if (!findGroup("data/groups.bin", code.toStdString(), group)) {
                groupsOutput->setPlainText(
                    QStringLiteral("Группа %1 не найдена.").arg(code)
                );
                return;
            }

            // У списка индексы 0–2, а номера семестров — 1–3.
            const int semester = semesterBox->currentIndex() + 1;

            fillSemesterTable(*gradesTable, group, semester);
            resultsTitle->setText(QStringLiteral("Группа %1").arg(code));
            resultPages->setCurrentWidget(gradesPage);
        } catch (const std::exception& error) {
            groupsOutput->setPlainText(QString::fromUtf8(error.what()));
        }
    };

    const auto selectedGroupCode = [groupList, groupsOutput] {
        if (const QListWidgetItem* selected = groupList->currentItem()) {
            return selected->text();
        }

        groupsOutput->setPlainText(QStringLiteral("Сначала выберите группу в списке слева."));
    
        return QString();
    };

    QObject::connect(groupList, &QListWidget::currentTextChanged,this, refreshGrades);

    QObject::connect(semesterBox, &QComboBox::currentIndexChanged,this, refreshGrades);

    QObject::connect(groupsOutput, &QPlainTextEdit::textChanged, this,[resultPages, groupsOutput, resultsTitle] {
        resultsTitle->setText(QStringLiteral("Результаты"));
        resultPages->setCurrentWidget(groupsOutput);
    });

    refreshGroupList();
    
    if (groupList->count() > 0){
        groupList -> setCurrentRow(0);
    }

    QObject::connect(showButton, &QPushButton::clicked, this,[allStudentsTable, resultPages, resultsTitle, groupsOutput] {

        try {
            fillAllStudentsTable(*allStudentsTable);
            if (allStudentsTable->rowCount() == 0) {
                groupsOutput->setPlainText(QStringLiteral("В группах пока нет студентов."));
                return;
            }

            resultsTitle->setText(QStringLiteral("Все студенты"));
            resultPages->setCurrentWidget(allStudentsTable);

        } catch (const std::exception& error) {

            groupsOutput->setPlainText(QString::fromUtf8(error.what()));
            }
        }
    );

    QObject::connect(addButton, &QPushButton::clicked, this,[this, groupsOutput, refreshGroupList] {
        addGroupFromDialog(*this, *groupsOutput);
        refreshGroupList();
    });

    QObject::connect(findButton, &QPushButton::clicked, this, [this, groupsOutput] {
    findGroupFromDialog(*this, *groupsOutput);
    });

    QObject::connect(exportButton, &QPushButton::clicked, this,[this, selectedGroupCode] {
        const QString code = selectedGroupCode();
        if (!code.isEmpty()) {
            exportSelectedGroup(*this, code);
        }
    });

    QObject::connect(showExportButton, &QPushButton::clicked, this, [this] {
    showExportedGroup(*this);
    });

    QObject::connect(removeButton, &QPushButton::clicked, this,[this, groupsOutput, refreshGroupList] {
    removeGroupFromDialog(*this, *groupsOutput);
    refreshGroupList();
    });

    QObject::connect(editButton, &QPushButton::clicked, this,[this, selectedGroupCode, refreshGrades] {
        const QString code = selectedGroupCode();
        if (!code.isEmpty() && editSelectedGroupGrade(*this, code)) {
            refreshGrades();
        }
    });

    QObject::connect(editGroupButton, &QPushButton::clicked, this,[this, selectedGroupCode, refreshGrades] {
        const QString code = selectedGroupCode();
        if (!code.isEmpty() && editSelectedGroup(*this, code)) {
            refreshGrades();
        }
    });

    QObject::connect(sortButton, &QPushButton::clicked, this, [this, groupsOutput] {
    showSortedGroups(*this, *groupsOutput);
    });

    QObject::connect(analysisButton, &QPushButton::clicked, this,[this, groupList, groupsOutput] {
        const QListWidgetItem* selected = groupList->currentItem();

        if (selected == nullptr) {
            groupsOutput->setPlainText(QStringLiteral("Сначала выберите группу в списке слева."));
            return;
        }
        showGroupAnalysis(*this, *groupsOutput, selected->text());
    }); 
    QObject::connect(studentAnalysisButton, &QPushButton::clicked, this,[this, groupList, groupsOutput] {
        const QListWidgetItem* selected = groupList->currentItem();

        if (selected == nullptr) {
            groupsOutput->setPlainText(QStringLiteral("Сначала выберите группу в списке слева."));
            return;
        }

        showStudentAnalysis(*this, *groupsOutput, selected->text());
    });     
    QObject::connect(allGroupsAnalysisButton, &QPushButton::clicked, this,[this, groupsOutput] { showAllGroupsAnalysis(*this, *groupsOutput);});

    QObject::connect(trainingButton, &QPushButton::clicked, this, [this] {addTrainingSampleFromDialog(*this);});

    QObject::connect(showTrainingButton, &QPushButton::clicked, this,[this, groupsOutput] {showTrainingSamplesFromDialog(*this, *groupsOutput);});

    QObject::connect(removeTrainingButton, &QPushButton::clicked, this,[this] {removeTrainingSampleFromDialog(*this);});

    QObject::connect(exitButton, &QPushButton::clicked, this, &QWidget::close);

    QObject::connect(circuitryForecastButton, &QPushButton::clicked, this,[this, groupList, groupsOutput] {

        const QListWidgetItem* selected = groupList->currentItem();

        if (selected == nullptr) {
            groupsOutput->setPlainText(QStringLiteral("Сначала выберите группу в списке слева."));
            return;
        }

        showStudentForecast(*this, *groupsOutput, selected->text());
    });

    QObject::connect(groupList, &QListWidget::itemClicked, this, refreshGrades);

    setStyleSheet(QStringLiteral(R"(
        QWidget {
            background: #151D2B;
            color: #E8EEF7;
        }

        QListWidget, QPlainTextEdit, QTabWidget::pane {
            background: #1D283A;
            border: 1px solid #34445C;
            border-radius: 6px;
        }

        QListWidget::item {
            padding: 0 10px;
        }
        QListWidget {
            outline: 0;
        }

        QListWidget::item:selected, QTabBar::tab:selected {
            background: #156E75;
            color: #FFFFFF;
        }

        QTabBar::tab, QPushButton {
            background: #26354B;
            color: #E8EEF7;
            border: 1px solid #425370;
            padding: 6px 9px;
        }

        QPushButton:hover {
            background: #344762;
        }

        QLabel#resultsTitle {
            font-size: 20px;
            font-weight: bold;
        }
    )"));
}