# PayFix – Payment Complaint Management System

**Data Structures & Algorithms (CS214)**  
Air University Islamabad

PayFix is a web-based payment complaint management system developed using C++17, HTML, CSS, and JavaScript. It simulates how a bank support team can register failed payment complaints, manage disputes, prioritize urgent cases, track complaint history, and process resolutions.

The project demonstrates the practical implementation of Data Structures and Algorithms through a working application with an interactive dashboard and visual DSA demonstrations.

## Features

- Dashboard with complaint statistics and activity overview.
- Register new complaints with automatically generated IDs.
- View, search, and filter payment complaints.
- Search complaints using Complaint ID and Transaction ID.
- Process urgent complaints before routine complaints.
- Maintain complaint status history.
- Undo previous status changes.
- Approve or reject complaints with resolution notes.
- Generate reports sorted by payment amount.
- Export complaint reports to CSV.
- Visualize the internal working of different data structures.
- Preloaded sample complaints for demonstration.

## Data Structures & Algorithms

The project implements the following concepts manually in C++:

| Data Structure / Algorithm | Implementation |
|---|---|
| Singly Linked List | Stores and manages complaint records. |
| Queue | Maintains urgent and routine complaint processing order. |
| Stack | Stores previous complaint statuses and supports undo. |
| Binary Search Tree | Searches complaints using unique IDs. |
| Hash Table | Searches complaints using transaction IDs. |
| Insertion Sort | Sorts complaints by disputed payment amount. |

The application also provides visual demonstrations of these structures to help understand how they work internally.

## Technologies Used

- C++17
- HTML5
- CSS3
- JavaScript
- CMake
- Python (optional testing scripts)

## Project Structure

```text
PayFix/
│
├── src/
│   ├── main.cpp
│   ├── payfix.hpp
│   ├── payfix_web.hpp
│   └── support.hpp
│
├── web/
│   ├── index.html
│   ├── styles.css
│   ├── app.js
│   └── favicon.svg
│
├── tests/
│   ├── api_test.py
│   ├── browser_test.py
│   └── QA_RESULTS.md
│
├── previews/
│
├── CMakeLists.txt
├── DSA_GUIDE.md
├── README.md
├── START_PAYFIX.bat
├── RUN_TESTS.bat
└── start.sh
```

## How to Run the Project

### Windows

**Requirements:**
- Windows
- MinGW-w64 with a C++17-compatible GCC compiler

**Steps:**

1. Download or clone the repository.
2. Open the extracted project folder.
3. Double-click `START_PAYFIX.bat`.
4. Wait for the C++ backend to compile and start.
5. Open your browser and visit:

```text
http://127.0.0.1:8080
```

Keep the terminal window open while using PayFix.

### Linux

Make sure GCC with C++17 support is installed.

Run:

```bash
chmod +x start.sh
./start.sh
```

Then open:

```text
http://127.0.0.1:8080
```

## Demo Login

Use the following credentials to access the application:

| Field | Credentials |
|---|---|
| Username | demo |
| Password | payfix |

## Testing

The project includes automated tests for checking the backend functionality and application workflows.

Testing covers:

- Complaint registration and validation.
- Unique complaint ID generation.
- Urgent-first queue processing.
- BST searching and traversal.
- Transaction ID hashing and collision handling.
- Stack operations and undo functionality.
- Insertion sort and report generation.
- Input validation and error handling.

Additional testing details are available in `tests/QA_RESULTS.md`.

## Project Documentation

The repository also includes:

- **DSA_GUIDE.md:** Explanation of the data structures, algorithms, operations, and complexity analysis.
- **tests/QA_RESULTS.md:** Testing results and verification details.
- **previews/:** Screenshots of the application and DSA visualizations.

## Project Team

**Class:** BSIT – 3B

- Huda Tariq
- Taha Tariq
- Hadia Aziz

**Course:** CS214 – Data Structures & Algorithms  
**Instructor:** Professor Hafiz Muhammad Jalal

## Project Purpose

PayFix was developed as an academic project to demonstrate how different data structures and algorithms can be applied to a practical problem.

It combines complaint management with DSA implementations, making it easier to understand how linked lists, queues, stacks, binary search trees, hash tables, and sorting algorithms work together in a real-world inspired scenario.

**Note:** PayFix is an educational simulation. It does not connect to real banks, process actual payments, or issue real refunds. Complaint records are stored in memory and are reset when the application restarts.
