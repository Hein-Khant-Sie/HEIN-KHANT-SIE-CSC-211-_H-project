#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QComboBox>
#include <QMainWindow>
#include <vector>

#include "coursesection.h"

class QLineEdit;
class QCheckBox;
class QTimeEdit;
class QPushButton;
class QTableWidget;
class QLabel;
class QMenu;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onSearch();
    void onClear();
private:
    void buildInterface();
    QString selectedDays() const;
    QString previousSemester() const;
    int selectedStartTime() const;
    void showResults(const std::vector<CourseSection> &results);


    static QString formatTime(int minutes);


    QLineEdit *courseInput;
    std::vector<QPushButton *> dayBoxes;
    QTimeEdit *timeInput;
    QPushButton *searchButton;
    QPushButton *clearButton;
    QTableWidget *resultsTable;
    QLabel *statusLabel;
    QComboBox *semesterInput;
    QMenu *instructionTypeMenu = nullptr;
};

#endif
