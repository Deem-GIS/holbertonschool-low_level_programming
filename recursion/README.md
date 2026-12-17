# C - Recursion

This project introduces the concept of recursion in C programming, focusing on how to implement recursive functions without using loops, global variables, or static variables.

## Learning Objectives
- What is recursion
- How to implement recursion
- In what situations you should implement recursion
- In what situations you shouldn't implement recursion

## Requirements
- Compiled on Ubuntu 20.04 LTS using `gcc` with options: `-Wall -Werror -Wextra -pedantic -std=gnu89`
- Code follows the **Betty** style
- No global or static variables allowed
- No loops (`for`, `while`, `do...while`) allowed
- Standard library functions (like `printf`, `puts`) are forbidden
- Only `_putchar` is used for output

## Files

| File | Description |
| :--- | :--- |
| `main.h` | Header file containing function prototypes and `_putchar` prototype |
| `0-puts_recursion.c` | Prints a string followed by a new line using recursion |

## Compilation Example
```bash
gcc -Wall -pedantic -Werror -Wextra -std=gnu89 _putchar.c 0-main.c 0-puts_recursion.c -o 0-puts_recursion
./0-puts_recursion

