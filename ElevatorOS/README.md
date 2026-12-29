# ElevatorOS

ElevatorOS is a terminal-based, multi-elevator simulation for Ubuntu and WSL2. It
demonstrates POSIX threads, mutexes, semaphores, condition variables, scheduling,
aging, process creation, pipes, signals, statistics, and deadlock prevention.

## Features

- Random and manual request generation.
- A bounded queue with one mutex and `empty_slots` / `pending_items` semaphores.
- Three elevator pthreads with floor movement, doors, and passenger capacity.
- FCFS, SCAN-LOOK, and Priority-with-aging scheduling.
- Fork/pipe logging through a separate logger process.
- Signal-based emergency evacuation and keyboard emergency controls.
- Per-policy and per-elevator statistics with CSV export.
- Accelerated benchmark comparison of all scheduling policies.
- ANSI-colored terminal UI with non-blocking keyboard input.

## Folder Structure

```text
ElevatorOS/
  Makefile
  README.md
  .gitignore
  include/
    config.h
    request.h
    request_queue.h
    elevator.h
    scheduler.h
    dispatcher.h
    generator.h
    ui.h
    utils.h
    logger.h
    stats.h
    emergency.h
  src/
    main.c
    request.c
    request_queue.c
    elevator.c
    scheduler.c
    dispatcher.c
    generator.c
    ui.c
    utils.c
    logger.c
    stats.c
    emergency.c
  docs/
    CODE_EXPLANATION.md
  build/
  logs/
    .gitkeep
```

## Requirements

Ubuntu or WSL2 with GCC and POSIX development tools:

```sh
sudo apt install build-essential
```

## Build and Run

From the `ElevatorOS` directory:

```sh
make half1
make full
make run
```

Useful targets:

```sh
make half1  # build Half 1 without Phase 3 code
make full   # build with -DPHASE3
make run    # build and run the full build
make        # build the full build (default target)
make clean  # remove build/
```

The executable is written to `build/elevatoros`.

## Menu Controls

The main menu provides:

1. Start simulation
2. Choose FCFS, SCAN-LOOK, or Priority-aging
3. Add a manual request
4. Pause or resume
5. Change the random request interval
6. Statistics
7. Compare all policies (benchmark)
8. Emergency mode demo
9. Quit

During the live display:

- `p`: pause or resume
- `a`: add a manual request
- `1`: switch to FCFS
- `2`: switch to SCAN-LOOK
- `3`: switch to Priority-aging
- `e`: trigger fire alarm
- `c`: clear fire alarm
- `s`: open the statistics screen
- `x`: export policy statistics to CSV
- `q`: leave the live screen

The live screen also displays the program PID. From a second terminal, trigger or
clear the alarm with:

```sh
kill -USR1 <pid>
kill -USR2 <pid>
```

`SIGINT` and `SIGTERM` request graceful shutdown.

## Lock-Order Rule

Every thread must use the fixed lock order:

```text
queue_lock -> elevator_lock -> display_lock -> log_lock -> stats_lock
```

This order is defined in `include/config.h`. It prevents two threads from acquiring
mutexes in opposite orders and creating circular-wait deadlocks. UI and scheduler code
reads shared state carefully and releases elevator locks before display output.

## Logs and CSV Files

The full build creates timestamped logger files in:

```text
logs/elevatoros_<date>_<time>.log
```

Press `x` in the live screen or use the statistics screen export path to create:

```text
logs/stats_<date>_<time>.csv
```

Generated `.log` and `.csv` files are ignored by Git. `logs/.gitkeep` is retained.
