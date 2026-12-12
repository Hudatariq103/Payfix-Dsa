# PayFix – Failed Bank Payment Recovery & Dispute Tracker

**Data Structures & Algorithms (CS214)**  
Air University Islamabad

PayFix is a C++17-based project designed to simulate a bank payment complaint management system. It allows users to register failed payment complaints, manage disputes, prioritize urgent cases, search complaints, track status history, and generate reports.

The project demonstrates the practical implementation of different Data Structures and Algorithms through a working application.

## Features

- Register new payment complaints with unique complaint IDs.
- View and manage all registered complaints.
- Search complaints using their IDs.
- Process urgent complaints before routine complaints.
- Update complaint statuses and maintain status history.
- Undo the most recent status change.
- Record complaint resolutions.
- Generate reports sorted by payment amount.
- Visualize the data structures used in the system.

## Data Structures & Algorithms Used

| Concept | Purpose |
|---|---|
| Singly Linked List | Stores complaint records. |
| Binary Search Tree (BST) | Searches complaints using their IDs. |
| FIFO Queues | Manages urgent and routine complaints. |
| Stack | Maintains complaint status history and supports undo. |
| Insertion Sort | Sorts complaints by disputed amount. |

All core data structures are implemented manually in C++ rather than relying on STL containers for the structures being demonstrated.

## Technologies Used

- C++ (C++17)
- HTML
- CSS
- JavaScript
- CMake

## Project Structure

```text
PayFix/
│
├── src/
│   ├── main.cpp
│   └── payfix.hpp
│
├── web/
│   ├── index.html
│   ├── styles.css
│   └── app.js
│
├── tests/
├── previews/
│
├── CMakeLists.txt
├── DSA_GUIDE.md
├── README.md
├── START_PAYFIX.bat
└── start.sh
```

## How to Run

**Windows:**

1. Download or clone this repository.
2. Open the project folder in VS Code.
3. Make sure a C++17 compiler (MinGW-w64) is installed.
4. Run `START_PAYFIX.bat`.
5. Open your browser and visit:

```text
http://127.0.0.1:8080
```

**Linux / macOS:**

Run the following commands:

```bash
./start.sh
```

## Project Team

**Class:** BSIT – 3B

- Huda Tariq – 2502125
- Taha Tariq – 2502077
- Hadia Aziz – 2502089

**Instructor:** Professor Hafiz Muhammad Jalal

## Project Purpose

The main purpose of PayFix is to understand how different data structures can solve real-world problems. It demonstrates how linked lists, queues, stacks, binary search trees, and sorting algorithms can work together in a practical complaint management system.

**Note:** PayFix is an educational simulation. It does not connect to real banks, process actual payments, or issue real refunds.