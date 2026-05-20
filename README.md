# Hybrid Parallel Computing — MPI + OpenMP

A C++ program demonstrating hybrid parallel computing using **MPI** (Message Passing Interface) for inter-process communication and **OpenMP** for multi-threaded parallelism within each process. The program runs across **10 MPI processes** (ranks 0–9), each assigned a specific role, completing four independent tasks concurrently.

---

## Table of Contents

- [Requirements](#requirements)
- [How to Build and Run](#how-to-build-and-run)
- [Architecture Overview](#architecture-overview)
- [Process Roles](#process-roles)
- [Task Breakdown](#task-breakdown)
  - [Task 1 — Factorial Computation](#task-1--factorial-computation)
  - [Task 2 — String Reversal](#task-2--string-reversal)
  - [Task 3 — File Splitting (Even / Odd Lines)](#task-3--file-splitting-even--odd-lines)
  - [Task 4 — Matrix Operations](#task-4--matrix-operations)
- [Communication Protocol](#communication-protocol)
- [Key Concepts Used](#key-concepts-used)
- [Known Limitations](#known-limitations)

---

## Requirements

- A C++ compiler with MPI support (e.g. MSMPI on Windows, OpenMPI on Linux/macOS)
- OpenMP support (included in most modern compilers via `-fopenmp`)
- At least **10 MPI processes** to run correctly
- A file at the hardcoded path `C:\Users\KTS\source\repos\ParallelMPITesting\Debug\try.txt` for Task 3 (see [Known Limitations](#known-limitations))

---

## How to Build and Run

```bash
# Compile (Linux/macOS with g++ + OpenMPI)
mpic++ -fopenmp -o parallel_app main.cpp

# Run with exactly 10 processes
mpirun -np 10 ./parallel_app
```

On Windows with MSMPI and Visual Studio, set the MPI and OpenMP project properties and run with:

```
mpiexec -n 10 ParallelMPITesting.exe
```

---

## Architecture Overview

The program uses a **two-level hierarchy**:

```
Rank 0 (Master)
├── Rank 1  →  Task 1: Factorial
├── Rank 2  →  Task 2: String reversal
├── Rank 3  →  Task 3: File splitting
└── Rank 4  →  Pre-node (matrix coordinator)
               ├── Rank 5  →  Matrix addition      (A + B)
               ├── Rank 6  →  Matrix reversal       (reverse A)
               ├── Rank 7  →  Matrix subtraction    (A - B)
               ├── Rank 8  →  Matrix dot product    (A · B element-wise)
               └── Rank 9  →  Matrix transpose      (Aᵀ)
```

Rank 0 is the **master**: it collects user input, distributes work to ranks 1–4, and prints all final results. Rank 4 acts as a **sub-coordinator** (pre-node) for the matrix task, receiving one matrix from the master, building a second matrix locally, and fanning the work out to five dedicated worker ranks (5–9).

---

## Process Roles

| Rank | Role | Description |
|------|------|-------------|
| 0 | Master | User I/O, task dispatch, result collection |
| 1 | Factorial worker | Computes n! using OpenMP parallel reduction |
| 2 | String worker | Reverses a string using OpenMP parallel for |
| 3 | File worker | Splits a text file into even/odd line files using OpenMP sections |
| 4 | Pre-node | Receives matrix A from master, builds matrix B, fans out to ranks 5–9 |
| 5 | Matrix worker | Computes A + B |
| 6 | Matrix worker | Reverses all elements of A |
| 7 | Matrix worker | Computes A − B |
| 8 | Matrix worker | Computes element-wise A · B |
| 9 | Matrix worker | Computes transpose Aᵀ |

---

## Task Breakdown

### Task 1 — Factorial Computation

**Ranks involved:** 0 → 1 → 0

**What happens:**

1. Rank 0 prompts the user to enter a number `n`.
2. Rank 0 sends `n` as a single `MPI_INT` to rank 1 (tag `5`).
3. Rank 1 computes `n!` using a parallel OpenMP reduction with 5 threads.
4. Rank 1 formats the result into a message string and sends it back to rank 0 (tag `5`).
5. Rank 0 prints the result.

**OpenMP technique — parallel reduction:**

```cpp
#pragma omp parallel num_threads(5)
{
    #pragma omp for reduction(*:ans)
    for (int i = 1; i <= fac; i++)
        ans *= i;
}
```

Each thread multiplies its own chunk of the range `[1, n]`. The `reduction(*:ans)` clause creates a private copy of `ans` per thread and automatically multiplies all thread-local results together at the end — preventing race conditions.

---

### Task 2 — String Reversal

**Ranks involved:** 0 → 2 → 0

**What happens:**

1. Rank 0 reads a string from the user.
2. Rank 0 first sends the **length** of the string (tag `6`), then the **string itself** (tag `7`).
3. Rank 2 allocates a buffer of exactly the right size using `malloc(len)`, receives the string, and reverses it in parallel.
4. Rank 2 sends the result message back to rank 0 (tag `8`).
5. Rank 0 prints the reversed string.

**Why send the length first?**

`MPI_Recv` must know how many bytes to read before the message arrives. Sending the length in advance lets the receiver allocate precisely the right buffer before receiving the actual data. This is the **length-prefix protocol** used throughout the program.

**OpenMP technique — parallel swap:**

```cpp
#pragma omp parallel num_threads(5)
{
    #pragma omp for
    for (int i = 0; i < (len-1) / 2; i++) {
        char temp = p[i];
        p[i] = p[len - 2 - i];
        p[len - 2 - i] = temp;
    }
}
```

Only half the string needs to be iterated — each iteration swaps position `i` with its mirror at `len-2-i`. The `-2` accounts for the null terminator `\0`. Five threads handle different swap pairs simultaneously.

---

### Task 3 — File Splitting (Even / Odd Lines)

**Ranks involved:** 0 → 3 → 0

**What happens:**

1. Rank 0 opens `try.txt` and reads all lines into a `vector<string>`.
2. The entire file is **serialized** into a flat 1D `char` buffer (null-separated strings).
3. Rank 0 sends three values to rank 3: the number of lines (tag `8`), the total byte count (tag `9`), and the flattened buffer (tag `10`).
4. Rank 3 reconstructs the `vector<string>` from the flat buffer.
5. Rank 3 writes even-indexed lines to `even.txt` and odd-indexed lines to `odd.txt` using two parallel OpenMP sections.
6. Rank 3 sends a confirmation message back to rank 0 (tag `11`).

**Why serialize to a 1D buffer?**

MPI sends contiguous blocks of memory. A `vector<string>` cannot be sent directly because each `std::string` internally holds a pointer to heap memory. Converting to a flat buffer (with `\0` separators) gives MPI a single contiguous region to transmit.

**OpenMP technique — parallel sections:**

```cpp
#pragma omp parallel sections
{
    #pragma omp section
    { /* write lines 1, 3, 5, ... to even.txt */ }

    #pragma omp section
    { /* write lines 0, 2, 4, ... to odd.txt */ }
}
```

Unlike `#pragma omp for` (which parallelizes iterations of one loop), `sections` lets two completely different code blocks run simultaneously — one thread writes to `even.txt` while another writes to `odd.txt` at the same time.

---

### Task 4 — Matrix Operations

**Ranks involved:** 0 → 4 → {5, 6, 7, 8, 9} → 4 → 0

This is the most complex task, using a **two-level MPI fan-out**.

**Matrix definitions:**

- Matrix **A**: `A[i][j] = i + j` (50×50, built by rank 0)
- Matrix **B**: `B[i][j] = i - j` (50×50, built by rank 4)

**Communication flow:**

```
Rank 0  ──[matrix A]──►  Rank 4 (pre-node)
                              │
              ┌───────────────┼───────────────┐
              ▼               ▼               ▼ ...
           Rank 5          Rank 7          Rank 9
         (A + B)          (A - B)         (Aᵀ)
              │               │               │
              └───────────────┼───────────────┘
                              ▼
Rank 0  ◄──[results]──  Rank 4 (pre-node)
```

**Why a pre-node?**

Rank 0 already handles three tasks sequentially. Introducing rank 4 as a coordinator keeps rank 0 clean and separates concerns. Rank 4 knows about both matrices (it builds B locally) and is responsible for distributing work to the 5 matrix worker ranks.

**Matrix flattening:**

2D matrices are flattened to 1D vectors before sending over MPI:

```cpp
// Element [i][j] in a 50x50 matrix lives at index i*50+j in the flat array
mat1d[i * 50 + j] = mat[i][j];
```

**Worker operations (all use `#pragma omp parallel for`):**

| Rank | Operation | Index Formula |
|------|-----------|---------------|
| 5 | Addition | `res[i] = mat1[i] + mat2[i]` |
| 6 | Element reversal | `res[i] = mat1[size-1-i]` |
| 7 | Subtraction | `res[i] = mat1[i] - mat2[i]` |
| 8 | Element-wise product | `res[i] = mat1[i] * mat2[i]` |
| 9 | Transpose | `res[j*50 + i] = mat1[i*50 + j]` |

**Transpose index math explained:**

In row-major flat storage, `[i][j]` is at index `i*50+j`. To transpose, row and column swap: `[i][j]` in the input becomes `[j][i]` in the output, which lives at index `j*50+i`.

---

## Communication Protocol

All tasks follow the same **length-prefix protocol**:

1. Send metadata first (lengths, counts) so the receiver can allocate memory.
2. Send the actual payload second.
3. Each send/receive pair uses a **unique tag** to prevent messages from different tasks matching each other accidentally.

Summary of tags used:

| Tag | Direction | Purpose |
|-----|-----------|---------|
| 5 | 0↔1 | Factorial number and result |
| 6, 7, 8 | 0↔2 | String length, string, reversed result |
| 8, 9, 10, 11 | 0↔3 | File line count, byte count, content, confirmation |
| 121–125 | 0↔4 | Matrix operation results (back to master) |
| 131–134 | 4↔5 | Addition matrices and result |
| 141–143 | 4↔6 | Reversal matrix and result |
| 151–154 | 4↔7 | Subtraction matrices and result |
| 161–164 | 4↔8 | Dot product matrices and result |
| 171–173 | 4↔9 | Transpose matrix and result |

---

## Key Concepts Used

**MPI point-to-point communication**
`MPI_Send` and `MPI_Recv` are used exclusively (no collective operations like broadcast or scatter). Each message has an explicit source rank, destination rank, and tag — giving precise control over the communication pattern.

**OpenMP `reduction` clause**
Used in Task 1. Prevents race conditions when multiple threads accumulate into a single variable by giving each thread a private copy and merging them automatically at the end.

**OpenMP `parallel sections`**
Used in Task 3. Runs two structurally different code blocks in parallel — unlike `parallel for` which runs the same loop body across threads.

**OpenMP `parallel for`**
Used in all matrix operations. Divides loop iterations across available CPU cores, making element-wise array operations faster.

**Hybrid MPI + OpenMP model**
MPI handles coarse-grained parallelism (separate processes, potentially on different machines). OpenMP handles fine-grained parallelism (multiple cores within the same machine). Together they match how modern HPC clusters are structured.

**`snprintf` offset pattern**
Results are assembled into a single `char[20000]` buffer using a running offset pointer, allowing incremental string building without dynamic allocation:

```cpp
int offset = strlen(mess);
offset += snprintf(mess + offset, sizeof(mess) - offset, "%d ", res[i]);
```

**`fflush(stdout)`**
Called after every `printf` on rank 0 to force buffered output to appear immediately — important in MPI programs where stdout buffering can cause output from different processes to mix or delay.

---

## Known Limitations

- **Hardcoded file paths** — Task 3 uses absolute Windows paths (`C:\Users\KTS\...`). These must be updated before running on a different machine.
- **Fixed matrix size** — The matrices in Task 4 are hardcoded to 50×50. Changing the size requires modifying the source.
- **Sequential task execution** — Tasks 1, 2, 3, and 4 are dispatched by rank 0 one after another (not simultaneously), even though the worker ranks compute in parallel.
- **Buffer size limit** — Result strings are capped at `char[20000]`. For large matrices this is tight; the matrix result strings in Task 4 come close to this limit.
- **No error handling** — MPI calls do not check return codes, and file I/O does not verify that files opened successfully.
