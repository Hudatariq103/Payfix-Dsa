# Verification summary

## Passed in the build environment (Linux)

- C++17 compilation using g++ with `-Wall -Wextra -pedantic`: passed, no warnings after cleanup.
- CMake configure/build and built-in tests: passed.
- Built-in DSA/controller suite (`payfix --test`): **24/24 passed**.
- AddressSanitizer and UndefinedBehaviorSanitizer with leak detection: core suite passed, no sanitizer findings reported.
- Direct localhost HTTP smoke test (`api_test.py`): **26/26 passed**. This checks static asset serving, host and mutation guards, validation, IDs, queue selection, search paths, resolution, undo, audit, sorting and reset.
- JavaScript syntax check (`node --check web/app.js`): passed.
- Offline Chromium DOM integration with a Python test transport to the actual local C++ HTTP server: **10/10 workflow groups passed**, zero uncaught JavaScript errors. Covered login/dashboard, registration/details and PKR, listing/filtering, urgent-first processing, BST search animation and resolution/undo, all DSA views, insertion-sort playback/step/reset, CSV content, reset/sign-out, and 390px mobile navigation. CSV content was checked by capturing the generated Blob, not a real browser download.
- Actual-code desktop previews were rendered using backend-generated demo snapshots. Dashboard, login, queue, BST search and sorting previews are included.

## Remaining manual acceptance

The managed browser in the build environment blocks direct URL navigation, including localhost. Rather than modify its policy, the DOM integration harness supplied local HTML/CSS/JavaScript and forwarded test requests through Python to the real C++ server. Therefore direct browser-to-localhost navigation, normal browser downloads and the Windows executable build have not been tested in this environment. The HTTP server itself was tested directly; the frontend was exercised with live backend responses. Confirm the final Windows run in Chrome or Edge using the startup script. The code uses Winsock on Windows and POSIX sockets on Linux/macOS.

## Optional reproducibility

First compile PayFix. Python is optional for additional tests only.

```
python tests/api_test.py ./payfix
```

For the offline browser integration harness, install the optional testing dependencies:

```
python -m pip install playwright
python -m playwright install chromium
python tests/browser_test.py ./payfix
```

On Windows, use `.\payfix.exe` as the executable argument instead. Set the environment variable `PAYFIX_CHROMIUM` if you want to use a specific installed Chromium executable. Both scripts start isolated servers on free local ports, so they do not reset another running PayFix instance.
