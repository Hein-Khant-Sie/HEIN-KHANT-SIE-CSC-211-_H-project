# BMCC Instructor Predictor

CSC 211H Honors Project by Hein Khant Sie

## Inspiration

I wanted to plan my BMCC schedule early, even when a section didn't have an instructor listed yet. I could look through older schedules myself, but it took time to compare the meeting days and start times for each course. I built this app to make that comparison for me.

## Project Description

BMCC Instructor Predictor is a C++ desktop app built with Qt and SQLite. A student can search for a course or enter several planned classes to preview a weekly schedule. For a scheduled class, the app suggests a possible instructor and shows the past section behind that suggestion. The actual assignment can change from semester to semester.

## Algorithm

1. Find the previous regular semester. For example, a Spring 2027 search uses Fall 2026 records.
2. Look up sections in SQLite with the same course code and a start time within 60 minutes of the planned class.
3. Rank sections with matching meeting days first, then rank by the smallest start-time difference. Use the selected instruction types to break remaining ties.
4. In the schedule preview, show the top match with its historical semester, days, and start time. An asynchronous class appears in the list without a time-based prediction.

## Challenges

At first, Qt connected to a different copy of the SQLite database. The connection succeeded, but my search failed because that copy was missing a column. Printing the full database path helped me see which file the app was opening and connect it to the one that contained my course records.

## Accomplishment

I learned how to build an interface with Qt, store course sections in SQLite, and connect the two in C++. Seeing a search return the same instructor and meeting time I had entered in the database helped me verify that the whole process worked.

## Future Direction

I want to make the schedule preview easier to use. Instead of asking students to type each class in a specific format, I would add a form where they can choose meeting days, enter times, or mark a class as asynchronous. I would also like to compare several semesters so students can see how often an instructor taught the same time slot.
