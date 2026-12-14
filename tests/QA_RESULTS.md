# Simplified backend verification

- Linux g++ C++14 build with warnings enabled: passed.
- Original core tests: 24/24 passed, including under AddressSanitizer and UndefinedBehaviorSanitizer.
- Original API tests: 33/33 passed, including two-step undo, queue invariants, stable sorting, hash collisions and duplicate transaction IDs.
- Offline Chromium browser test: first seven workflow groups passed (login/dashboard, registration/details, listing/filter, queue processing, BST/resolution/two undo actions, hash lookup/miss, linked list/BST/queue/stack views). The test runner timed out during sorting playback; the later browser groups were not verified in this run. Sorting frames and reporting were checked by API tests.
- Windows GCC 6.3 and a normal Windows browser run have not been verified. No production authentication is provided; localhost demo only.
