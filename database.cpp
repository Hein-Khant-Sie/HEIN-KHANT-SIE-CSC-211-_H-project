#include "database.h"

#include<QFileInfo>
#include<QVariant>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool Database::insertSection(const QString & course,
                             const QString & instructor,
                             const QString & semester,
                             const QString & days,
                             int startTime,
                             int endTime)
{
    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO sections "
        "(course_code, instructor, semester, days, "
        "start_time, end_time) "
        "VALUES (?,?,?,?,?,?)"
        );

    query.addBindValue(course);
    query.addBindValue(instructor);
    query.addBindValue(semester);
    query.addBindValue(days);
    query.addBindValue(startTime);
    query.addBindValue(endTime);

    if (!query.exec()) {
        qDebug() << query.lastError().text();
        return false;
    }

    return true;
}
Database::Database()
{
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("/Users/heinkhantsie/Downloads/CSCInstructorHistory/courses.db");
}

bool Database::connectDatabase()
{
    if (!db.open()) {
        qDebug() << "Database connection failed:"
                 << db.lastError().text();
        return false;
    }

    qDebug() << "Database file:"
             << QFileInfo(db.databaseName()).absoluteFilePath();
    return true;
}

bool Database::createTable()
{
    QSqlQuery query(db);

    bool success = query.exec(
        "CREATE TABLE IF NOT EXISTS sections ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "course_code TEXT NOT NULL, "
        "instructor TEXT NOT NULL, "
        "semester TEXT NOT NULL, "
        "days TEXT NOT NULL, "
        "start_time INTEGER NOT NULL, "
        "end_time INTEGER NOT NULL"
        ")"
        );

    if (!success) {
        qDebug() << query.lastError().text();
        return false;
    }

    qDebug() << "Table created successfully";
    return true;
}
std::vector<CourseSection> Database::searchSections(
    const QString &course,
    const QString &days,
    int startTime,
    const QString &previousSemester,
    const QStringList &selectedTypes)
{
    std::vector<CourseSection> results;

    QSqlQuery query(QSqlDatabase::database());

    QString sql =(
        "SELECT course_code, instructor, semester, days, start_time "
        "FROM sections "
        "WHERE course_code = ? "
        "AND semester = ? "
        "AND ABS(start_time - ?) <= 60 "
        "ORDER BY CASE WHEN days = ? THEN 0 ELSE 1 END, "
        "ABS(start_time - ?) ASC"
        );
    if (!selectedTypes.isEmpty()) {
        QStringList placeholders;
        for (qsizetype i = 0; i < selectedTypes.size(); ++i) {
            placeholders.append("?");
        }

        sql += QString(", CASE WHEN instruction_mode IN (%1) "
                       "THEN 0 ELSE 1 END")
                   .arg(placeholders.join(", "));
    }

    if (!query.prepare(sql)) {
        qDebug() << "Could not prepare search:" << query.lastError().text();
        return results;
    }


    query.addBindValue(course);
    query.addBindValue(previousSemester);
    query.addBindValue(startTime);
    query.addBindValue(days);
    query.addBindValue(startTime);

    for (const QString &type : selectedTypes) {
        query.addBindValue(type);
    }

    if (!query.exec()) {
        qDebug() << query.lastError().text();
        return results;
    }

    while (query.next()) {
        results.push_back(
            CourseSection(
                query.value(0).toString(),
                query.value(1).toString(),
                query.value(2).toString(),
                query.value(3).toString(),
                query.value(4).toInt()
                )
            );
    }

    return results;
}