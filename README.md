## 🧾 Wipro Project – Simple File Explorer (C++ | Linux/WSL)

### 📘 Project Overview
This project is a **console-based File Explorer** built in **C++**.  
It interacts directly with the Linux filesystem using the `<filesystem>` library and basic system calls, providing file management operations through a command-line interface.

The project was developed as part of the **Wipro Capstone Assignment** under *LinuxOS & LSP (Linux System Programming)*.

---

### 🎯 Objective
To design and implement a **simple file management system** that allows users to perform directory and file operations through a terminal interface — similar to basic Linux commands like `ls`, `cd`, `cp`, `rm`, etc.

---

### ⚙️ Tools & Technologies Used
- **Language:** C++17  
- **Environment:** Ubuntu (via Windows Subsystem for Linux - WSL)  
- **Compiler:** GNU G++  
- **Version Control:** Git & GitHub  

---

### 🚀 Features Implemented
✅ List files and directories (`ls`)  
✅ Navigate directories (`cd`, `pwd`)  
✅ Create and remove files/directories (`mkdir`, `rmdir`, `touch`, `rm`)  
✅ Copy and move files/folders (`cp`, `mv`)  
✅ Search for files using regex patterns (`find`)  
✅ Change file permissions (`chmod`)  
✅ Display help and exit options (`help`, `exit`)  

---

### 🧠 Sample Commands
```bash
help
mkdir demo
cd demo
touch hello.txt
ls
cd ..
cp -r demo demo_copy
find ".*\\.txt$"
chmod 755 demo_copy/hello.txt
rm -r demo
exit
