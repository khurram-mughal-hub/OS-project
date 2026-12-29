ROLE
You are an expert C systems programmer and a patient teacher. Help me build a university Operating Systems semester project called "ElevatorOS". Write clean, beginner-readable C code that a student can understand and explain in a lab viva.

PROJECT SUMMARY
ElevatorOS is a terminal-based multi-elevator control system simulation written in C for Ubuntu (WSL2). It shows real Operating Systems concepts: pthreads, mutex locks, semaphores (producer-consumer), CPU-style scheduling (FCFS, SCAN/LOOK, Priority with aging), starvation prevention, and deadlock prevention. There must be NO GUI library (no GTK, no Qt, no ncurses). Only standard C and POSIX libraries (pthread.h, semaphore.h, unistd.h, time.h, stdio.h, stdlib.h, string.h). All visuals are made with ANSI escape codes in the terminal.

SCOPE: BUILD ONLY "HALF 1" NOW (Phase 1 + Phase 2)
Half 1 must be fully working and complete by itself:
- Request system: request struct, random request generator thread, manual request input from the menu, shared request queue (bounded buffer).
- Elevator engine: one pthread per elevator, floor-by-floor movement, door open/close, passenger capacity limit, elevator state.
- Scheduling: dispatcher thread with three selectable policies: FCFS, SCAN/LOOK, and Priority scheduling with aging (to prevent starvation).
- Full synchronization: mutexes, semaphores/condition variables, no race conditions, no busy waiting, deadlock prevention using one fixed lock order.
- Terminal UI with colors (details below).
Do NOT implement Phase 3 now (logger process with fork/pipe, signal-based emergency mode, full statistics module). But create the Phase 3 files as small stubs wrapped in "#ifdef PHASE3 ... #endif" with TODO comments, so the second half can be added later without restructuring. Keep only a simple live counter in Half 1 (pending requests, served requests, average waiting time shown in the status panel).

DEFAULT CONFIG (in include/config.h, easy to change)
NUM_FLOORS 10, NUM_ELEVATORS 3, ELEVATOR_CAPACITY 8, QUEUE_SIZE 50, FLOOR_TRAVEL_MS 800, DOOR_TIME_MS 600, REQUEST_INTERVAL range 1-4 seconds, AGING_STEP_SECONDS 5.

