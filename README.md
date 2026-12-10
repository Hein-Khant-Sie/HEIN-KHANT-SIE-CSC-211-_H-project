# BMCC Instructor Predictor

CSC 211H Honors Project by Hein Khant Sie

## Inspiration

I wanted to plan my BMCC schedule early, even when a section didn't have an instructor listed yet. I could look through older schedules myself, but it took time to compare the meeting days and start times for each course. I built this app to make that comparison for me.

## What it does

BMCC Instructor Predictor is a C++ desktop app built with Qt and SQLite. A student can search for a course or enter several planned classes to preview a weekly schedule. For a scheduled class, the app suggests a possible instructor and shows the past section behind that suggestion. The actual assignment can change from semester to semester.

## Algorithm

1. Find the previous regular semester. For example, a Spring 2027 search uses Fall 2026 records.
2. Look up sections in SQLite with the same course code and a start time within 60 minutes of the planned class.
3. Rank sections with matching meeting days first, then rank by the smallest start-time difference. Use the selected instruction types to break remaining ties.
4. In the schedule preview, show the top match with its historical semester, days, and start time. An asynchronous class appears in the list without a time-based prediction.

## Challenges I ran into

At first, Qt connected to a different copy of the SQLite database. The connection succeeded, but my search failed because that copy was missing a column. Printing the full database path helped me see which file the app was opening and connect it to the one that contained my course records.

## Accomplishments I'm proud of

- I built a weekly preview that shows several planned courses together and lists asynchronous classes separately.
- I made each instructor prediction traceable. A student can see which past section the app used and how closely its schedule matches their plan.

## What I learned

I learned how to build a desktop interface with Qt Widgets and use SQL to search SQLite from C++. Debugging the database connection taught me to check both the file path and the results. Searching for CSC 215 on Tuesday and Thursday at 9:00 AM gave me a concrete test because I could compare the result with Mikhail Veyler’s Fall 2026 section.

## Built with

- C++
- Qt Widgets and Qt SQL
- SQLite
- Qt Creator and CMake

## Future Direction

I want to make it easier to enter a schedule. I would add a form where students can choose meeting days and times or check an asynchronous option, so they can build a preview without memorizing a text format.
