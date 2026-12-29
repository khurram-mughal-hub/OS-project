# ElevatorOS

ElevatorOS is a terminal-based, multi-elevator simulation written in C for Ubuntu and
WSL2. It demonstrates POSIX threads, mutexes, semaphores, condition variables,
scheduling, aging, and deadlock-prevention rules in an Operating Systems semester
project.

## Features in Half 1

- Random request generator thread and manual request entry.
- A bounded request queue with one queue mutex and `empty_slots` / `pending_items`
  semaphores.
- Three elevator threads with floor movement, doors, passenger capacity, and pause
  support.
- FCFS, SCAN-LOOK, and Priority-with-aging scheduling.
- A colored ANSI terminal menu and live building/status/event display.
- Non-blocking keyboard controls and clean thread shutdown.
- Three live queue/elevator states in the status panel; served and average-wait values
  are currently kept at the simple fixed test values until Phase 3 statistics.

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
make run
```

Useful targets:

```sh
make half1  # build Half 1 without Phase 3 code
make full   # build with -DPHASE3
make run    # build and run Half 1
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
6. Quit

During the live display:

- `p`: pause or resume
- `a`: add a manual request
- `1`: switch to FCFS
- `2`: switch to SCAN-LOOK
- `3`: switch to Priority-aging
- `q`: leave the live screen

## Lock-Order Rule

Every thread must use the fixed lock order:

```text
queue_lock -> elevator_lock -> display_lock
```

This order is defined in `include/config.h`. It prevents two threads from acquiring
mutexes in opposite orders and creating circular-wait deadlocks. UI and scheduler code
reads shared state carefully and releases elevator locks before display output.

## Phase 3 Plan

The logger, statistics, and emergency modules are small stubs guarded by `#ifdef
PHASE3`. The intended Half 2 work is a fork/pipe logger process, signal-based emergency
handling, and the complete statistics module.
