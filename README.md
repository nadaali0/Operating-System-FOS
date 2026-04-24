 FOS – Operating System Project

An educational operating system developed as part of the FOS course.
The project focuses on understanding low-level OS concepts such as memory management, process handling, and system calls.

---

  Features

* 32-bit x86 protected-mode kernel using GCC and binutils
* Multistage boot process (Bootloader → Kernel)
* Physical and virtual memory management
* Paging and page fault handling
* Page replacement algorithms (FIFO, CLOCK, etc.)
* Basic user environments
* System call interface for user programs

---

 Technologies Used

* C Programming Language
* Assembly (x86)
* GCC Toolchain
* Bochs / QEMU Emulator

---

 How to Run

1. Install required tools (GCC, make, QEMU or Bochs)
2. Clone the repository:

   ```
   git clone https://github.com/nadaali0/Operating-System-FOS.git
   ```
3. Build the project:

   ```
   make
   ```
4. Run using emulator:

   ```
   make qemu
   ```

---

 Project Structure

* `boot/` → Bootloader code
* `kern/` → Kernel source files
* `user/` → User-level programs
* `lib/` → Common libraries

---

 Learning Outcomes

* Understanding how operating systems manage memory
* Implementing paging and page replacement algorithms
* Building a simple kernel from scratch
* Working with low-level system components

---

 Author

Nada Ali
Computer Science Student
