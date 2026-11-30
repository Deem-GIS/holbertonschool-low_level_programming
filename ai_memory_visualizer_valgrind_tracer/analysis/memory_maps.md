# Memory Maps & Lifetime Analysis (`Task 0`)

> **Environment & Layout Assumptions:** Memory offsets and sizes in this analysis assume a standard 64-bit LP64 Linux environment (`sizeof(int) == 4`, `sizeof(void *) == 8`, downward-growing call stack, and glibc `ptmalloc` heap allocator) compiled with `-Wall -Wextra -Werror -pedantic -std=gnu89 -g`. Exact virtual addresses vary per execution due to ASLR, while relative frame ordering and byte offsets remain deterministic.

---

## 1. Memory Regions & Storage Duration Reference

| Memory Region | Storage Duration | Allocation & Deallocation Mechanism | Lifetime & Ownership Rules |
| :--- | :--- | :--- | :--- |
| **Read-Only Data (`.rodata`)** | Static | Loaded into process virtual memory by the OS loader before `main()` starts. | Valid until process termination; immutable (writing triggers `SIGSEGV`). Holds string literals. |
| **Call Stack** | Automatic | Stack pointer (`%rsp`) adjusts automatically on function entry (push frame) and exit (pop frame) in LIFO order. | Local variables exist only while their enclosing stack frame is active. Returning an address to a local stack variable creates a dangling pointer. |
| **Heap** | Dynamic | Explicitly requested via `malloc()` and released via `free()`. | Lives independently of function call frames until explicitly passed to `free()` or process exit. Requires clear single-owner deallocation discipline. |

---

## 2. Program 1: `programs/stack_example.c` (Mandatory)

### 2.1 Overview & Memory Region Breakdown
`stack_example.c` allocates **zero heap memory**. All execution state lives in `.rodata` (string literals `"enter"`, `"exit"`, and `printf` format strings) and across active **call stack frames**.

* **`main()` Frame:** Active from program start until `return 0;`. Contains no local C variables (only saved frame pointer/return metadata).
* **`walk_stack(int depth, int max_depth)` Frames:** Because `walk_stack` recurses from `depth = 0` up to `depth = 3`, **4 distinct `walk_stack` frames coexist simultaneously** on the stack at peak recursion. Each frame maintains its own independent copies of `depth`, `max_depth`, and `marker` (`depth * 10`).
* **`dump_frame(const char *label, int depth)` Frame:** Because `dump_frame` is a leaf function (makes no further calls), **at most 1 `dump_frame` frame exists** at any instant. It is pushed upon call and immediately popped upon return.

### 2.2 Step-by-Step Execution & Stack State Trace

On x86-64 Linux, the stack grows downward from higher virtual addresses toward lower virtual addresses.

| Step | Execution Point | Active Call Stack (Higher Addr → Lower Addr) | Live Variables, Values & Pointer States |
| :--- | :--- | :--- | :--- |
| **1** | `main()` enters | `main` | No local variables in `main`. |
| **2** | `walk_stack(0, 3)` enters | `main` → `walk_stack(0)` | `depth=0`, `max_depth=3`, `marker=0` at fixed stack address `Addr_M0`. |
| **3** | `dump_frame("enter", 0)` enters | `main` → `walk_stack(0)` → `dump_frame` | `label` → `.rodata` `"enter"`, `depth=0`, `local_int=100`, `p_local == &local_int`, `local_buf="A\0"`. |
| **4** | `dump_frame("enter", 0)` returns | `main` → `walk_stack(0)` | `dump_frame` frame popped; `local_int`, `local_buf`, and `p_local` lifetimes end. |
| **5** | Recursive calls (`depth` 1 → 2) | `main` → `walk_stack(0)` → `walk_stack(1)` → `walk_stack(2)` | Separate frames hold `marker=0` (`Addr_M0`), `marker=10` (`Addr_M1`), and `marker=20` (`Addr_M2`). |
| **6** | `walk_stack(3, 3)` enters (peak) | `main` → `walk_stack(0..3)` | 4 `walk_stack` frames coexist; `walk_stack(3)` holds `marker=30` (`Addr_M3`). |
| **7** | `dump_frame("enter", 3)` runs & pops | `main` → `walk_stack(0..3)` → `dump_frame` (then pops) | Lowest stack addresses reached (`local_int=130`, `local_buf="D\0"`). Base case `3 < 3` is false; recursion stops. |
| **8** | `dump_frame("exit", 3)` runs & pops | `main` → `walk_stack(0..3)` → `dump_frame` (then pops) | **Frame reuse:** Pushed directly below `walk_stack(3)` at the same virtual addresses used in Step 7. |
| **9** | Unwinding (`depth` 3 → 0) | Frames pop sequentially back to `main` | Each `walk_stack(d)` prints its preserved `marker` (`30`, `20`, `10`, `0`) and `&marker` before returning. |

