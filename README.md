# InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine

**Author:** sai  
**Date:** 13/10/25  
**Language:** C (C99)  
**Build:** `gcc -Wall -Wextra -std=c99 -g`

---

## What This Project Is

I built this engine to index a set of plain-text files supplied on the command line and answer word-presence queries against the resulting in-memory database.
The core data structure is a 27-bucket hash table where each bucket holds a
singly-linked list of `Wlist` nodes — one per unique word. Every `Wlist` node
carries a nested `Ltable` chain that records, per file, exactly how many times
that word appears.

The result: a `search("hello")` call resolves the bucket in O(1), scans the
bucket list in O(k) where k is the number of words sharing the same first
character, then prints every filename and occurrence count from the `Ltable`
chain. No external libraries. No dynamic query language. Pure C pointer
arithmetic and heap allocation from scratch.

---

## Repository Layout

```
InvertedSearch/
├── v1/                  ← Original source code, exactly as I first wrote it
│   ├── inverted_Search.h
│   ├── main.c
│   ├── create_database.c
│   ├── save_database.c
│   ├── display_database.c
│   ├── search.c
│   ├── update_database.c
│   ├── file_validation.c
│   ├── insert_last.c
│   ├── Makefile
│   ├── file1.txt
│   ├── file2.txt
│   └── file3.txt
│
├── v2/                  ← Audited, fully corrected version
│   ├── inverted_index.h          (renamed + fully corrected)
│   ├── inverted_index.c          (new file — hash_function implemented)
│   ├── main.c
│   ├── create_database.c
│   ├── save_database.c
│   ├── display_database.c
│   ├── search.c
│   ├── update_database.c
│   ├── file_validation.c
│   ├── insert_last.c
│   ├── Makefile
│   ├── .gitignore
│   ├── file1.txt
│   ├── file2.txt
│   ├── file3.txt
│   ├── Project_File_Guide.pdf
│   └── Viva_Interview_Prep.pdf
│
└── README.md            ← This file
```

---

## Building

### v2 (recommended)

```bash
cd v2
make
./inverted_search file1.txt file2.txt file3.txt
```

### v1 (original)

```bash
cd v1
make
./output.exe file1.txt file2.txt file3.txt
```

---

## Usage

```
./inverted_search file1.txt file2.txt [file3.txt ...]

Select your choice among following options:
1. Create DATABASE
2. Display Database
3. Update DATABASE
4. Search
5. Save Database
Enter your choice:
```

- **Option 1** must be run first. It tokenises every file and populates the
  hash table.
- **Option 4** prompts for a word and prints which files contain it and how
  many times.
- **Option 3** adds a new file to a live, already-built index without
  re-scanning existing files.
- **Option 5** serialises the full index to a text file on disk.

---

## Data Structure

```
head[7]  ← bucket for words starting with 'h'
  │
  ▼
Wlist: word="hello"  file_count=2  link ──►  Wlist: word="how" ...
  │ Tlink
  ▼
Ltable: file="file1.txt"  word_count=2  table_link ──►
  ▼
Ltable: file="file2.txt"  word_count=1  table_link = NULL
```

- **27 buckets:** 0–25 for 'a'–'z', bucket 26 for non-alphabetic first chars.
- Each `Wlist` node owns its `Ltable` chain. No shared ownership, no cycles.
- All heap memory is allocated with `malloc` and guarded for `NULL` return in v2.

---

## v1 → v2: What Went Wrong and How I Fixed It

This section documents every bug found in v1, the exact conditions that
triggered each one, and the precise fix applied in v2. Nothing is paraphrased
as a vague "improvement" — these were real crashes, real undefined behaviour,
and real data-corruption scenarios.

---

### BUG 1 — CRITICAL: NULL pointer dereference in `isFileEmpty` (permission errors)

**File:** `file_validation.c`

**What went wrong:**

```c
/* v1 */
FILE *fptr = fopen(filename, "r");
if (fptr == NULL)
{
    if (errno == ENOENT)
        return FILE_NOTAVAILABLE;
    /* ← NO ELSE. Falls through here on EACCES, EMFILE, ENOMEM ... */
}
fseek(fptr, 0, SEEK_END);   /* ← fptr is NULL here. Instant segfault. */
```

