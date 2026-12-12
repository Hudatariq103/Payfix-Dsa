# PayFix — Failed Bank Payment Recovery & Dispute Tracker

Air University Islamabad · CS214 Data Structures & Algorithms · BSIT-3B

Group: Huda Tariq (2502125), Taha Tariq (2502077), Hadia Aziz (2502089)  
Instructor: Professor Hafiz Muhammad Jalal

PayFix is a **local educational simulation**, not a banking service. The web interface follows the approved purple, lavender, mint, peach and white concept. All records and DSA operations are controlled by C++17. HTML, CSS and JavaScript render the pages, forms, charts and live DSA visualizations.

## Quick start — Windows (recommended)

1. Extract the ZIP into a folder. Open the **PayFix** folder in VS Code (`File > Open Folder`).
2. Make sure a C++17-capable MinGW-w64 `g++` is installed and in PATH. In the VS Code terminal, run `g++ --version` to check. The VS Code C/C++ extension alone does not install a compiler.
3. Double-click **START_PAYFIX.bat**. It compiles the backend and starts the server.
4. Open **http://127.0.0.1:8080** in Chrome or Edge. Keep the terminal window open.
5. Select **Explore with demo account**, or sign in with username `demo` and password `payfix`.

No Node.js, npm, Python, React, database, paid API, Live Server extension or Internet connection is required to run PayFix. Do **not** open `web/index.html` directly or use Live Server: the C++ server must serve the page and API together.

### Manual Windows build (VS Code terminal / PowerShell)

```powershell
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o payfix.exe -lws2_32
.\payfix.exe
```

If port 8080 is already occupied, stop this server if running, then use `.\payfix.exe 8081`, or run `START_PAYFIX.bat 8081` from CMD and open `http://127.0.0.1:8081`. The exact PowerShell command is:

```powershell
.\payfix.exe 8081
```

### Linux / macOS with g++ (C++17)

```sh
./start.sh
# Or manually:
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o payfix
./payfix
```

### CMake / Visual Studio C++ alternative

With CMake and a C++17 toolchain installed:

```sh
cmake -S . -B build
cmake --build build --config Release
```

Run the generated `payfix` binary from the **project root**, not the build directory, because the HTTP adapter serves files under `web/`. With a Visual Studio multi-configuration generator on Windows, use `.\build\Release\payfix.exe`. With a single-configuration generator, the executable may be directly in `build/`.

## What is included

| Screen | What you can do |
|---|---|
| Welcome | Enter the illustrative demo workspace |
| Dashboard | See live counts, trend line, donut distribution, queue counts and recent cases |
| Register complaint | Validate input and create a unique PF ID |
| All complaints | Filter by ID, name, transaction, issue, urgency or status |
| Processing queue | Process the actual next urgent or routine case |
| Search complaint | Search by ID through the BST and watch actual visited nodes |
| Complaint details | Review metadata, resolve/reject, inspect status stack and undo |
| Reports | Descending amount report from stable insertion sort; export CSV |
| DSA visualizer | Five interactive tabs for the real linked list, BST, queues, stack and sorting |
| Settings | Reduced motion, reset demo and project information |

## Architecture

```
Browser (HTML / CSS / JavaScript)
             |  HTTP, JSON / URL-encoded input
             v
C++ HTTP adapter (src/main.cpp)
             |
             v
PayFixSystem (src/payfix.hpp)
   |-- ComplaintList : manually linked records
   |-- ComplaintBST  : ID index referencing those records
   |-- urgentQ       : manually linked FIFO queue
   |-- normalQ       : manually linked FIFO queue
   |-- StatusStack   : linked LIFO snapshots per complaint
   |-- AuditTrail    : append-only linked event log
   `-- report()      : stable insertion sort of a temporary pointer array
```

The browser does not perform the DSA operations used to assess the course. It receives the C++ tree shape, list traversal, queue order, stack contents and insertion-sort passes through the HTTP API. JavaScript only calculates display summaries, filters rendered records, draws the visuals and controls animation.

### Important rules

- Registering creates a record and a sequential ID, inserts the ID into the BST and enqueues the ID in exactly one queue.
- `Process next` always chooses urgent before routine, and FIFO within each queue. It moves that case to Under Review. A registered case cannot bypass the queue by using a different UI screen.
- Resolution is available only for cases under review. It requires a note and ends in Resolved or Rejected.
- Every transition pushes the previous status, note and timestamp to a LIFO stack. Undo restores that snapshot. If the restored status is Registered, the complaint is returned to its original FIFO arrival position. A separate linked audit trail retains events even after Undo.
- Reports use descending amount, preserving registration order when amounts are equal. Insertion sort never rearranges the master linked list.
- Money is stored in integer paisa, and the UI displays PKR.

## File structure

```
PayFix/
  START_PAYFIX.bat          Windows start/compile
  RUN_TESTS.bat             Windows core tests
  start.sh                  Linux/macOS start/compile
  CMakeLists.txt            Optional CMake build
  .vscode/tasks.json        Build and run tasks in VS Code
  src/
    payfix.hpp              All DSA classes, controller, seed data, validation
    main.cpp                Local HTTP server, API routes, 24 core tests
  web/
    index.html              Application entry point
    styles.css              Approved theme, responsive layout and animations
    app.js                  UI pages, charts, API requests and DSA visualizations
    favicon.svg             PayFix mark
  tests/
    api_test.py             Optional stdlib Python HTTP smoke test (fresh server)
    browser_test.py         Optional offline browser integration harness
    QA_RESULTS.md           Verification notes
  previews/                 Actual code renders using C++ demo snapshots
  DSA_GUIDE.md              Complexity, viva notes, API map and demo sequence
  README.md                 This file
```

## Test the project

On Windows, double-click `RUN_TESTS.bat`. Alternatively, after compiling, run:

```powershell
.\payfix.exe --test
```

On Linux/macOS: `./payfix --test`.

Optional testing tools (not needed for running the website): `python tests/api_test.py ./payfix` on Linux, or `python tests/api_test.py .\payfix.exe` on Windows. This launches a separate short-lived server on a free local port and does not modify your running instance. For browser verification, see `tests/QA_RESULTS.md`.

## Demo limits and scope decisions

- Sample data is created on server start. It is kept in memory, intentionally matching the original proposal. Browser reloads retain it while the server stays open; restarting the server or resetting the demo recreates the 12 seed cases. IDs are unique within a running demo dataset, not across resets.
- The login screen is **demo-only**, implemented client-side to match the approved visual design. It is not authentication or authorization; the API is accessible to local processes. Do not enter real payment or customer data.
- The server binds only to IPv4 loopback (127.0.0.1); no production hosting, HTTPS, real refunds, real bank connections, database, account management, or external APIs.
- Maximum 500 cases per demo dataset; sort animation supports up to 50 cases (the full report supports all 500). This keeps the course demonstration responsive. The BST is intentionally not self-balancing.
- The original proposal was console-only and excluded a web frontend. This implementation changes that presentation scope to the approved browser GUI while retaining the specified DSA concepts. Confirm the revised presentation scope with your instructor if required.
- For development, use a single browser tab/workspace. The application is a local single-process simulation, not a multi-user production system.

See `DSA_GUIDE.md` for a viva-ready explanation of each structure, complexity, and a recommended demonstration sequence.