### 2.3 Pointer Aliasing & Deterministic Address Reuse
1. **Local Aliasing Inside `dump_frame`:**
   `int *p_local = &local_int;` creates an explicit stack-to-stack alias: `p_local` and `local_int` refer to the exact same 4-byte stack location (`*p_local == local_int`). Because `p_local` is local to `dump_frame` and is never returned or saved externally, the pointer and its pointee expire together when `dump_frame` returns—preventing any dangling pointer.
2. **External Aliasing to `.rodata`:**
   The parameter `const char *label` aliases static string literals in `.rodata` (`"enter"` or `"exit"`). While `label` itself is destroyed on function exit, the underlying string literals remain valid for the entire program lifetime.
3. **Sibling Frame Address Reuse (`"enter"` vs. `"exit"`):**
   Within a given `walk_stack(d)` frame, `dump_frame("enter", d)` returns and pops its stack frame before `dump_frame("exit", d)` is called. Because the stack pointer returns to the same baseline inside `walk_stack(d)`, `&local_int`, `p_local`, and `local_buf` occupy the **exact same virtual addresses** during `"enter"` and `"exit"` at the same depth.
4. **Cross-Depth Overlap:**
   When `dump_frame("enter", 0)` returns, its stack space is reclaimed; when `walk_stack(1, 3)` is subsequently called, its frame is placed in that reclaimed region (so `walk_stack(1)`'s `&marker` overlaps the address range previously used by `dump_frame("enter", 0)`).

---

## 3. Program 2: `programs/aliasing_example.c` (Mandatory)

### 3.1 Overview & Memory Region Breakdown
`aliasing_example.c` demonstrates **heap pointer aliasing** (two stack pointers referencing the same heap block) and **use-after-free** undefined behavior.

* **`main()` Stack Frame:** Holds `int *a` (8 bytes), `int *b` (8 bytes), and `int n = 5` (4 bytes). Valid from `main` entry until `return 0;`.
* **`make_numbers(int n)` Stack Frame:** Holds parameter `n = 5` and locals `i` and `arr`. Valid only during the call; returning `arr` copies the heap address by value into `main`'s `a`.
* **Heap Allocation (`0xH`, 20 bytes):** Allocated via `malloc(5 * sizeof(int))`, storing 5 integers (`{0, 11, 22, 33, 44}`) at offsets `0xH + 0`, `0xH + 4`, `0xH + 8`, `0xH + 12`, and `0xH + 16`. Its lifetime begins at `malloc()` and ends at `free(a)`.

### 3.2 Step-by-Step Execution & Memory State Trace

```text
Step 5 (After b = a):
  STACK (main)                 HEAP (20 bytes at 0xH)
  +---------------+            +-----+-----+-----+-----+-----+
  | a = 0xH ------+----------->|  0  | 11  | 22  | 33  | 44  |
  | b = 0xH ------+----------->+-----+-----+-----+-----+-----+
  | n = 5         |             +0    +4    +8    +12   +16
  +---------------+

Step 7 (After free(a)):
  STACK (main)                 HEAP (Deallocated / Returned to Allocator)
  +---------------+            +---------------------------------------+
  | a = 0xH (dangling) ----X-->| [FREED CHUNK: allocator metadata / UB]  |
  | b = 0xH (dangling) ----X-->+---------------------------------------+
  +---------------+
```

| Step | Execution Point | Stack State | Heap State (`0xH`, 20 bytes) | Ownership & Aliasing Status |
| :--- | :--- | :--- | :--- | :--- |
| **1** | `main()` enters | `main`: `a=NULL`, `b=NULL`, `n=5` | None | No heap allocations exist. |
| **2** | `make_numbers(5)` enters | `main`: `a=NULL`, `b=NULL`, `n=5`<br>`make_numbers`: `n=5`, `i=0`, `arr=NULL` | None | New frame pushed for `make_numbers`. |
| **3** | `malloc` & initialization loop | `make_numbers`: `i=5`, `arr=0xH` | `0xH`: `{0, 11, 22, 33, 44}` (live) | `arr` holds sole reference to `0xH`. |
| **4** | `make_numbers(5)` returns | `main`: `a=0xH`, `b=NULL`, `n=5`<br>(`make_numbers` frame popped) | `0xH`: `{0, 11, 22, 33, 44}` (live) | `arr` lifetime ends; `a` receives ownership of `0xH`. |
| **5** | `b = a;` executes | `main`: `a=0xH`, `b=0xH`, `n=5` | `0xH`: `{0, 11, 22, 33, 44}` (live) | **Aliased:** `&a != &b` on stack, but `a == b == 0xH`. |
| **6** | `printf` (`a[2]`, `b[2]`) | `main`: `a=0xH`, `b=0xH` | Valid read at `0xH + 8` (`22`) | Both aliases validly access the live heap block. |
| **7** | `free(a);` executes | `main`: `a=0xH`, `b=0xH` | `0xH`: **freed** (lifetime ended) | **Both `a` and `b` are now dangling pointers.** |
| **8** | `printf` (`(void *)b`) | `main`: `a=0xH`, `b=0xH` | `0xH`: freed | Prints pointer value `0xH` without dereferencing memory. |
| **9** | `printf("reading b[2]=%d", b[2])` | `main`: `a=0xH`, `b=0xH` | Invalid 4B read at `0xH + 8` | **Undefined Behavior:** Use-after-free invalid read. |
| **10** | `b[3] = 1234;` & `printf` | `main`: `a=0xH`, `b=0xH` | Invalid 4B write & read at `0xH + 12` | **Undefined Behavior:** Use-after-free invalid write, then invalid read. |
| **11** | `main()` returns `0` | `main` frame popped | Process address space reclaimed by OS | Exits normally without `SIGSEGV` despite heap corruption. |

### 3.3 Key Aliasing & Lifetime Insights
* **Deallocation Affects the Object, Not Just One Variable:** Because C passes `a` by value to `free(void *ptr)`, `free(a)` cannot modify `a` or notify `b`. Once `free(a)` finishes, **both `a` and `b` are dangling pointers** referencing an expired heap object.
* **Three Distinct Post-Free Undefined Operations:**
  1. `b[2]` inside `printf` performs a 4-byte **invalid read** at `0xH + 8`.
  2. `b[3] = 1234;` performs a 4-byte **invalid write** at `0xH + 12`.
  3. `b[3]` inside the final `printf` performs a second 4-byte **invalid read** at `0xH + 12`.
* **Why Normal Execution Does Not Crash:** `free(a)` returns the 20-byte chunk to the user-space C allocator's free list rather than unmapping the underlying virtual memory page from the process. Because the page remains mapped with read/write permissions, the hardware MMU does not raise `SIGSEGV`.

---

## 4. Program 3: `programs/heap_example.c` (Optional)

### 4.1 Overview & Two-Tier Heap Ownership
`heap_example.c` allocates **four distinct heap blocks** representing two `Person` records (`sizeof(Person) == 16` on LP64: 8-byte `char *name`, 4-byte `int age`, and 4 bytes of alignment padding):

1. **`0xH1` (`*alice`, 16 bytes):** Outer struct `{name = 0xH2, age = 30}`. Freed inside `person_free_partial(alice)`.
2. **`0xH2` (`alice->name`, 6 bytes):** Heap string `"Alice\0"` copied from `.rodata`. **Never freed (definitely leaked).**
3. **`0xH3` (`*bob`, 16 bytes):** Outer struct `{name = 0xH4, age = 41}`. Freed via `free(bob)`.
4. **`0xH4` (`bob->name`, 4 bytes):** Heap string `"Bob\0"` copied from `.rodata`. Freed via `free(bob->name)` *before* `free(bob)`.

### 4.2 Step-by-Step Execution & Leak Trace

| Step | Execution Point | Stack State | Live Heap Allocations | Ownership & Leak Status |
| :--- | :--- | :--- | :--- | :--- |
| **1** | `main()` enters | `main`: `alice=NULL`, `bob=NULL` | None | No heap memory allocated. |
| **2** | `person_new("Alice", 30)` returns | `main`: `alice=0xH1`, `bob=NULL` | `0xH1` (16B): `{name: 0xH2, age: 30}`<br>`0xH2` (6B): `"Alice\0"` | `alice` owns `0xH1`; `0xH1->name` holds the sole pointer to `0xH2`. |
| **3** | `person_new("Bob", 41)` returns | `main`: `alice=0xH1`, `bob=0xH3` | `0xH1` (16B), `0xH2` (6B)<br>`0xH3` (16B): `{name: 0xH4, age: 41}`<br>`0xH4` (4B): `"Bob\0"` | 42 total heap bytes live across 4 blocks. |
| **4** | `free(bob->name);` | `main`: `alice=0xH1`, `bob=0xH3` | `0xH1`, `0xH2`, `0xH3` (`0xH4` freed) | Child buffer `0xH4` freed first while parent `0xH3` is still valid. |
| **5** | `free(bob);` | `main`: `alice=0xH1`, `bob=0xH3` | `0xH1` (16B), `0xH2` (6B) (`0xH3` freed) | Bob's allocations completely freed; `bob` on stack is now dangling. |
| **6** | `person_free_partial(alice)` runs `free(p)` | `main`: `alice=0xH1`, `bob=0xH3`<br>(`p` aliases `alice` at `0xH1`) | **`0xH2` (6B): `"Alice\0"` — LEAKED**<br>(`0xH1` freed) | **Definite Leak:** `0xH1` (the only block storing `0xH2`) is freed without freeing `p->name`. `0xH2` becomes unreachable. |
| **7** | `main()` returns `0` | `main` frame popped | `0xH2` (6B) reclaimed by OS at exit | Process exits with 6 bytes definitely lost in 1 block. |

---

## 5. Critical Audit & Correction of AI-Generated Memory Explanations

During this analysis, initial AI-generated explanations were treated as hypotheses and audited against C language semantics, system architecture, and runtime behavior. Three specific errors/omissions were identified and corrected:

### Example 1: `aliasing_example.c` — False Assumption That Freed Heap Data Remains Preserved
* **AI Claim (Incorrect):** *"After `free(a)`, `b` is a dangling pointer, so `b[2]` will still read `22` because the memory has not been overwritten yet."*
* **Why It Is Wrong:**
  1. In ISO C, reading from freed memory is **undefined behavior**; no value is guaranteed to persist.
  2. Practically, on 64-bit Linux using glibc `ptmalloc`, freeing a small chunk (`20` bytes requested → `32`-byte allocated chunk) places it into a **tcache** bin (or fastbin). Upon `free()`, glibc immediately overwrites the first 16 bytes of the user payload (`0xH + 0` through `0xH + 15`—covering `b[0]`, `b[1]`, `b[2]`, and `b[3]`) with internal freelist pointers (`next` and `key`). Reading `b[2]` therefore reads allocator metadata bits rather than `22`, and executing `b[3] = 1234` directly corrupts the allocator's tcache `key` field.
* **Correction Applied:** Explicitly documented that `free(a)` ends object lifetime immediately, triggers glibc freelist metadata reuse over `0xH + 0..15`, and turns `b[2]` and `b[3]` into invalid heap accesses that read/corrupt allocator bookkeeping.

### Example 2: `stack_example.c` — Incomplete Explanation of Recursive Frame Addresses
* **AI Claim (Incomplete / Misleading):** *"Each call to `dump_frame` creates a new stack frame at a lower memory address than the previous calls."*
* **Why It Is Misleading:** While `walk_stack(0)` → `walk_stack(1)` → `walk_stack(2)` → `walk_stack(3)` pushes nested frames downward, `dump_frame("enter", d)` and `dump_frame("exit", d)` are **non-recursive sibling calls** from the same parent `walk_stack(d)` frame. Because `dump_frame("enter", d)` pops its frame upon return before `dump_frame("exit", d)` is called, the `"exit"` frame reuses the **exact same virtual addresses** as `"enter"` at that depth rather than moving downward.
* **Correction Applied:** Added explicit LIFO frame-pop steps between `"enter"` and `"exit"` in the trace table and documented sibling frame address reuse.

### Example 3: `heap_example.c` — Omission of Secondary Error-Path Leak
* **AI Claim (Incomplete):** *"The only leak in `heap_example.c` occurs on line 69 when `person_free_partial(alice)` fails to free `alice->name`."*
* **Why It Is Incomplete:** Inspecting lines 53–60 reveals a second latent leak path: if `person_new("Alice", 30)` succeeds (`alice != NULL`) and `person_new("Bob", 41)` fails (`bob == NULL`), the cleanup block calls `person_free_partial(alice)` before returning `1`, which likewise frees `alice` without freeing `alice->name` (leaking 6 bytes on out-of-memory failure).
* **Correction Applied:** Documented both the primary leak at line 69 and the secondary cleanup-path leak in the lifetime analysis.