If `fopen` failed for any reason other than "file not found" — a
permission-denied `EACCES`, a process file-descriptor limit `EMFILE`, or an
out-of-memory `ENOMEM` — the function skipped the `ENOENT` branch, fell
through the closing brace of the `if`, and reached `fseek(NULL, 0, SEEK_END)`.
Dereferencing `NULL` through the stdio machinery is undefined behaviour; on
Linux it reliably segfaults.

**How I fixed it in v2:**

```c
/* v2 */
if (fptr == NULL)
    return FILE_NOTAVAILABLE;   /* covers ALL fopen failure reasons */
```

Any `fopen` failure now returns `FILE_NOTAVAILABLE` immediately. The specific
`errno` value does not matter — if the file cannot be opened for reading, it
cannot be indexed.

---

### BUG 2 — CRITICAL: FILE handle leak in `isFileEmpty` (file-empty path)

**File:** `file_validation.c`

**What went wrong:**

```c
/* v1 */
FILE *fptr = fopen(filename, "r");
/* ... null check ... */
fseek(fptr, 0, SEEK_END);
if (ftell(fptr) == 0)
    return FILE_EMPTY;   /* ← fptr never closed. One fd leaked here. */
fclose(fptr);
return SUCCESS;
```

Every call to `isFileEmpty` on an empty file leaked one file descriptor.
`file_validation_n_file_list` calls `isFileEmpty` for every command-line
argument. On a system with the default `RLIMIT_NOFILE` of 1024, indexing
enough files in a session exhausts the descriptor table. After that, every
subsequent `fopen` returns `NULL` — which, before fixing Bug 1, also crashed.

**How I fixed it in v2:**

```c
/* v2 */
fseek(fptr, 0, SEEK_END);
long size = ftell(fptr);
fclose(fptr);             /* close before branching — always */
if (size == 0)
    return FILE_EMPTY;
return SUCCESS;
```

`fclose` is called immediately after `ftell`, before any branching. Every
code path that reaches `fclose` once. No handles leak.

---

### BUG 3 — CRITICAL: `FILE**` / `FILE*` type mismatch in `write_databasefile`

**File:** `save_database.c` / `inverted_Search.h`

**What went wrong:**

```c
/* v1 — header declaration */
void write_databasefile(Wlist *head, FILE **databasefile);

/* v1 — call site in save_database() */
FILE *fptr = fopen(file_name, "w");
write_databasefile(head[i], fptr);   /* passing FILE*, function expects FILE** */

/* v1 — body */
fprintf(databasefile, "[%d]\n...", index, ...);  /* using FILE** as FILE* → UB */
```

The header declared `FILE **databasefile` but every call site passed a plain
`FILE *`. Inside the body, `fprintf(databasefile, ...)` used the double-pointer
value directly as if it were a `FILE *` — passing the address of the local
`fptr` variable on the caller's stack to `fprintf` as the stream handle.
`fprintf` immediately reads internal fields from that address. The stack bytes
at that location happened to contain the heap address of the actual `FILE`
struct, so it appeared to work, but it was pure coincidence tied to one
specific compiler, one optimisation level, and one stack layout. Change any of
those and it crashes or silently corrupts output.

**How I fixed it in v2:**

```c
/* v2 — header */
void write_databasefile(Wlist *head, FILE *databasefile);

/* v2 — body */
fprintf(databasefile, "[%d]\n...", index, ...);  /* correct: FILE* used as FILE* */
```

Removed the extra indirection level. The parameter is `FILE *` to match every
call site. `fprintf` now receives a valid `FILE *` unconditionally.

---

### BUG 4 — CRITICAL: `update_link_table` signature mismatch

**File:** `insert_last.c` / `inverted_Search.h`

**What went wrong:**

```c
/* v1 — header */
int update_link_table(Wlist *head[]);

/* v1 — call site */
Wlist *new;   /* local variable */
update_link_table(&new);   /* &new is Wlist** */

/* v1 — body */
(*head)->Tlink = new_node;   /* dereferences head as Wlist** */
```

