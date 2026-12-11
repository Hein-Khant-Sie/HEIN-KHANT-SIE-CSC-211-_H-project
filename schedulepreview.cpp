#include "schedulepreview.h"
#include "database.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QCheckBox>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPen>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTextStream>
#include <QTime>
#include <QTimeEdit>
#include <QTimer>
#include <QVBoxLayout>

namespace {

const QStringList weekDays = {"M", "T", "W", "Th", "F", "Sa", "Su"};
const QStringList dayLabels = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

constexpr qreal leftMargin = 75;
constexpr qreal topMargin = 30;
constexpr qreal dayWidth = 112;
constexpr qreal minuteHeight = 0.65;

int minutesAfterMidnight(const QTime &time)
{
    return time.hour() * 60 + time.minute();
}

QString displayTime(int minutes)
{
    return QTime(minutes / 60, minutes % 60).toString("h:mm AP");
}

} // namespace

SchedulePreview::SchedulePreview(const QString &targetSemester,
                                 const QString &historySemester,
                                 const QStringList &selectedTypes,
                                 QWidget *parent)
    : QDialog(parent),
    historySemester(historySemester),
    selectedTypes(selectedTypes)
{
    setWindowTitle("BMCC Schedule Preview");
    resize(980, 780);

    auto *layout = new QVBoxLayout(this);

    auto *heading = new QLabel(
        QString("Planned semester: %1    |    Historical semester: %2")
            .arg(targetSemester, historySemester),
        this);
    layout->addWidget(heading);

    auto *instructions = new QLabel(
        "Enter a class, pick its days and times, then click Add Class. "
        "Your schedule is saved automatically.",
        this);
    layout->addWidget(instructions);

    // The same kind of inputs as the search screen
    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);

    courseInput = new QLineEdit(this);
    courseInput->setPlaceholderText("e.g. CSC211");
    courseInput->setMaxLength(10);
    courseInput->setMaximumWidth(200);
    form->addRow("Course number:", courseInput);

    auto *daysLayout = new QHBoxLayout();

    for (const QString &day : QStringList{"M", "T", "W", "Th", "F"}) {
        auto *box = new QPushButton(day, this);
        box->setCheckable(true);
        box->setAutoDefault(false);
        box->setFixedSize(45, 35);
        box->setStyleSheet(
            "QPushButton {"
            "border: 1px solid gray;"
            "border-radius: 6px;"
            "}"
            "QPushButton:checked {"
            "background-color: #2563eb;"
            "color: white;"
            "}");

        dayBoxes.push_back(box);
        daysLayout->addWidget(box);
    }

    daysLayout->addStretch();
    form->addRow("Meeting days:", daysLayout);

    startInput = new QTimeEdit(QTime(10, 0), this);
    startInput->setDisplayFormat("h:mm AP");
    startInput->setMaximumWidth(200);
    form->addRow("Start time:", startInput);

    endInput = new QTimeEdit(QTime(11, 40), this);
    endInput->setDisplayFormat("h:mm AP");
    endInput->setMaximumWidth(200);
    form->addRow("End time:", endInput);

    onlineBox = new QCheckBox("Online, no meeting time", this);
    form->addRow("", onlineBox);

    layout->addLayout(form);

    auto *buttonLayout = new QHBoxLayout();

    auto *addButton = new QPushButton("Add Class", this);
    addButton->setDefault(true);

    auto *clearButton = new QPushButton("Clear All", this);
    clearButton->setAutoDefault(false);

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(clearButton);
    buttonLayout->addStretch();
    layout->addLayout(buttonLayout);

    status = new QLabel(this);
    status->setWordWrap(true);
    layout->addWidget(status);

    scene = new QGraphicsScene(this);
    calendar = new QGraphicsView(scene, this);
    layout->addWidget(calendar, 3);

    results = new QTableWidget(0, 5, this);
    results->setHorizontalHeaderLabels({
        "Course", "Planned meetings", "Likely instructor", "Historical evidence", ""
    });
    results->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    results->verticalHeader()->setVisible(false);
    results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results->setAlternatingRowColors(true);
    layout->addWidget(results, 2);

    connect(addButton, &QPushButton::clicked,
            this, &SchedulePreview::addClass);
    connect(clearButton, &QPushButton::clicked,
            this, &SchedulePreview::clearClasses);

    // An online class has no days or times to pick
    connect(onlineBox, &QCheckBox::toggled, this, [this](bool online) {
        for (QPushButton *box : dayBoxes) {
            box->setEnabled(!online);
        }
        startInput->setEnabled(!online);
        endInput->setEnabled(!online);
    });

    // Each semester has its own saved file
    const QString folder =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(folder);
    scheduleFile = folder + "/schedule " + targetSemester + ".txt";

    loadSchedule();

    // Draw after the window appears, so the table rows get the right height
    QTimer::singleShot(0, this, [this] { updatePreview(); });
}

void SchedulePreview::drawWeek()
{
    scene->clear();

    const qreal rightEdge = leftMargin + weekDays.size() * dayWidth;
    const qreal bottomEdge = topMargin + 1440 * minuteHeight;

    scene->setSceneRect(0, 0, rightEdge, bottomEdge);
    scene->setBackgroundBrush(QColor("#111827"));

    const QPen gridPen(QColor("#374151"));

    for (int day = 0; day < weekDays.size(); ++day) {
        const qreal x = leftMargin + day * dayWidth;

        auto *label = scene->addText(dayLabels.at(day));
        label->setDefaultTextColor(Qt::white);
        label->setPos(x + 8, 2);

        scene->addLine(x, topMargin, x, bottomEdge, gridPen);
    }

    for (int hour = 0; hour < 24; ++hour) {
        const qreal y = topMargin + hour * 60 * minuteHeight;

        auto *label = scene->addText(displayTime(hour * 60));
        label->setDefaultTextColor(Qt::white);
        label->setPos(2, y);

        scene->addLine(leftMargin, y, rightEdge, y, gridPen);
    }
}

