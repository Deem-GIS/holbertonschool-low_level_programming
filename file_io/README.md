# C - File I/O

This project covers POSIX file descriptors and low-level file input/output system calls (`open`, `read`, `write`, and `close`) in C programming.

## Learning Objectives
- How to create, open, close, read, and write files using system calls
- What are file descriptors and the three standard ones (`STDIN_FILENO`, `STDOUT_FILENO`, `STDERR_FILENO`)
- How to use the `O_RDONLY`, `O_WRONLY`, `O_RDWR`, `O_CREAT`, and `O_APPEND` flags
- What are file permissions and how to set them when creating a file with `open`
- The difference between a function and a system call

## Requirements
- Compiled on Ubuntu 20.04 LTS using `gcc` with options: `-Wall -Werror -Wextra -pedantic -std=gnu89`
- Code follows the **Betty** style
- Only the standard C library functions `malloc`, `free`, and `exit` are allowed
- Allowed system calls: `read`, `write`, `open`, `close`
- All files end with a new line

## Files

| File | Description |
| :--- | :--- |
| `main.h` | Header file containing required includes and function prototypes |
| `0-read_textfile.c` | Reads a text file and prints it to the POSIX standard output |

## Compilation Example
```bash
gcc -Wall -pedantic -Werror -Wextra -std=gnu89 0-main.c 0-read_textfile.c -o a
./a Requiescat

