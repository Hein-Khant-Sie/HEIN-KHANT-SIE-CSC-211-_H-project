#include "mainwindow.h"
#include "database.h"

#include "schedulepreview.h"
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTime>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QMenu>
#include <QAction>



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildInterface();
}

void MainWindow::buildInterface()
{
    setWindowTitle("Join Link");
    resize(1040, 560);

    QWidget *central = new QWidget(this);

    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(14);


    QLabel *title = new QLabel(
        "Join Link", central);


    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);


    QLabel *subtitle = new QLabel(
        "Estimate potential instructors using historical "
        "course schedules.", central);

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    //Input
    QFormLayout *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);

    courseInput = new QLineEdit(central);
    courseInput->setPlaceholderText("e.g. CSC211");
    courseInput->setMaxLength(10);
    courseInput->setMaximumWidth(200);

    form->addRow("Course number:", courseInput);

    //Semester Selection

    semesterInput = new QComboBox(central);

    semesterInput->addItem("Spring 2027");
    semesterInput->addItem("Fall 2027");
    semesterInput->addItem("Spring 2028");
    semesterInput->addItem("Fall 2028");

    semesterInput->setMaximumWidth(200);

    form->addRow("Target semester:", semesterInput);
    auto *instructionTypeButton = new QPushButton("Select types", central);
    instructionTypeMenu = new QMenu(instructionTypeButton);

    const QStringList instructionTypes = {
        "In Person",
        "Online Asynchronous",
        "Online Synchronous",
        "Online Mix",
        "Hybrid Asynchronous",
        "Hybrid Synchronous",
        "HyField",
        "HyFlex"
    };

    for (const QString &type : instructionTypes) {
        auto *option = instructionTypeMenu->addAction(type);
        option->setCheckable(true);
        option->setChecked(true);
    }

    instructionTypeButton->setMenu(instructionTypeMenu);
    form->addRow("Instruction Type:", instructionTypeButton);


    QHBoxLayout *daysLayout = new QHBoxLayout();

    const QStringList dayNames = {
        "M", "T", "W", "Th", "F"
    };

    for (const QString &day : dayNames) {

        QPushButton *box = new QPushButton(day, central);

        box->setCheckable(true);
        box->setFixedSize(45, 35);

        box->setStyleSheet(
            "QPushButton {"
            "border: 1px solid gray;"
            "border-radius: 6px;"
            "}"
            "QPushButton:checked {"
            "background-color: #2563eb;"
            "color: white;"
            "}"
            );

        dayBoxes.push_back(box);
        daysLayout->addWidget(box);
    }

    daysLayout->addStretch();

    form->addRow("Meeting days:", daysLayout);



    timeInput = new QTimeEdit(QTime(10, 0), central);

    timeInput->setDisplayFormat("h:mm AP");
    timeInput->setMaximumWidth(200);

    form->addRow("Start time:", timeInput);

    mainLayout->addLayout(form);


    QHBoxLayout *buttonLayout = new QHBoxLayout();

    searchButton = new QPushButton("Search", central);
    searchButton->setDefault(true);

    clearButton = new QPushButton("Clear", central);

    buttonLayout->addWidget(searchButton);
    buttonLayout->addWidget(clearButton);

    auto *previewButton = new QPushButton("Schedule Preview", central);
    buttonLayout->addWidget(previewButton);

    connect(previewButton, &QPushButton::clicked, this, [this] {
        QStringList selectedTypes;
        const auto options = instructionTypeMenu->actions();

        for (QAction *option : options) {
            if (option->isChecked()) {
                selectedTypes.append(option->text());
            }
        }

        SchedulePreview preview(
            semesterInput->currentText(),
            previousSemester(),
            selectedTypes,
            this);

        preview.exec();
    });

    buttonLayout->addStretch();

    mainLayout->addLayout(buttonLayout);

    //Results Table
    resultsTable = new QTableWidget(0, 6, central);

    resultsTable->setHorizontalHeaderLabels({
        "Instructor",
        "Semester",
        "Days",
        "Start Time", "End Time",
        "Match"
    });

    resultsTable->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    resultsTable->verticalHeader()->setVisible(false);

    resultsTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    resultsTable->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    resultsTable->setAlternatingRowColors(true);

    mainLayout->addWidget(resultsTable, 1);


    //Status Label
    statusLabel = new QLabel(
        "Enter a course, semester, meeting days "
        "and start time, then click Search.", central);

    mainLayout->addWidget(statusLabel);

    setCentralWidget(central);

    //Signal Connections
    connect(searchButton,
            &QPushButton::clicked,
            this,
            &MainWindow::onSearch);

    connect(courseInput,
            &QLineEdit::returnPressed,
            this,
            &MainWindow::onSearch);

    connect(clearButton,
            &QPushButton::clicked,
            this,
            &MainWindow::onClear);
}