void SchedulePreview::addClass()
{
    const QString course = courseInput->text().trimmed().toUpper().remove(' ');

    if (course.isEmpty()) {
        QMessageBox::warning(this, "Missing course",
                             "Please enter a course number, like CSC211.");
        courseInput->setFocus();
        return;
    }

    PlannedClass planned{course, {}, 0, 0};

    if (!onlineBox->isChecked()) {
        for (QPushButton *box : dayBoxes) {
            if (box->isChecked()) {
                planned.days.append(box->text());
            }
        }

        if (planned.days.isEmpty()) {
            QMessageBox::warning(this, "Missing days",
                                 "Please check at least one meeting day.");
            return;
        }

        planned.startTime = minutesAfterMidnight(startInput->time());
        planned.endTime = minutesAfterMidnight(endInput->time());

        if (planned.endTime <= planned.startTime) {
            QMessageBox::warning(this, "Check the times",
                                 "The end time must be after the start time.");
            return;
        }
    }

    classes.append(planned);
    saveSchedule();
    updatePreview();

    // Get ready for the next class
    courseInput->clear();
    for (QPushButton *box : dayBoxes) {
        box->setChecked(false);
    }
    onlineBox->setChecked(false);
    courseInput->setFocus();
}

void SchedulePreview::clearClasses()
{
    classes.clear();
    saveSchedule();
    updatePreview();
    courseInput->setFocus();
}

// One entry holds every day of a class, so this removes all of them
void SchedulePreview::deleteClass(int index)
{
    classes.removeAt(index);
    saveSchedule();
    updatePreview();
}

// File input: read one class per line
void SchedulePreview::loadSchedule()
{
    QFile file(scheduleFile);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;     // nothing has been saved yet
    }

    QTextStream in(&file);

    while (!in.atEnd()) {
        const QStringList parts = in.readLine().split('\t');

        if (parts.size() == 4) {
            classes.append({parts[0],
                            parts[1].split(' ', Qt::SkipEmptyParts),
                            parts[2].toInt(),
                            parts[3].toInt()});
        }
    }
}

// File output: write one class per line
void SchedulePreview::saveSchedule()
{
    QFile file(scheduleFile);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Not saved",
                             "Your schedule could not be saved.");
        return;
    }

    QTextStream out(&file);

    for (const PlannedClass &item : classes) {
        out << item.course << '\t' << item.days.join(' ') << '\t'
            << item.startTime << '\t' << item.endTime << '\n';
    }
}

void SchedulePreview::updatePreview()
{
    drawWeek();
    results->setRowCount(0);

    int earliestStart = 1440;

    for (const PlannedClass &item : classes) {

        if (item.days.isEmpty()) {
            addResult(item.course, "Online Asynchronous", "—",
                      "No scheduled time for historical comparison.");
            continue;
        }

        earliestStart = qMin(earliestStart, item.startTime);

        const QString dayCode = item.days.join("");
        const QString planned = dayCode + " · " + displayTime(item.startTime)
                                + " – " + displayTime(item.endTime);

        const qreal y = topMargin + item.startTime * minuteHeight;
        const qreal height = (item.endTime - item.startTime) * minuteHeight;
        const QColor color = QColor::fromHsv(
            static_cast<int>(qHash(item.course) % 360), 125, 225);

        for (const QString &day : item.days) {
            const qreal x = leftMargin + weekDays.indexOf(day) * dayWidth;

            auto *block = scene->addRect(
                x + 2, y, dayWidth - 4, height,
                QPen(Qt::NoPen), QBrush(color));
            block->setToolTip(item.course + "\n" + planned);

            auto *label = scene->addText(item.course);
            label->setDefaultTextColor(Qt::black);
            label->setPos(x + 5, y);
            label->setToolTip(block->toolTip());
        }

        const auto candidates = Database::searchSections(
            item.course, dayCode, item.startTime, historySemester, selectedTypes);

        if (candidates.empty()) {
            addResult(item.course, planned, "—",
                      "No eligible section returned for " + historySemester);
            continue;
        }

        const CourseSection &best = candidates.front();
        const QString evidence = QString("%1 · %2 · %3 · %4 min off")
                                     .arg(best.semester, best.days, displayTime(best.startTime))
                                     .arg(qAbs(best.startTime - item.startTime));

        addResult(item.course, planned, best.instructor, evidence);
    }

    // Row number matches the class number, so each button knows what to delete
    for (int row = 0; row < results->rowCount(); ++row) {
        auto *deleteButton = new QPushButton("Delete");
        deleteButton->setAutoDefault(false);
        connect(deleteButton, &QPushButton::clicked, this,
                [this, row] { deleteClass(row); });
        results->setCellWidget(row, 4, deleteButton);
    }

    results->resizeRowsToContents();
    status->setText(QString("Classes previewed: %1.").arg(results->rowCount()));

    if (earliestStart < 1440) {
        const qreal firstClassY = topMargin + earliestStart * minuteHeight;
        calendar->ensureVisible(
            QRectF(leftMargin, firstClassY, dayWidth, 70), 8, 20);
    }
}

void SchedulePreview::addResult(const QString &course,
                                const QString &planned,
                                const QString &instructor,
                                const QString &evidence)
{
    const int row = results->rowCount();
    results->insertRow(row);

    results->setItem(row, 0, new QTableWidgetItem(course));
    results->setItem(row, 1, new QTableWidgetItem(planned));
    results->setItem(row, 2, new QTableWidgetItem(instructor));
    results->setItem(row, 3, new QTableWidgetItem(evidence));
}