#ifndef DATABASE_H
#define DATABASE_H

#include <vector>
#include "coursesection.h"
#include <QSqlDatabase>

class Database
{
public:
    Database();

    bool connectDatabase();
    bool createTable();
bool insertSection(const QString &course,
                   const QString &instructor,
                   const QString &semester,
                   const QString &days,
                   int startTime,
                   int endTime);
static std::vector<CourseSection> searchSections(
        const QString &course,
        const QString &days,
        int startTime,
        const QString &previousSemester,
        const QStringList &selectedTypes);
private:
    QSqlDatabase db;
};

#endif