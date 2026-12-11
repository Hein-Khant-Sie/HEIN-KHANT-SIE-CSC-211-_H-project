#ifndef SCHEDULEPREVIEW_H
#define SCHEDULEPREVIEW_H

#include <QDialog>
#include <QStringList>

class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QCheckBox; class QLineEdit; class QPushButton; class QTimeEdit;
class QTableWidget;

class SchedulePreview : public QDialog
{
public:
    SchedulePreview(const QString &targetSemester,
                    const QString &historySemester,
                    const QStringList &selectedTypes,
                    QWidget *parent = nullptr);

private:
    // A class the user plans to take this semester
    struct PlannedClass {
        QString course;
        QStringList days;   // empty for an online class
        int startTime;
        int endTime;
    };

    void addClass();
    void clearClasses();
    void deleteClass(int index);
    void loadSchedule();
    void saveSchedule();
    void updatePreview();
    void drawWeek();
    void addResult(const QString &course,
                   const QString &planned,
                   const QString &instructor,
                   const QString &evidence);

    QString historySemester;
    QStringList selectedTypes;

    QList<PlannedClass> classes;
    QString scheduleFile;   // where the schedule is saved

    QLineEdit *courseInput;
    QList<QPushButton *> dayBoxes;
    QTimeEdit *startInput;
    QTimeEdit *endInput;
    QCheckBox *onlineBox;
    QLabel *status;
    QGraphicsScene *scene;
    QGraphicsView *calendar;
    QTableWidget *results;
};

#endif