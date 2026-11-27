# Mini Shell

A small Unix-style shell written in C, built step by step as a learning project. It runs external commands and connects them into pipelines with the `|` operator.

## Current features

- **Interactive prompt:** enter commands at `Enter data: `. Type `exit` or press Ctrl-D to quit.
- **Command parsing:** the input buffer and argument array grow as needed. Spaces and tabs separate arguments, and blank lines are skipped.
- **External commands:** the shell starts programs with `fork()` and `execvp()`. If a program cannot be started, the child reports the error with `perror()`.
- **Pipelines:** `|` sends one command's standard output to the next command's standard input. You can chain multiple commands and omit spaces around `|`.
- **Background execution:** append `&` to a command or pipeline to return to the prompt without waiting for it to finish.
- **Ctrl-C:** the shell ignores Ctrl-C, while foreground child processes use the default interrupt behavior.

## Building

You only need a C compiler, such as `cc`, `gcc`, or `clang`.

```sh
cc -Wall -Wextra -o Mini_Shell Mini_Shell.c
```

## Usage

```sh
./Mini_Shell
```

```text
Enter data: echo hello
hello
Enter data: echo hello|tr a-z A-Z|grep HELLO
HELLO
Enter data: exit
OK close shop and go home
```

The pipeline sends `hello` through `tr` to uppercase it, then through `grep` to print the matching line. Put a command on each side of every `|`. A line such as `echo hello |` produces an `Invalid pipe syntax` error.

## How pipelines work

1. The shell inserts spaces around each `|` before splitting the line into tokens. It splits the tokens at each pipe into separate, null-terminated argument vectors.
2. The shell creates one pipe between each pair of adjacent commands and forks one child per command. Each child uses `dup2()` to connect its standard input to the previous pipe and its standard output to the next pipe, where applicable.
3. Each child closes its copies of the original pipe descriptors and calls `execvp()`. The parent closes its copies too, so readers can see end-of-file once the writers finish.
4. For a foreground pipeline, the shell starts all stages before waiting for them with `waitpid()`. For a background pipeline, it returns to the prompt after launching the stages.

## Project structure

```text
Mini_Shell/
├── Mini_Shell.c   # prompt, parsing, and command execution
└── README.md
```

## Roadmap

- [ ] Add built-ins such as `cd`, `pwd`, and `help`
- [ ] Show the exit status of the last command
- [ ] Handle quoted arguments and escape characters
- [ ] Add file redirection (`<`, `>`, `>>`)
- [ ] Reap completed background processes and add job control
- [ ] Add a Makefile

## Known limitations

- Quotes and escape characters are unsupported, so `"a b"` becomes two tokens and every `|` is treated as a pipe operator.
- The input and argument growth paths do not handle allocation failure safely.
