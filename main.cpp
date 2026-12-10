#include "mainwindow.h"
#include "database.h"
#include <Qdebug>
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Database database;

    if (database.connectDatabase())
    {
        if (database.createTable())
        {
            database.insertSection(
                "CSC211", "Test Instructor A",
                "Fall 2025", "MW", 540, 640
                );

            database.insertSection(
                "CSC211", "Test Instructor B",
                "Spring 2025", "MW", 570, 670
                );

            database.insertSection(
                "CSC211", "Test Instructor C",
                "Fall 2024", "TTh", 540, 640
                );
        }
    }
    MainWindow window;
    window.show();

    return app.exec();
}
