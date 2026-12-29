# ElevatorOS Code Explanation

This guide explains the files in the project using simple language. It is based on the
functions and structures that exist in the current source code.

## Main Entry Point

### `src/main.c`

`main.c` belongs to the shared module. It initializes the request queue, elevators,
scheduler, dispatcher, and generator. It then creates the colored menu and starts the
three elevator threads plus the dispatcher and generator when simulation begins.
Its `stop_simulation` function posts wake-up signals, joins every thread, and prevents
the main program from exiting while worker threads are still running. The `main`
function also handles manual requests and live keyboard keys such as pause, policy,
and quit.

## Module 1 - Khurram

### `src/request.c`

`request.c` belongs to Module 1. `request_create` fills the id, source floor,
destination floor, priority, and arrival time of a `Request`. `request_priority_name`
turns the priority enum into text for the menu and event feed.
The file gives the whole system one common request format. It is also the source used
by FCFS and Priority-aging to calculate waiting order.

### `src/request_queue.c`

`request_queue.c` implements the shared bounded buffer. `request_queue_init` creates
the queue mutex and the two semaphores, while `request_queue_destroy` releases them.
`request_queue_push` waits for an empty slot and protects the circular-array update
with `queue_lock`. `request_queue_get` and `request_queue_count` provide locked reads,
and `request_queue_remove` removes a request chosen by the scheduler.
The mutex stops producers and consumers from changing queue fields together, while the
semaphores make producers wait when full and the dispatcher wait when empty.

### `src/generator.c`

`generator.c` contains the request producer thread. `generator_init` stores the queue
and request interval, and `generator_set_running` / `generator_set_paused` connect
the shared stop and pause flags.
`generator_thread` creates random source floors, destination floors, and priorities,
then calls `request_queue_push`. It checks the pause flag and sleeps for an interval
instead of continuously running a CPU loop.
The thread is a producer in the producer-consumer pattern, and the queue semaphores
prevent it from adding requests beyond `QUEUE_SIZE`.

### `include/request.h`

`request.h` defines the `Request` structure and request helper prototypes. The structure
contains the id, source floor, destination floor, priority, and arrival time.
It provides a shared interface for producers, the queue, scheduler, and elevators.

### `include/request_queue.h`

`request_queue.h` defines the bounded queue structure and its mutex/semaphore fields.
It declares initialization, destruction, push, remove, get, and count operations.
This header is the public interface for producer-consumer synchronization.

### `include/generator.h`

`generator.h` defines the `Generator` structure used by the producer thread. It includes
the queue pointer, interval range, running flag, and pause flag.
The header declares initialization and setter functions for those shared values.

## Module 2 - Syed Ali

### `src/elevator.c`

`elevator.c` implements one elevator pthread. `elevator_init` creates the elevator
mutex and condition variable, and `elevator_destroy` releases both resources.
`elevator_add_request` stores an assigned request and broadcasts the condition variable,
while `elevator_thread` waits until work or shutdown is available.
The thread moves one floor at a time, opens and closes doors, loads passengers, and
drops passengers at their destination. A mutex protects the floor, direction, state,
passenger count, and request lists against races.
The condition variable prevents idle elevators from busy waiting, and passenger checks
prevent the count from exceeding `ELEVATOR_CAPACITY`.

### `include/elevator.h`

`elevator.h` defines the `Elevator` structure and elevator thread API. It stores state,
floor, passenger counts, assigned and onboard requests, thread id, mutex, condition
variable, and running/pause pointers.
This structure lets the dispatcher and UI read or update one elevator in a controlled way.

## Module 3 - Saifullah

### `src/scheduler.c`

`scheduler.c` contains request and elevator selection. `scheduler_init` and
`scheduler_set_policy` set the active scheduling mode.
FCFS chooses the oldest request, Priority-aging adds age credit to normal, VIP, and
emergency priorities, and SCAN-LOOK uses the first elevator's direction and floor.
`scheduler_choose_elevator` compares distance, direction, passenger count, and assigned
count to select the best elevator.
The aging calculation reduces starvation because waiting requests gain effective priority
as time passes.

### `src/dispatcher.c`