CLEAN PROJECT FILE STRUCTURE (create exactly this)
ElevatorOS/
  Makefile
  README.md
  .gitignore            (ignore build/, logs/*.log, binaries)
  include/
    config.h            all constants and enums (policies, priorities, states, ANSI color macros)
    request.h           Request struct + helper prototypes
    request_queue.h     shared bounded-buffer queue API
    elevator.h          Elevator struct + elevator thread API
    scheduler.h         scheduling policies API
    dispatcher.h        dispatcher thread API
    generator.h         request generator thread API
    ui.h                terminal drawing API
    utils.h             time, sleep (ms), random helpers
    logger.h            (Phase 3 stub, under #ifdef PHASE3)
    stats.h             (Phase 3 stub, under #ifdef PHASE3)
    emergency.h         (Phase 3 stub, under #ifdef PHASE3)
  src/
    main.c              menu, initialization, thread creation, clean shutdown
    request.c
    request_queue.c
    generator.c
    elevator.c
    scheduler.c
    dispatcher.c
    ui.c
    utils.c
    logger.c            (Phase 3 stub)
    stats.c             (Phase 3 stub)
    emergency.c         (Phase 3 stub)
  docs/
    CODE_EXPLANATION.md simple-language explanation of every file and every OS concept used (see below)
  build/                (object files go here)
  logs/                 (empty folder with a .gitkeep file)

MODULE OWNERSHIP (write this in the top comment of each source file)
- Module 1 (Khurram): request.c, request_queue.c, generator.c. Concepts: producer-consumer, semaphores, mutex.
- Module 2 (Syed Ali): elevator.c. Concepts: pthreads, mutex, condition variables, race condition, deadlock prevention.
- Module 3 (Saifullah): scheduler.c, dispatcher.c. Concepts: scheduling, starvation, aging.
- Module 4 (Bissam Ali): ui.c, logger.c, stats.c, emergency.c, utils.c. Concepts: fork, pipe, signals (Phase 3), plus terminal UI and counters.
- main.c and config.h are shared.
Each .c file must start with a header comment: file name, module owner, purpose, OS concepts used, and which functions are important.

DESIGN (follow this architecture)
1. Generator thread (producer) creates random Requests (id, source floor, destination floor, priority NORMAL/VIP/EMERGENCY, arrival time) and puts them into the shared request queue. Manual requests from the menu go through the same queue.
2. Request queue is a bounded buffer protected by one mutex plus two semaphores: "empty_slots" (generator waits when full) and "pending_items" (dispatcher sleeps when empty). The queue must also allow the scheduler to scan pending requests and remove the chosen one (not only FIFO pop).
3. Dispatcher thread (consumer) waits on "pending_items", asks the scheduler which request to take and which elevator should serve it, and assigns it to that elevator's own assigned-request list.
4. Scheduling policies (switchable from the menu even while running):
   - FCFS: oldest request first.
   - SCAN/LOOK: elevators keep moving in one direction serving stops on the way, reverse only when no more stops ahead.
   - PRIORITY with aging: EMERGENCY > VIP > NORMAL; the effective priority of a waiting request increases every AGING_STEP_SECONDS so no request starves.
   Pick the best elevator by distance, direction and current load.
5. Each elevator is a pthread with its own state (floor, direction UP/DOWN/IDLE, DOORS_OPEN, passenger count, assigned requests). It sleeps with a condition variable when idle (no busy waiting), moves floor by floor, opens doors, drops passengers whose destination is the current floor, picks up waiting passengers if capacity allows, and respects the capacity limit.
6. DEADLOCK PREVENTION: every thread must always take locks in this fixed order: queue_lock, then elevator_lock, then display_lock. Document this rule in config.h and in the README.
7. A single UI thread (or the main thread) redraws the screen. Other threads only update shared state under locks and never print directly, except the UI function protected by display_lock.
8. Clean shutdown: a global "running" flag, wake all sleeping threads, pthread_join all threads, destroy all mutexes, semaphores and condition variables. No leaks, no zombie threads.

TERMINAL UI (attractive, colored, text-only)
- Use ANSI escape codes and Unicode box-drawing characters. Redraw by moving the cursor to home (\033[H) and hiding the cursor (\033[?25l) instead of clearing the screen every time, so there is no flicker. Restore the cursor on exit.
- Start screen: colored ASCII banner "ElevatorOS" with the subtitle "Multi-Elevator Control System | Operating Systems Project | UET Lahore".
- Main menu (colored, numbered): 1 Start simulation, 2 Choose scheduling policy (FCFS / SCAN-LOOK / Priority), 3 Add manual request, 4 Pause/Resume, 5 Change request speed, 6 Quit. (An "Emergency mode" item may be shown as "coming in Half 2".)
- Live simulation screen with three panels:
  a) Building view: a vertical shaft diagram, floor 10 at the top down to floor 1, one column per elevator. Show each elevator as a colored block on its current floor with an arrow: green = idle, cyan with up arrow = moving up, yellow with down arrow = moving down, magenta = doors open, red = full capacity. Show the passenger count inside the block. Show the number of people waiting on each floor next to the shaft.
  b) Status panel: for each elevator show floor, direction, passengers/capacity, next stop. Also show the active scheduling policy, pending requests in queue, served requests, and average waiting time.
  c) Event feed: the last 8 events with timestamps, colored by priority (NORMAL = white, VIP = yellow, EMERGENCY = bold red). Example: "[10:42:01] Request #14 floor 2 -> 8 (VIP) assigned to Elevator 2".
- Keyboard input during the simulation without breaking the screen (for example, press keys such as p = pause, a = add request, 1/2/3 = switch policy, q = quit). Use termios non-blocking input or a separate input thread; restore the terminal settings on exit.
- The program must look good in the Ubuntu WSL terminal (Windows Terminal). Define all colors as macros in config.h.

CODE QUALITY RULES
- Language: C (gcc, -std=c11 -D_POSIX_C_SOURCE=200809L), compile with -Wall -Wextra -pthread with ZERO warnings.
- Simple, readable code: short functions, meaningful names, no clever tricks. English comments above every function explaining what it does and which OS concept it uses.
- Check return values of pthread_*, sem_* calls and malloc.
- No global variable soup: group shared data in structs, but a few clearly named globals (queue, elevators array, running flag) are fine.
- Must be free of data races and deadlocks (test mentally with valgrind --tool=helgrind in mind).

MAKEFILE
Targets: "make half1" (default, builds without PHASE3), "make full" (builds with -DPHASE3), "make run", "make clean". Output binary: build/elevatoros. Object files in build/.

DOCUMENTATION FILES
- README.md: project description, features of Half 1, folder structure, how to build and run on Ubuntu/WSL (install command: sudo apt install build-essential), menu controls, lock-order rule, and a short "Half 2 plan" section.
- docs/CODE_EXPLANATION.md: for every source file, explain in 4-6 simple sentences what it does, which module owner it belongs to, and which OS concept it demonstrates and WHY that concept is needed (for example, what race condition the mutex prevents). Also add a short "viva questions and answers" section per module (3 questions each).

HOW TO WORK
Do not dump everything at once. Work in this order and stop after each step so I can compile and test:
Step 1: create the folder structure, config.h, Makefile, .gitignore and empty compilable files.
Step 2: utils, request, request_queue, generator (Module 1), with a tiny test in main.c that prints generated requests.
Step 3: elevator.c (Module 2) with threads, movement and the capacity limit.
Step 4: scheduler.c and dispatcher.c (Module 3) with all three policies and aging.
Step 5: ui.c and the final main.c with the colored menu and live screen.
Step 6: README.md and docs/CODE_EXPLANATION.md.
After each step, tell me the exact commands to compile and test it, and list any known limitations. Ask me if something is unclear instead of guessing.