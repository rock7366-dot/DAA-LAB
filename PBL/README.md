# CampusFlow — Faculty-First Timetable Optimizer

**Project B:** An independent variation of University Timetable and Classroom Allocation Engine.

## How it differs from Smart Campus
- Faculty-first greedy: courses taught by heavily loaded faculty are scheduled first.
- Scoring prefers balanced teacher-day and section-day loads, fewer adjacent section classes, and a closer room capacity fit.
- Teal/green GUI branding (CampusFlow).
- Backtracking retained as a second scheduling strategy for comparison.

## Run (Ubuntu WSL)
```bash
g++ -std=c++17 -O2 Smart_Campus.cpp -o campusflow
./campusflow
```
Open http://127.0.0.1:8765/dashboard.html in your Windows browser.
Stop any earlier server on port 8765 with Ctrl+C first.

## Test
```bash
./campusflow --self-test
```

CSV format: `course,teacher,section,students,sessions` and `room,capacity`.

The supplied college-scale CSVs are synthetic, not verified UPES records.
This is a scheduling GUI prototype, not a complete mandatory DAA-syllabus workbench.
