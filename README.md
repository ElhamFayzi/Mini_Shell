# Mini Shell

A small Unix-style shell written in C, built step by step as a learning project.

The project is at an early stage. Right now the shell reads a line of input, splits it into arguments the way a real shell would before running a command, and prints those arguments back. It does not run programs yet. Running them is the next milestone.

## Current features

- **Interactive prompt loop:** prints `Enter data: ` and waits for input until you type `exit` or reach end of input (Ctrl-D).
- **Input of any length:** `get_input()` reads a whole line from `stdin` and doubles its buffer as needed, so long lines are not cut off.
- **Tokenizing:** splits the line on spaces and tabs using `strtok()`.
- **Dynamic `argv`:** stores tokens in an `argv` array that starts with room for 4 entries and doubles when it fills up. The array always ends with a `NULL` pointer, which is the format `execvp()` expects.
- **Empty lines:** blank lines, or lines with only whitespace, are skipped.
- **`exit` built-in:** typing `exit` ends the shell.
- **Memory cleanup:** the input buffer and `argv` array are freed on every loop iteration.

## Building

You only need a C compiler, such as `cc`, `gcc`, or `clang`.

```sh
cc -Wall -Wextra -o Mini_Shell Mini_Shell.c
```

## Usage

```sh
./Mini_Shell
```

Example session:

```text
Enter data: ls -la   /tmp
argv[0] ls
argv[1] -la
argv[2] /tmp
Enter data:
Enter data: echo	hello world
argv[0] echo
argv[1] hello
argv[2] world
Enter data: exit
OK close shop and go home
```

Extra spaces and tabs between words are ignored, and each word becomes its own `argv` entry.

## How it works

```
main loop
  ├─ print prompt
  ├─ get_input()        read a full line, growing the buffer as needed, strip trailing '\n'
  ├─ strtok(" \t")      split into tokens; argv[i] points into the input buffer
  ├─ argv[argc] = NULL  terminate the argument vector
  ├─ empty line?        → continue
  ├─ "exit"?            → free and quit
  └─ print argv[]       (placeholder for running the command)
```

The tokens are not copied. Each `argv[i]` points into the input buffer, so the buffer has to stay allocated for as long as `argv` is in use.

## Project structure

```
Mini_Shell/
├── Mini_Shell.c   # shell source: main loop and get_input()
└── README.md
```

## Roadmap

Planned next steps, roughly in order:

- [ ] Run external commands with `fork()`, `execvp()`, and `waitpid()`
- [ ] Report errors for unknown commands (`perror`)
- [ ] Built-ins: `cd`, `pwd`, `help`
- [ ] Show the exit status of the last command
- [ ] Handle quoted arguments (`"hello world"`) and escape characters
- [ ] I/O redirection (`<`, `>`, `>>`)
- [ ] Pipes (`cmd1 | cmd2`)
- [ ] Handle signals (Ctrl-C should not kill the shell itself)
- [ ] Background jobs (`&`)
- [ ] Add a Makefile

## Known limitations

- Commands are only printed. They are not run yet.
- Quotes and escape characters are not supported, so `"a b"` becomes two tokens.
- If `realloc()` fails, memory can leak. `get_input()` does not check the result of `realloc()`, and the `argv` growth path overwrites the original pointer before checking it.