`Wlist *head[]` as a function parameter decays to `Wlist **head` at the ABI
level, so the machine code was accidentally correct on the specific compiler
and architecture used during development. However, the mismatch between the
written type (`Wlist *[]`) and the actual usage (`Wlist **`) triggered
`-Warray-parameter` warnings under `-Wextra`, and under certain strict-aliasing
optimisation passes it could produce miscompilation — the compiler is allowed to
assume that a `Wlist *[]` parameter and a `Wlist **` argument alias differently.

**How I fixed it in v2:**

```c
/* v2 — header and implementation */
int update_link_table(Wlist **head, const char *filename);
```

The parameter is explicitly `Wlist **head`. The intent is unambiguous, the
warning is gone, and the behaviour is defined at every optimisation level.

---

### BUG 5 — HIGH: `fopen` return not checked in `read_datafile`

**File:** `create_database.c`

**What went wrong:**

```c
/* v1 */
FILE *fptr = fopen(filename, "r");
/* ← no null check */
while (fscanf(fptr, "%s", word) != EOF)   /* ← NULL fptr → segfault */
```

Between the time a file passes `isFileEmpty` and the time `read_datafile`
opens it, the file could be deleted, renamed, or have its permissions changed.
`fopen` returns `NULL` in that case. The `fscanf` call immediately dereferences
it and crashes.

**How I fixed it in v2:**

```c
/* v2 */
FILE *fptr = fopen(filename, "r");
if (fptr == NULL)
{
    printf("Error: could not open '%s': %s\n", filename, strerror(errno));
    return;
}
```

---

### BUG 6 — HIGH: `fclose` missing in `read_datafile`

**File:** `create_database.c`

**What went wrong:**

```c
/* v1 */
void read_datafile(Flist *file, Wlist *head[], char *filename)
{
    FILE *fptr = fopen(filename, "r");
    while (fscanf(fptr, "%s", word) != EOF) { ... }
    /* ← no fclose. One fd leaked per file processed. */
}
```

`create_database` calls `read_datafile` once per file in the `Flist`. Every
call leaked one file descriptor. Combined with Bug 2, the process could exhaust
`RLIMIT_NOFILE` well before finishing a large document set.

**How I fixed it in v2:**

```c
/* v2 */
while (fscanf(fptr, "%63s", word) != EOF) { ... }
fclose(fptr);   /* always reached; guard above ensures fptr is non-NULL here */
```

---

### BUG 7 — HIGH: No width limits on `scanf` / `fscanf` — stack buffer overflows

**Files:** `main.c`, `create_database.c`, `save_database.c`, `update_database.c`

**What went wrong:**

```c
/* v1 — examples */
fscanf(fptr, "%s", word);         /* word is char[15] — overflow on "internationalization" */
scanf("%s", file_name);            /* file_name is char[15] — overflow on any real path */
```

`%s` with no width specifier reads until the next whitespace character and
writes into the buffer with no length check. The word `"internationalization"`
is 20 characters — it writes 21 bytes (including the null terminator) into a
15-byte buffer, corrupting 6 bytes of the stack frame. On a typical x86-64
calling convention, those bytes overlap the saved frame pointer or return
address. An attacker who controls the file contents — which is every user of
this program, since it reads files they supply — can redirect execution.

**How I fixed it in v2:**

Every buffer was raised to 64 bytes (`FNAME_SIZE = 64`, `WORD_SIZE = 64`) and
every format string was width-limited:

```c
fscanf(fptr,  "%63s", word);      /* 63 = WORD_SIZE - 1  */
scanf(        "%63s", file_name); /* 63 = FNAME_SIZE - 1 */
```

The width specifier tells the conversion to read at most 63 characters, leaving
one byte for the null terminator. The buffer is safe regardless of input length.

---

### BUG 8 — HIGH: Variable declaration in naked `case` block (C99 violation)

**File:** `main.c`

**What went wrong:**

```c
/* v1 */
case 4:
    char word[WORD_SIZE];           /* ← declaration in case, no braces */
    printf("Enter the word: ");
    scanf("%s", word);
```

In C99, a declaration is not a statement. A `case` label must be followed by a
statement, not a declaration, unless the declaration is wrapped in a compound
block `{}`. Several compilers accept this as an extension; strict C99 compilers
(`-std=c99 -pedantic`) reject it.

**How I fixed it in v2:**

