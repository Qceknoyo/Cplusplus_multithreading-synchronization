# Multithreading in C++: Synchronization & Performance

## Overview

This project demonstrates practical work with **multithreading in C++**, focusing on:

* data races and their consequences,
* thread synchronization using mutexes,
* performance comparison between synchronized and non-synchronized code,
* parallel vs single-threaded computations.

The project consists of two independent modules: a **bank billing system simulation** and **parallel matrix multiplication**.

---

## Module 1: Bank Billing System Simulation

### Description

A simplified model of a banking system where multiple threads perform withdrawal operations on shared accounts.

Each account tracks:

* initial balance,
* balance after **non-synchronized** operations,
* balance after **mutex-protected** operations.

### Key Points

* Concurrent access to shared data using `std::thread`.
* Demonstration of **race conditions** in the non-synchronized version.
* Correct data handling using `std::mutex` and `std::lock_guard`.
* Execution time measurement for both approaches.

### What This Shows

* Why synchronization is required in real-world multithreaded systems.
* How mutexes ensure data consistency.
* Trade-offs between correctness and performance.

---

## Module 2: Parallel Matrix Multiplication

### Description

Implementation of matrix multiplication with:

* multithreaded execution,
* single-threaded execution for comparison.

Rows of the result matrix are distributed across threads.

### Key Points

* Custom `Matrix` class for data encapsulation.
* Workload partitioning between threads.
* Performance benchmarking using `std::chrono`.
* Optional saving of input and output matrices to files.

### What This Shows

* Effective use of CPU cores.
* Performance scaling depending on thread count.
* Practical parallelization of compute-heavy tasks.

---

## Technologies & Skills Demonstrated

* **C++ (C++17)**
* Multithreading with `std::thread`
* Synchronization:

  * `std::mutex`
  * `std::lock_guard`
* Performance measurement (`std::chrono`)
* File I/O
* STL containers and algorithms

---

## Build & Run

```bash
g++ main.cpp -std=c++17 -O2 -o multithreading_demo
./multithreading_demo
```

---

## Why This Project

This project was created as a learning exercise but reflects real-world problems:

* concurrent access to shared resources,
* synchronization strategies,
* performance analysis.

It demonstrates a solid understanding of **core C++ multithreading concepts**, rather than relying on frameworks or abstractions.

---

## Author

**Artem Sokolov**
