# ElevatorOS Test Report

Fill the Result and Screenshot columns after running each test.

| ID | What is tested | Steps | Expected result | Result | Screenshot |
|---|---|---|---|---|---|
| T01 | Queue full behavior | Start simulation with the generator; let 50 requests enter or manually add requests until queue capacity is reached. | The 51st producer waits on `empty_slots`; no request is overwritten. | PASS/FAIL - to be filled by me | |
| T02 | Queue empty behavior | Start with no requests and wait before adding one. | The dispatcher blocks on `pending_items` without busy waiting. | PASS/FAIL - to be filled by me | |
| T03 | Request ownership | Add or generate several requests and observe assignments. | One elevator receives a request once; no duplicate assignment occurs. | PASS/FAIL - to be filled by me | |
| T04 | Capacity limit | Add enough requests for one elevator to fill, then observe passenger count. | Passenger count never exceeds `ELEVATOR_CAPACITY`. | PASS/FAIL - to be filled by me | |
| T05 | FCFS policy | Add requests from different floors and switch to policy 1. | Requests are selected in oldest-arrival order. | PASS/FAIL - to be filled by me | |
| T06 | SCAN-LOOK policy | Switch to policy 2 and observe request selection. | Requests ahead of elevator movement are preferred before reversing direction. | PASS/FAIL - to be filled by me | |
| T07 | Priority-aging policy | Switch to policy 3 and leave a normal request waiting. | The normal request gains aging priority and eventually avoids starvation. | PASS/FAIL - to be filled by me | |
| T08 | Policy switch while running | Start simulation, then press 1, 2, and 3 in succession. | Current policy changes immediately with no thread crash or duplicate request. | PASS/FAIL - to be filled by me | |
| T09 | Pause/resume | Press `p` twice during a live run. | Elevator and generator activity pause and resume correctly. | PASS/FAIL - to be filled by me | |
| T10 | Manual request | Press `a`, enter valid source, destination, and priority. | Request appears in the queue and is assigned and served. | PASS/FAIL - to be filled by me | |
| T11 | Keyboard emergency | Press `e`, wait, then press `c`. | Banner appears, elevators park at floor 1, and traffic resumes after clear. | PASS/FAIL - to be filled by me | |
| T12 | SIGUSR1/SIGUSR2 emergency | Start full build; run `kill -USR1 <pid>`, wait, then `kill -USR2 <pid>`. | Alarm starts and clears without unsafe signal-handler calls. | PASS/FAIL - to be filled by me | |
| T13 | Logger file creation | Run `make full && make run`, wait for requests, and quit. | A timestamped `logs/elevatoros_<date>_<time>.log` file contains requests and assignments. | PASS/FAIL - to be filled by me | |
| T14 | No logger zombie | Run `ps aux | grep elevatoros` while full build runs, then quit and check again. | Child logger appears while running and neither parent nor child remains after quit. | PASS/FAIL - to be filled by me | |
| T15 | Clean shutdown | Start live simulation and press `q`, then quit from the menu. | Threads are joined, pipe is closed, mutexes/semaphores are destroyed, terminal cursor returns. | PASS/FAIL - to be filled by me | |
| T16 | Statistics screen | Run requests, press `s`, and inspect the policy/elevator sections. | Served counts, wait/turnaround values, and utilization bars update. | PASS/FAIL - to be filled by me | |
| T17 | CSV export | Press `x` in the live screen and list `logs/`. | A timestamped `logs/stats_<date>_<time>.csv` file is created with all policies. | PASS/FAIL - to be filled by me | |
| T18 | Benchmark fairness | Choose menu 7 and run the three policies twice. | Each policy receives the same seeded 24-request sequence and comparable timings. | PASS/FAIL - to be filled by me | |
| T19 | Benchmark screen | Complete menu 7. | Table shows served requests, average wait, maximum wait, and green best policy. | PASS/FAIL - to be filled by me | |
| T20 | Half 1 build compatibility | Run `make clean && make half1`, then run `build/elevatoros`. | `half1` builds without PHASE3 and remains menu/queue/scheduling compatible. | PASS/FAIL - to be filled by me | |
| T21 | Full build compatibility | Run `make clean && make full` and build with zero warnings. | Full executable includes logger, stats, emergency, and benchmark code. | PASS/FAIL - to be filled by me | |