```c
/* v2 */
case 4:
{
    char word[WORD_SIZE];
    printf("Enter the word to search for: ");
    scanf("%63s", word);
    ...
}
break;
```

The compound block gives `word` a proper scope and makes the translation unit
valid C99.

---

### BUG 9 — MEDIUM: Global `char *fname` shared mutable state

**Files:** `create_database.c`, `insert_last.c`

**What went wrong:**

```c
/* v1 — create_database.c */
char *fname;   /* file-scope global */

void read_datafile(..., char *filename)
{
    fname = filename;   /* set global before calling insert_at_last */
    while (fscanf(...))
    {
        insert_at_last(&head[index], word);   /* insert_last.c reads fname */
    }
}

/* v1 — insert_last.c */
extern char *fname;
int update_link_table(Wlist *head[])
{
    strcpy(new->file_name, fname);   /* reads the global */
}
```

`fname` is a hidden communication channel between two translation units. If the
call order ever changes — a future refactor, a second `read_datafile` call
before the first finishes, anything — the `Ltable` node records the wrong
filename and the index is silently corrupt. There is no compiler warning, no
type error, nothing to indicate the coupling exists.

**How I fixed it in v2:**

Deleted the global. Added `const char *filename` as an explicit parameter to
both `insert_at_last` and `update_link_table`. The compiler now enforces the
contract — forgetting to pass the filename is a compile error.

```c
/* v2 */
int insert_at_last(Wlist **head, data_t *data, const char *filename);
int update_link_table(Wlist **head, const char *filename);
```

---

### BUG 10 — MEDIUM: `hash_function` declared but never implemented

**File:** `inverted_Search.h` (v1 header)

**What went wrong:**

```c
/* v1 — header */
int hash_function(const char *word);   /* declared, never defined anywhere */
```

Any translation unit that called `hash_function()` would compile cleanly but
fail at link time with "undefined reference to `hash_function`". None of the v1
source files called it directly (they each inlined the `tolower(word[0]) % 97`
arithmetic instead), but the dangling declaration in the header was a landmine
for anyone adding a new module.

**How I fixed it in v2:**

Implemented `hash_function()` in the new `inverted_index.c` and replaced every
inline copy of the index arithmetic across all modules with a call to it. The
logic is now in one place — if the hash strategy ever changes, one function
changes, not six scattered duplicates.

---

### BUG 11 — MEDIUM: Case-sensitive search mismatch

**File:** `search.c`

**What went wrong:**

Tokens were stored exactly as `fscanf` returned them from the file — mixed
case. The search used `strcmp`, which is case-sensitive. Searching for `"hello"`
failed to match `"Hello"` even though both hash to the same bucket (index 7).
The word was in the database; the user just could not find it without knowing
the exact casing from the source file.

**How I fixed it in v2:**

```c
/* v2 — static helper in search.c */
static void str_tolower_copy(char *dst, const char *src, size_t n);

/* comparison uses lowercase copies of both strings */
char search_lower[WORD_SIZE];
char stored_lower[WORD_SIZE];
str_tolower_copy(search_lower, word,       WORD_SIZE);
str_tolower_copy(stored_lower, head->word, WORD_SIZE);
if (strcmp(stored_lower, search_lower) == 0) { ... }
```

The stored data is never modified — `display_database` and `save_database`
still show the original casing from the file. Only the comparison is
case-insensitive.

---

### BUG 12 — LOW: Missing `printf` argument for `%s` format specifier

**File:** `file_validation.c`

**What went wrong:**

```c
/* v1 */
printf("This file name: %s is repeated, Hence we are not adding to the list\n");
/*                       ^^ format specifier present, no argument supplied */
```

`printf` with a `%s` conversion but no matching argument reads whatever happens
to be on the stack at the position where the argument should be and interprets
it as a `char *`. This is undefined behaviour — the output is garbage, and on
some architectures it causes a segmentation fault if the stack value is not a
valid pointer.

**How I fixed it in v2:**

```c
/* v2 */
printf("File name %s is repeated; not adding it again.\n", argv[i]);
```

---

### BUG 13 — LOW: `tolower()` called on signed `char` — undefined behaviour

**Files:** `main.c`, `create_database.c`, `display_database.c`, `save_database.c`