`dispatcher.c` implements the consumer thread. `dispatcher_init` connects the dispatcher
to the shared queue and scheduler, and the setter functions connect running/pause flags.
`dispatcher_thread` waits on `pending_items`, chooses a request index and elevator,
and assigns the request with `elevator_add_request`.
It removes the chosen item from the queue only after elevator selection succeeds.
If every elevator is too full, it posts the pending semaphore again and waits briefly
instead of losing the request.

### `include/scheduler.h`

`scheduler.h` defines the `Scheduler` structure and scheduling API. It contains the
policy, elevator array pointer, and elevator count.
The header makes policy changes and request/elevator selection available to `main.c`
and `dispatcher.c`.

### `include/dispatcher.h`

`dispatcher.h` defines the dispatcher structure and its thread API. It links the
dispatcher to a scheduler and request queue.
Running and pause pointers allow the main menu to stop or suspend dispatching cleanly.

## Module 4 - Bissam Ali

### `src/ui.c`

`ui.c` implements the terminal interface. `ui_init` saves terminal settings, hides the
cursor, and switches to keyboard input mode. `ui_shutdown` restores the original
terminal settings and cursor.
`ui_enable_line_input` and `ui_enable_key_input` switch between typed menu input and
non-blocking live-screen keys. `ui_show_banner` and `ui_show_menu` draw the welcome
screen and numbered controls.
`ui_draw_live` snapshots elevator/queue state and draws the building, status panel,
and event feed. `ui_add_event` stores timestamped events in a circular eight-entry list.
The `display_lock` protects terminal output and event-feed updates, while ANSI macros
provide text colors without a GUI library.

### `src/utils.c`

`utils.c` provides timing and random helper functions. `utils_sleep_ms` uses
`nanosleep` so threads sleep without busy waiting.
`utils_elapsed_seconds` gives scheduler aging elapsed-time values.
`utils_random_int` generates an inclusive random range under a mutex, and
`utils_seed_random` seeds the random generator with time and monotonic clock data.
The random mutex prevents simultaneous generator operations from corrupting `rand`
state in a threaded program.

### `src/logger.c`

`logger.c` belongs to Module 4 and is compiled only by the full build. `logger_init`
creates a pipe and forks one logger child, while `log_event` sends fixed-size records
through the pipe. `logger_shutdown` closes the write end and waitpid()s the child,
preventing a zombie process.
The child performs blocking `read()` calls and writes timestamped lines to
`logs/elevatoros_<date>_<time>.log`; it does not draw the UI. A mutex named `log_lock`
serializes records from producer, dispatcher, elevator, and emergency threads.
This design separates terminal work from file I/O and lets the pipe provide
process-to-process communication.

### `src/stats.c`

`stats.c` belongs to Module 4 and collects request timing and elevator counters.
`stats_record_pickup` stores pickup time, and `stats_record_dropoff` calculates waiting
and turnaround time and updates the active policy. `stats_record_move` tracks elevator
distance, while `stats_get_elevator` calculates utilization.
The `stats_lock` protects shared policy counters, pickup records, and elevator counters.
The statistics screen and CSV exporter use the same locked getters so UI reads and worker
updates cannot race.

### `src/emergency.c`

`emergency.c` belongs to Module 4 and registers asynchronous signal handlers.
The SIGUSR1 handler sets the alarm-on flag, SIGUSR2 clears it, and SIGINT/SIGTERM set
the graceful-shutdown flag. No handler uses printf, malloc, mutexes, or any other
non-async-signal-safe function.
The normal main/UI loop consumes the flags and performs logging and state changes.
The generator and dispatcher stop assignment during an alarm, and elevators finish
their current floor before evacuating. This design keeps signal handling short and
prevents unsafe work during interrupted system calls.

### `include/ui.h`

`ui.h` declares the terminal setup, menu, live drawing, keyboard mode, and event APIs.
It connects UI code to elevators, scheduler, queue, and request priorities.

### `include/utils.h`

`utils.h` declares timing, elapsed-time, random number, and random seeding functions.
It keeps these common helpers available to generator, elevator, scheduler, and UI code.

### `include/logger.h`

`logger.h` exposes logger initialization and shutdown only under `PHASE3`.
Its guard prevents Half 1 builds from requiring a Phase 3 implementation.

### `include/stats.h`

