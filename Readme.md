
# Mini Version Control System - MyGit

> A simplified version control system built in C++ that mimics the basic functionality of Git.

**⚠️ Important:**  MakeFile is not created, as I was lastly arranging the files in MakeFile, but it was throwing unusual errors and 
                    I had no time left to organise it as MakeFile and I sincerely apologise for that.
---

## Implemented Functionalities

### 1. Initialize Repository
Creates a new repository with the following subdirectories and files:
- **`logs/`** 
- **`objects/`**
- **`refs/`**
- **`HEAD`**

---

### 2. Hash-Object
Calculates the SHA-1 hash of a specified file. It also compresses and stores the file as a blob object if the `-w` option is provided.
- **Usage**: 
  - Without `-w`: Displays only the SHA-1 hash of the file.
  - With `-w`: Computes and stores the SHA-1 hash as a blob object in the repository.
  
---

### 3. Cat-File
Decompresses and displays the content of a file based on its SHA-1 hash.
- **Flags**:
  - `-p`: Displays the file content.
  - `-s`: Prints the file size.
  - `-t`: Shows the object type (blob, tree).

---

### 4. Write-Tree
Generates a snapshot of the current directory structure:
- Creates a tree structure containing all directories and files under the root.
- Returns the SHA-1 hash of the generated tree.

---

### 5. Ls-Tree
Displays the structure of a tree object based on its SHA-1 hash (from `write-tree`).
- **Flags**:
  - `--name-only`: Lists only the names of files and directories in the root directory.

---

### 6. Add Files
Adds specified files (or all files) to the index file for staging.
- **Usage**: 
  - `.` adds all files in the root directory.
  - Specific file names (e.g., `main.cpp utils.cpp`) add only those files.
- **Edge Cases**: The command handles various cases for adding files robustly.

---

### 7. Commit
Creates a commit object representing the current structure of files in the index file.
- Takes a snapshot of the file structure, forming a commit tree and storing it.
- Returns the commit tree's SHA-1 hash.

---

### 8. Log
Displays the commit history in descending order (from the latest to the oldest), showing metadata for each commit.

---
### 9. Checkout
Checks out to the specific commit and recreates the directory structure as that time of the commit.

## Getting Started

### Compile the Project
```bash
g++ main.cpp -o mygit -lssl -lcrypto -lz
```

### Run the Commands

| Command                  | Description                                                                            |
|--------------------------|----------------------------------------------------------------------------------------|
| **Initialize**           | `./mygit init`                                                                         |
| **Hash-Object**          | `./mygit hash-object [-w] <filename>`                                                  |
| **Cat-File**             | `./mygit cat-file <flag> <file_sha>`                                                   |
| **Write-Tree**           | `./mygit write-tree`                                                                   |
| **Ls-Tree**              | `./mygit ls-tree [--name-only] <tree_sha>`                                             |
| **Add Files**            | `./mygit add .` or `./mygit add <file1> <file2>`                                       |
| **Commit**               | `./mygit commit -m "Commit message"` or `./mygit commit`                               |
| **Log**                  | `./mygit log`                                                                          |

---