**What went wrong:**

```c
/* v1 */
int index = tolower(word[0]) % 97;
```

The C standard (ISO C99 §7.4 ¶1) specifies that `tolower()` takes an `int`
whose value must be `EOF` (-1) or in the range `[0, UCHAR_MAX]`. On platforms
where `char` is signed (the default on ARM and common on x86 with GCC), a
character with a byte value above 127 — such as an accented letter in a
Latin-1–encoded document — is stored as a negative `int`. Passing a negative
value that is not `EOF` to `tolower()` is undefined behaviour.

**How I fixed it in v2:**

```c
/* v2 */
int index = tolower((unsigned char)word[0]) - 'a';
```

The `(unsigned char)` cast converts any byte value to the range `[0, 255]`
before `tolower()` sees it. Every call to `tolower()` across all files uses
this cast in v2.

---

### BUG 14 — LOW: Pre-loop duplicate check was dead code; leaked pre-allocated node

**File:** `file_validation.c`

**What went wrong:**

```c
/* v1 */
Flist *new = malloc(sizeof(Flist));   /* allocated before duplicate check */
/* ... */
if (temp->link == NULL)
{
    if (strcmp(temp->file_name, name) == 0)
        return REPEATATION;   /* ← new is never freed. Memory leak. */
}
while (temp != NULL)
{
    if (strcmp(temp->file_name, name) == 0)
        return REPEATATION;   /* ← new is never freed here either. */
    ...
}
```

Two problems: the pre-loop single-node check was entirely redundant — the
`while` loop immediately below handled the single-node case correctly. And in
both `REPEATATION` return paths, the freshly allocated `new` node was leaked
because `free` was never called before returning.

**How I fixed it in v2:**

Removed the redundant pre-loop block entirely. Added `free(new_node)` before
every early return:

```c
/* v2 */
while (temp != NULL)
{
    if (strcmp(temp->file_name, name) == 0)
    {
        free(new_node);      /* no leak */
        return REPEATATION;
    }
    temp_prev = temp;
    temp      = temp->link;
}
temp_prev->link = new_node;
return SUCCESS;
```

---

## Summary Table

| # | Severity | File | Root Cause | Impact |
|---|----------|------|------------|--------|
| 1 | CRITICAL | `file_validation.c` | `fopen` non-ENOENT errors fell through to `fseek(NULL)` | Segfault on permission-denied or resource-limit errors |
| 2 | CRITICAL | `file_validation.c` | `fclose` missing on `FILE_EMPTY` path | File descriptor exhaustion → cascading failures |
| 3 | CRITICAL | `save_database.c` | `FILE**` param used as `FILE*` in `fprintf` | Undefined behaviour; wrong output or crash |
| 4 | CRITICAL | `insert_last.c` | `Wlist *head[]` vs `Wlist **` at call site | Potential miscompilation under strict aliasing |
| 5 | HIGH | `create_database.c` | `fopen` return not checked before `fscanf` | Segfault if file removed between validation and indexing |
| 6 | HIGH | `create_database.c` | `fclose` missing after read loop | One fd leaked per file indexed |
| 7 | HIGH | Multiple | `scanf`/`fscanf` with no width limit | Stack buffer overflow on any token ≥ buffer size |
| 8 | HIGH | `main.c` | Declaration in naked `case` block | Invalid C99; rejected by strict compilers |
| 9 | MEDIUM | Two files | Global `char *fname` coupling | Silent wrong-filename indexing on any call-order change |
| 10 | MEDIUM | `inverted_Search.h` | `hash_function` declared, never defined | Linker error if called; duplicated inline logic everywhere |
| 11 | MEDIUM | `search.c` | `strcmp` on mixed-case tokens | Search misses existing words with different capitalisation |
| 12 | LOW | `file_validation.c` | `printf` `%s` with no argument | Undefined behaviour; garbage output or segfault |
| 13 | LOW | Multiple | `tolower()` on signed `char` | Undefined behaviour on Latin-1 or high-byte input |
| 14 | LOW | `file_validation.c` | Pre-loop dead code + missing `free` before return | Memory leak on every duplicate-file detection |

---

## License

MIT — see `v2/.gitignore` for repository hygiene configuration.
