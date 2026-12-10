#ifndef COURSESECTION_H
#define COURSESECTION_H

#include <QString>


class CourseSection
{
public:
    CourseSection(const QString &course, const QString &instructor,
                  const QString &semester, const QString &days, int startTime)
        : course(course), instructor(instructor), semester(semester),
          days(days), startTime(startTime)
    {
    }

    QString course;
    QString instructor;
    QString semester;
    QString days;
    QString instructiontype;
    int startTime;
};

#endif
