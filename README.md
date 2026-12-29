# Log Analyzer

A command-line program that reads large log files on several threads and shows where the errors are.

**Built with:** C++20, CMake, standard library only

## Example

```
> log-analyzer sample/shop.log
Info:     5
Warnings: 1
Errors:   3
Skipped:  1 lines that could not be read

Services with the most errors
  2  payment
  1  login

Hours with the most errors
  2  2026-12-20 14:00
  1  2026-12-20 15:00

Finished in 4.968 ms
```

Each line of a log looks like this: `2026-12-20 14:03:11 ERROR payment Timeout after 3000 ms`

## Build and test

You need CMake and a C++20 compiler. It was built with Visual Studio 2026 and with GCC 16.

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

Use `--threads 4` to choose the number of threads.

## Speed

A file with 3 million lines (177 MB), on a computer with 16 logical cores. Middle value of three runs:

| Threads | Time |
| --- | --- |
| 1 | 133 ms |
| 2 | 83 ms |
| 4 | 66 ms |
| 8 | 54 ms |

It is not four times faster with four threads, because one thread reads the file from disk first. Try it yourself with `python make_big_log.py 3000000`.

## How it is built

| Part | Job |
| --- | --- |
| `src/log_line.cpp` | Turns one line of text into its parts |
| `src/thread_pool.h/.cpp` | A fixed number of threads that share one queue of tasks |
| `src/analyzer.cpp` | Splits a file into pieces, counts each piece on its own thread and adds up the results |
| `src/main.cpp` | Reads the arguments and prints the report |
| `tests/tests.cpp` | Six tests, run by CTest |

## Choices worth explaining

- **The threads share nothing while they count.** Each task fills its own report, and the reports are added up at the end. That needs no locks in the slow part.
- **A piece always ends at the end of a line.** Otherwise a line could be cut in half and counted wrong. One test splits a text in 1 to 50 pieces and checks that the result never changes.
- **`std::string_view` instead of `std::string`.** Parsing a line copies nothing. The text must stay alive until all threads are done, and that is why it is declared before the thread pool.
- **The pool's destructor joins its threads.** The caller cannot forget to do it (RAII).
