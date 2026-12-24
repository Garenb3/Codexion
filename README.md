*This project has been created as part of the 42 curriculum by gbaghsar.*

# Codexion

## Description

Codexion is a concurrency simulation written in C with POSIX threads. Coders sit in a circle and alternate between compiling, debugging and refactoring. Compiling needs two USB dongles, one on each side, and there are only as many dongles as coders (a single coder has only one). A coder who does not start compiling within `time_to_burnout` milliseconds of their last compile start (or of the simulation start) burns out.

The goal is to share the dongles without deadlocks and to keep every coder alive when the parameters allow it. The simulation stops when one coder burns out, or when every coder has compiled `number_of_compiles_required` times.

## Instructions

Compile:

```sh
make
```

Other rules: `make clean`, `make fclean`, `make re`.

Run:

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
    time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning |
|---|---|
| `number_of_coders` | Number of coders and dongles, at least 1 |
| `time_to_burnout` | Maximum time in ms between two compile starts |
| `time_to_compile` | Compile duration in ms, holding two dongles |
| `time_to_debug` | Debug duration in ms |
| `time_to_refactor` | Refactor duration in ms |
| `number_of_compiles_required` | Compiles each coder must reach |
| `dongle_cooldown` | Time in ms a released dongle stays unavailable |
| `scheduler` | `fifo` or `edf` |

All arguments are mandatory. The numbers must be non-negative integers.

Example:

```sh
./codexion 5 800 200 200 200 7 0 edf
```

Each state change is printed as `timestamp_in_ms coder_number message`.

## Blocking cases handled

**Deadlock.** A deadlock needs all four of Coffman's conditions: mutual exclusion, hold and wait, no preemption and circular wait. A dongle can only have one user, so mutual exclusion stays. Two other conditions are broken:

- *Hold and wait:* the scheduler gives a coder both dongles at once, or neither. No coder keeps one dongle while waiting for the other.
- *Circular wait:* the two dongle mutexes are always locked in increasing dongle id order.

**Starvation.** Requests are stored in a binary heap written for this project. With `fifo`, they are ordered by their insertion order, using a sequence number assigned when each request enters the scheduler. With `edf`, they are ordered by deadline (`last_compile_start + time_to_burnout`), with coder number used to break ties. A waiting request holds back a lower-priority neighbour if letting that neighbour compile could delay it. A neighbour that would not delay it may go ahead, so unrelated dongles are not left idle.

**Cooldown.** Each dongle stores `cooldown_until`. It is not granted before that time. 
The scheduler thread checks the waiting requests again every 0.5 ms.

**Burnout detection.** A separate monitor thread checks every coder's deadline about every millisecond. When a deadline has passed, it sets the finished flag, prints the burnout message and wakes the waiting threads.

**Log serialization.** All messages go through one function protected by a mutex, so lines never mix. Nothing is printed after a burnout message.

**Single coder.** With one dongle the coder can never compile. They take the dongle and burn out.

## Thread synchronization mechanisms

The program uses one thread per coder, one scheduler thread and one monitor thread.

| Primitive | Role |
|---|---|
| `scheduler->mutex` | Protects the request heap, `finished`, `compiles_done`, `last_comp` and `has_dongles` |
| `scheduler->grant` (condition) | Coders wait on it until the scheduler gives them their dongles |
| `dongle->mutex` | Protects the state of one dongle (`available`, `cooldown_until`) |
| `out_mutex` | Protects the output and `log_stopped` |

**Event notification.** The program uses a POSIX condition variable (`scheduler->grant`) to notify waiting coder threads when dongles are granted or the simulation finishes. Coders wait in a loop that checks the shared state, so spurious wakeups are handled correctly. No separate custom event abstraction is implemented.

**Coder and scheduler.** A coder locks the scheduler mutex, inserts a request, then waits on `grant` until `has_dongles` is set. The scheduler thread checks the request heap every 0.5 ms and broadcasts `grant` when it gives out dongles. The wait is inside a loop, so a spurious wakeup is harmless.

**Coder and monitor.** Coders do not talk to each other or to the monitor directly. They share data protected by the scheduler mutex: the monitor reads `last_comp` and `compiles_done` while holding it, and coders check `finished` under the same mutex while they work.

**Race prevention example.** Without the mutex, the monitor could read `last_comp` while the scheduler is changing it and report a false burnout. Both accesses happen under `scheduler->mutex`, so this cannot happen.

**Lock order.** Mutexes are taken in this order: scheduler, then dongles, then output. No thread takes them in the reverse order.

## Resources

- [POSIX Threads Programming, LLNL](https://hpc-tutorials.llnl.gov/posix/)
- [pthreads manual page](https://man7.org/linux/man-pages/man7/pthreads.7.html)
- [Dining philosophers problem](https://en.wikipedia.org/wiki/Dining_philosophers_problem)
- [Deadlock and Coffman's conditions](https://en.wikipedia.org/wiki/Deadlock_(computer_science))

### Use of AI

AI tools were used to:
- Help identify potential errors and edge cases.
- Assist with creating the Makefile.
- Help draft and review this README.
- Review the implementation against the subject requirements.

All implementation decisions and final code were reviewed by the project author.
