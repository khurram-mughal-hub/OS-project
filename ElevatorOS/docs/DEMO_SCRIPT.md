# ElevatorOS Demo Script

## 1. Opening and Build (about 60 seconds)

1. From the project directory, run `make clean && make full`.
2. Run `./build/elevatoros` or `make run`.
3. Say that Half 1 established the elevator engine and scheduling, while the full build
   adds process IPC, signals, statistics, and benchmarking.
4. Show the banner and the nine-item menu.
5. Khurram briefly identifies the request queue and producer modules.

## 2. Module 1: Request Queue (about 45 seconds)

1. Start simulation with menu option 1.
2. Point out random requests arriving in the building and event panels.
3. Add a manual request with `a`, choose a valid source/destination and priority.
4. Khurram explains that `empty_slots` and `pending_items` implement the bounded
   producer-consumer queue.
5. Show `include/request_queue.h` and `src/request_queue.c`.

## 3. Modules 2 and 3: Elevators and Scheduling (about 90 seconds)

1. Syed Ali shows the elevator floor, passenger count, and capacity in the live panel.
2. Pause and resume with `p`, then show elevator condition-variable sleeping.
3. Switch policies with `1`, `2`, and `3`.
4. Saifullah explains FCFS, SCAN-LOOK, aging, and elevator selection.
5. Show `src/elevator.c`, `src/scheduler.c`, and `src/dispatcher.c`.

## 4. Module 4: Emergency, IPC, and Statistics (about 120 seconds)

1. Press `e`, show the red emergency banner, and press `c` to resume.
2. From a second terminal, run `kill -USR1 <pid>` and `kill -USR2 <pid>`.
3. Explain that handlers only set `sig_atomic_t` flags and the UI loop performs real work.
4. Press `s` to show policy and elevator statistics, then `x` to export a CSV.
5. Bissam shows `src/emergency.c`, `src/logger.c`, `src/stats.c`, and `src/ui.c`.

## 5. Logger, Benchmark, and Shutdown (about 60 seconds)

1. Leave the live view, choose menu option 7, and run the benchmark.
2. Point out the green best-policy row and explain the shared seeded request sequence.
3. Return to the menu and quit with menu option 9.
4. Cat the newest `logs/elevatoros_*.log` file.
5. Run `ps aux | grep elevatoros` and explain that `waitpid()` reaps the logger child.
