# CVFS: a Linux-style virtual file system in C

[![CI](https://github.com/Ruturaj54/Customized-Virtual-File-System/actions/workflows/ci.yml/badge.svg)](https://github.com/Ruturaj54/Customized-Virtual-File-System/actions/workflows/ci.yml)

An in-memory file system that models how a Unix kernel tracks files: a superblock, a list of inodes (the DILB), a file table entry per open file and a per-process user file descriptor table (UFDT). An interactive shell drives it through system-call-style functions: `create`, `open`, `read`, `write`, `lseek`, `close`, `stat`, `fstat`, `truncate` and `rm`.

## Run it

```bash
make            # builds ./cvfs
./cvfs
make test       # 17 integration tests that drive the shell
make test-asan  # the same tests under AddressSanitizer and UBSan
```

Needs a C++17 compiler. Built and tested on Ubuntu with g++ 13; the tests also use GNU `timeout`.

## A session

```text
Marvellous VFS : >create notes.txt 3
File is successfully created with the descriptor : 0

Marvellous VFS : >write notes.txt
Enter the data :
Hello from CVFS
15 byte(s) written

Marvellous VFS : >lseek notes.txt 6 0
Offset changed successfully

Marvellous VFS : >read notes.txt 4
from

Marvellous VFS : >ls

File Name	Inode numbers	File size	Link count
--------------------------------------------------------------
notes.txt		1		15		1
--------------------------------------------------------------
```

## How the pieces fit

```mermaid
flowchart LR
    shell["Shell<br/>parses one command"] --> calls["create, open, read, write,<br/>lseek, close, rm"]
    calls --> ufdt["UFDT<br/>50 descriptor slots"]
    ufdt --> ft["File table entry<br/>mode, read offset, write offset"]
    ft --> inode["Inode<br/>name, size, permission,<br/>link and reference counts, data"]
    inode --> dilb["DILB<br/>linked list of 5 inodes"]
    sb["Superblock<br/>total and free inodes"] -.-> dilb
```

A file descriptor is an index into the UFDT. Each slot points to a file table entry that holds the open mode and the offsets, and that entry points to the file's inode. Two `open` calls on the same file get two descriptors with independent offsets that share one inode, which is why the inode keeps a reference count.

## Commands

| Command | Usage | What it does |
| --- | --- | --- |
| create | `create <name> <permission>` | Creates a file and opens it. Permission: 1 read, 2 write, 3 read and write |
| open | `open <name> <mode>` | Opens an existing file; the mode must be allowed by the file's permission |
| write | `write <name>`, then the data | Writes at the write offset; data past the 100-byte limit is dropped with a warning |
| read | `read <name> <bytes>` | Reads up to that many bytes from the read offset |
| lseek | `lseek <name> <offset> <whence>` | Moves the offset; whence is 0 start, 1 current, 2 end |
| close / closeall | `close <name>` | Closes a descriptor and frees its slot |
| stat / fstat | `stat <name>`, `fstat <fd>` | Shows the inode's details |
| truncate | `truncate <name>` | Empties the file and rewinds its open descriptors |
| rm | `rm <name>` | Closes the file's descriptors and frees its inode |
| ls, man, help, clear, exit | | Lists files, shows a command's manual, lists commands, clears the screen, quits |

## Design notes

- **Small limits on purpose:** 5 inodes, 100-byte files and 50 descriptors, so running out of each is easy to test.
- **Permissions are a bitmask.** `open` refuses a mode the file's permission does not grant, so a write-only file cannot be opened for reading.
- **Separate read and write offsets** per open file, a simplification of the single offset a real open file description keeps.
- **Everything is in memory.** `exit`, or the end of input, frees every buffer and inode.

## Changes in December 2026

The original version compiled only on Windows and had memory-safety bugs that AddressSanitizer exposes. This revision:

- builds on Linux: removed the Windows-only `io.h` and `system("cls")`, and replaced `fflush(stdin)` with line-based input;
- fixes heap overflows: the read buffer was sized with `sizeof(int)` (5 bytes), `truncate` cleared 1024 bytes of a 100-byte buffer, writes could run past the end of a file, and long names overflowed the 50-byte name field;
- fixes logic bugs: descriptor lookup looped forever on an empty slot, `closeall` closed only one file, deleted files were still found by name, `write` counted the file size three times, `read` reported more bytes than it copied, and `lseek` returned no value;
- adds a Makefile, 17 integration tests and CI that runs them with and without sanitizers.

Started as a course project in Linux system programming.
