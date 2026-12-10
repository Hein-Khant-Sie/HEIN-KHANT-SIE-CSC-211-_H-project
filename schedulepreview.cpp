#include "schedulepreview.h"
#include "database.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QHeaderView>
#include <QLabel>
#include <QPen>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTableWidget>
#include <QTime>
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

QStringList parseDays(const QString &text)
{
    static const QRegularExpression pattern("Th|Sa|Su|M|T|W|F");

    QStringList entered;
    QString consumed;
    auto matches = pattern.globalMatch(text);

    while (matches.hasNext()) {
        const QString day = matches.next().captured();
        consumed += day;
        entered.append(day);
    }

    if (consumed != text) {
        return {};
    }

    // Use the same day order as the database, for example TTh or MW.
    QStringList ordered;
    for (const QString &day : weekDays) {
        if (entered.contains(day)) {
            ordered.append(day);
        }
    }
    return ordered;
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
    resize(980, 720);

    auto *layout = new QVBoxLayout(this);

    auto *heading = new QLabel(
        QString("Planned semester: %1    |    Historical semester: %2")
            .arg(targetSemester, historySemester),
        this);
    layout->addWidget(heading);

    auto *instructions = new QLabel(
        "Enter one class per line: course, days, start, end. "
        "Use 24-hour times. For an asynchronous class, enter course, Async.",
        this);
    instructions->setWordWrap(true);
    layout->addWidget(instructions);

    input = new QPlainTextEdit(this);
    input->setMaximumHeight(110);
    input->setPlaceholderText(
        "CSC350, MW, 19:40, 21:55\n"
        "CSC215, TTh, 19:00, 20:40\n"
        "CIS395, MW, 11:30, 13:45\n"
        "ENG201, Async");
    layout->addWidget(input);

    auto *previewButton = new QPushButton("Preview and Predict", this);
    layout->addWidget(previewButton);

    status = new QLabel(this);
    status->setWordWrap(true);
    layout->addWidget(status);

    scene = new QGraphicsScene(this);
    calendar = new QGraphicsView(scene, this);
    layout->addWidget(calendar, 3);

    results = new QTableWidget(0, 4, this);
    results->setHorizontalHeaderLabels({
        "Course", "Planned meetings", "Likely instructor", "Historical evidence"
    });
    results->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    results->verticalHeader()->setVisible(false);
    results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results->setAlternatingRowColors(true);
    layout->addWidget(results, 2);

    connect(previewButton, &QPushButton::clicked,
            this, &SchedulePreview::updatePreview);

    drawWeek();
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

void SchedulePreview::updatePreview()
{
    drawWeek();
    results->setRowCount(0);

    QStringList invalidLines;
    int earliestStart = 1440;
    const QStringList lines = input->toPlainText().split('\n');

    for (int index = 0; index < lines.size(); ++index) {
        const QString line = lines.at(index).trimmed();

        if (line.isEmpty()) {
            continue;
        }

        QStringList fields = line.split(',');
        for (QString &field : fields) {
            field = field.trimmed();
        }

        const QString course = fields.first().toUpper().remove(' ');
        const bool asynchronous =
            fields.size() == 2 &&
            fields.at(1).compare("Async", Qt::CaseInsensitive) == 0;

        if (!course.isEmpty() && asynchronous) {
            addResult(course, "Online Asynchronous", "—",
                      "No scheduled time for historical comparison.");
            continue;
        }

        if (course.isEmpty() || fields.size() != 4) {
            invalidLines.append(QString::number(index + 1));
            continue;
        }

        const QStringList days = parseDays(fields.at(1));
        const QTime start = QTime::fromString(fields.at(2), "HH:mm");
        const QTime end = QTime::fromString(fields.at(3), "HH:mm");

        if (days.isEmpty() || !start.isValid() || !end.isValid() || start >= end) {
            invalidLines.append(QString::number(index + 1));
            continue;
        }

        const int startMinutes = minutesAfterMidnight(start);
        const int endMinutes = minutesAfterMidnight(end);
        earliestStart = qMin(earliestStart, startMinutes);

        const QString dayCode = days.join("");
        const QString timeRange =
            start.toString("h:mm AP") + " – " + end.toString("h:mm AP");
        const QString planned = dayCode + " · " + timeRange;

        const qreal y = topMargin + startMinutes * minuteHeight;
        const qreal height = (endMinutes - startMinutes) * minuteHeight;
        const QColor color = QColor::fromHsv(
            static_cast<int>(qHash(course) % 360), 125, 225);

        for (const QString &day : days) {
            const qreal x = leftMargin + weekDays.indexOf(day) * dayWidth;

            auto *block = scene->addRect(
                x + 2, y, dayWidth - 4, height,
                QPen(Qt::NoPen), QBrush(color));
            block->setToolTip(course + "\n" + planned);

            auto *label = scene->addText(course);
            label->setDefaultTextColor(Qt::black);
            label->setPos(x + 5, y);
            label->setToolTip(block->toolTip());
        }

        const auto candidates = Database::searchSections(
            course, dayCode, startMinutes, historySemester, selectedTypes);

        if (candidates.empty()) {
            addResult(course, planned, "—",
                      "No eligible section returned for " + historySemester);
            continue;
        }

        const CourseSection &best = candidates.front();
        const QString evidence = QString("%1 · %2 · %3 · %4 min off")
                                     .arg(best.semester, best.days, displayTime(best.startTime))
                                     .arg(qAbs(best.startTime - startMinutes));

        addResult(course, planned, best.instructor, evidence);
    }

    results->resizeRowsToContents();

    QString message = QString("Classes previewed: %1.").arg(results->rowCount());
    if (!invalidLines.isEmpty()) {
        message += " Check the format on line(s) " + invalidLines.join(", ") + ".";
    }
    status->setText(message);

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