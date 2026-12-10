#ifndef SCHEDULEPREVIEW_H
#define SCHEDULEPREVIEW_H

#include <QDialog>
#include <QStringList>

class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QPlainTextEdit;
class QTableWidget;

class SchedulePreview : public QDialog
{
public:
    SchedulePreview(const QString &targetSemester,
                    const QString &historySemester,
                    const QStringList &selectedTypes,
                    QWidget *parent = nullptr);

private:
    void updatePreview();
    void drawWeek();
    void addResult(const QString &course,
                   const QString &planned,
                   const QString &instructor,
                   const QString &evidence);

    QString historySemester;
    QStringList selectedTypes;

    QPlainTextEdit *input;
    QLabel *status;
    QGraphicsScene *scene;
    QGraphicsView *calendar;
    QTableWidget *results;
};

#endif