//SEARCH FUNCTIONs

void MainWindow::onSearch()
{
    QString course = courseInput->text()
    .trimmed()
        .toUpper()
        .remove(' ');

    QString days = selectedDays();

    int startTime = selectedStartTime();

    if (course.isEmpty()) {

        QMessageBox::warning(
            this,
            "Missing course",
            "Please enter a course number, like CSC211.");

        courseInput->setFocus();
        return;
    }

    if (days.isEmpty()) {

        QMessageBox::warning(
            this,
            "Missing days",
            "Please check at least one meeting day.");

        return;
    }

    QStringList selectedTypes;
    const auto options = instructionTypeMenu->actions();

    for (QAction *option : options) {
        if (option->isChecked()) {
            selectedTypes.append(option->text());
        }
    }

    const QString historySemester = previousSemester();

    std::vector<CourseSection> results =
        Database::searchSections(
            course, days, startTime, historySemester, selectedTypes);

    showResults(results);

    if (results.empty()) {

        statusLabel->setText(
            "No past sections found for " + course + ".");

    } else {

        statusLabel->setText(
            QString("Showing %1 past section(s) "
                    "for %2 on %3 at %4.")
                .arg(results.size())
                .arg(course, days, formatTime(startTime)));
    }
}



//CLEAR FUNCTION


void MainWindow::onClear()
{
    courseInput->clear();
    semesterInput->setCurrentIndex(0);

    for (QPushButton *box : dayBoxes) {
        box->setChecked(false);
    }

    timeInput->setTime(QTime(10, 0));

    resultsTable->setRowCount(0);

    statusLabel->setText(
        "Enter a course, semester, meeting days "
        "and start time, then click Search.");

    courseInput->setFocus();
}



//HELPER FUNCTIONS
QString MainWindow::selectedDays() const
{
    QString days;

    for (QPushButton *box : dayBoxes) {

        if (box->isChecked()) {
            days += box->text();
        }
    }

    return days;
}


int MainWindow::selectedStartTime() const
{
    QTime t = timeInput->time();

    return t.hour() * 60 + t.minute();
}


//Convert minutes into readable time

QString MainWindow::formatTime(int minutes)
{
    return QTime(0, 0)
    .addSecs(minutes * 60)
        .toString("h:mm AP");
}
QString MainWindow::previousSemester() const
{
    QString semester = semesterInput->currentText();

    QString season = semester.section(' ', 0, 0);
    int year = semester.section(' ', 1, 1).toInt();

    if (season == "Spring") {
        return QString("Fall %1").arg(year - 1);
    }

    return QString("Spring %1").arg(year);
}
// 7. DISPLAY


void MainWindow::showResults(
    const std::vector<CourseSection> &results)
{
    QString days = selectedDays();
    int startTime = selectedStartTime();

    resultsTable->setRowCount(
        static_cast<int>(results.size()));


    for (int row = 0;
         row < static_cast<int>(results.size());
         ++row) {

        const CourseSection &s = results[row];


        // Calculation for each match

        QString match;

        int difference = qAbs(s.startTime - startTime);

        if (s.days == days && difference == 0) {

            match = "Exact match";

        } else if (s.days == days) {

            match = QString("Same days, %1 min off")
            .arg(difference);

        } else {

            match = "Different days";
        }


        // Populate table columns

        resultsTable->setItem(
            row, 0, new QTableWidgetItem(s.instructor));

        resultsTable->setItem(
            row, 1, new QTableWidgetItem(s.semester));

        resultsTable->setItem(
            row, 2, new QTableWidgetItem(s.days));

        resultsTable->setItem(
            row, 3,
            new QTableWidgetItem(formatTime(s.startTime)));

        resultsTable->setItem(
            row, 4,
            new QTableWidgetItem(formatTime(s.endTime)));

        resultsTable->setItem(
            row, 5, new QTableWidgetItem(match));
    }
}