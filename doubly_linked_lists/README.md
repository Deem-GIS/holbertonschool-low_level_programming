# C - Doubly linked lists

This directory contains C programs and functions implementing operations on doubly linked lists (`dlistint_t`) as part of the **Holberton School Low-Level Programming** curriculum.

## Data Structure

All functions use the following doubly linked list node definition (defined in `lists.h`):

```c
/**
 * struct dlistint_s - doubly linked list
 * @n: integer
 * @prev: points to the previous node
 * @next: points to the next node
 *
 * Description: doubly linked list node structure
 */
typedef struct dlistint_s
{
    int n;
    struct dlistint_s *prev;
    struct dlistint_s *next;
} dlistint_t;