`stats.h` exposes statistics initialization and shutdown only under `PHASE3`.
It reserves the public API for later shared-counter implementation.

### `include/emergency.h`

`emergency.h` exposes emergency initialization and shutdown only under `PHASE3`.
It reserves the interface for signal-based emergency behavior in Half 2.

## Shared Files

### `include/config.h`

`config.h` owns the project constants, scheduling and priority enums, elevator states,
and ANSI color macros.
It also documents the fixed lock order:
`queue_lock -> elevator_lock -> display_lock -> log_lock -> stats_lock`.
Using this order consistently prevents circular waiting in threads that share several
resources.

### `Makefile`

The Makefile defines `half1`, `full`, `run`, and `clean` targets. `half1` builds the
source files with pthread support and without `PHASE3`. `full` adds `-DPHASE3`, and
`run` executes `build/elevatoros`.

### `.gitignore`

`.gitignore` excludes build outputs, object files, and generated log files. It keeps
the repository focused on source code and project documentation.

## Viva Questions and Answers

### Module 1 - Request and Queue

1. **Why use a mutex and semaphores?**  
   The mutex protects the queue array and count. The semaphores make producers wait for
   empty slots and consumers wait for pending items.

2. **What happens when the queue is full?**  
   `request_queue_push` waits on `empty_slots` instead of overwriting existing requests.

3. **Why is this called a bounded buffer?**  
   It has at most `QUEUE_SIZE` requests, and the empty/pending semaphores enforce that
   fixed limit.

### Module 2 - Elevator Engine

1. **Why use a mutex in each elevator?**  
   It prevents multiple threads from reading or changing the floor and passenger count
   at the same time.

2. **Why use a condition variable?**  
   An idle elevator sleeps until work is added or shutdown is requested. This avoids busy
   waiting.

3. **How is capacity protected?**  
   A passenger is added only if `passenger_count` is below `ELEVATOR_CAPACITY`.

### Module 3 - Scheduling and Dispatch

1. **How does aging prevent starvation?**  
   A request gains effective priority every `AGING_STEP_SECONDS`, so a long wait can
   move it ahead of newer low-priority requests.

2. **Why does the dispatcher need the pending semaphore?**  
   It blocks until at least one request exists instead of repeatedly checking the queue.

3. **How does elevator selection work?**  
   The scheduler compares floor distance, direction, passenger count, and assigned load.

### Module 4 - UI and Utilities

1. **Why does the UI use ANSI escape codes?**  
   Standard escape sequences provide colors and cursor movement without requiring GTK,
   ncurses, or another GUI library.

2. **Why does `utils_random_int` use a mutex?**  
   It serializes access to the C random generator so concurrent threads do not race while
   updating it.

3. **Why are logger, stats, and emergency code guarded?**  
   The guards keep Half 1 compilable and reserve the files for Half 2's `PHASE3` features.

### Module 4 - Logger

1. **Why fork a separate logger process?**  
   The child isolates file writing from UI and elevator threads. It receives records
   through IPC instead of touching terminal output.

2. **Why use a pipe?**  
   A pipe provides blocking process-to-process communication. The parent sends fixed-size
   records and the child reads them until the write end closes.

3. **Why `waitpid()` on shutdown?**  
   `waitpid()` reaps the exited child, so it does not remain in the process table as a
   zombie process.

### Module 4 - Statistics

1. **Why protect counters with `stats_lock`?**  
   Elevator threads update timing and utilization while the UI reads them, so the mutex
   prevents simultaneous unsafe access.

2. **How is waiting time calculated?**  
   It is the difference from request arrival time to elevator pickup time.

3. **How is elevator utilization calculated?**  
   It compares estimated busy floor/travel time with elapsed simulation time and displays
   the result as a percentage.

### Module 4 - Emergency

1. **Why are signal handlers so short?**  
   Signal handlers may interrupt arbitrary code, so they use only async-signal-safe
   `sig_atomic_t` flag writes and defer real work to normal threads.

2. **What happens to assigned requests during evacuation?**  
   Assigned requests are returned to the bounded queue so they remain available after
   the alarm is cleared.

3. **How do elevators sleep while parked?**  
   Each elevator waits on its condition variable while the emergency flag remains set,
   avoiding busy waiting and waking immediately when cleared.
