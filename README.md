# FreeRTOS Priority Inversion Lab For ARM Cortex-M3 mps2-an385 QEMU 
*Note: this description assumes you already know what priority inversion is*

The lowest priority task enters the critical section and performs 50ms of work. The medium priority task becomes CPU-bound for 500ms, and because it has a higher priority than the other task, the lower priority task gets preempted by it and can't finish what it is doing in the critical section.

# Requirements
+ arm-none-eabi-gcc
+ arm-none-eabi-binutils
+ arm-none-eabi-newlib
+ qemu-base
+ qemu-system-arm
+ make

```bash
sudo pacman -Sy --noconfirm make arm-none-eabi-gcc arm-none-eabi-binutils arm-none-eabi-newlib qemu-system-arm qemu-base
```

## Optional
+ arm-none-eabi-gdb (recommended)
+ clang
+ bear

clang and bear are used for LSP functionality in my Neovim environment. 

to generate a compile_commands.json

```bash
bear -- make clean all
```

If you don't need this, go ahead and remove the `.clangd` file.

# Compilation

```bash
make clean && make -j $(nproc)
```

to compile with priority inversion simulation:

```bash
make clean && make -j $(nproc) PRIORITY_INHERITANCE=0
```

Setting `PRIORITY_INHERITANCE` to 1 would have the program use the FreeRTOS mutex for priority inheritance. Setting it to 0 would use a binary semaphore, which has no priority inheritance.

# running the binary

```bash
qemu-system-arm -machine mps2-an385 -cpu cortex-m3 -kernel build/priority_inversion_lab.elf -monitor none -nographic -serial stdio
```

with debugger:

```bash
qemu-system-arm -machine mps2-an385 -cpu cortex-m3 -kernel build/priority_inversion_lab.elf -monitor none -nographic -serial stdio -s -S
```

then in another terminal:

```bash
arm-none-eabi-gdb build/priority_inversion_lab.elf -ex 'target remote :1234'
```

# Runtime Output

## Priority Inheritance Enabled
```
Lab mode: mutex with priority inheritance
The low priority task is trying to take the mutex and enter the critical section...
The low priority task now holds the mutex. Took 0 ms to get it
The high priority task is trying to grab the mutex and enter the critical section
The low priority task is now releasing the lock
The high priority process waited 40 ms for the lock
The high priority task is now releasing the lock
uh oh we got the CPU hog here at medium priority on some nonsense!
Finally the CPU hog is done...for now
The high priority task is trying to grab the mutex and enter the critical section
The high priority process waited 0 ms for the lock
The high priority task is now releasing the lock
uh oh we got the CPU hog here at medium priority on some nonsense!
Finally the CPU hog is done...for now
The low priority task is trying to take the mutex and enter the critical section...
The low priority task now holds the mutex. Took 0 ms to get it
The high priority task is trying to grab the mutex and enter the critical section
The low priority task is now releasing the lock
The high priority process waited 0 ms for the lock
The high priority task is now releasing the lock
```

Here we see a priority inversion on the first cycle and then it is absent for the following cycles.

## Priority Inheritance Disabled
```
Lab mode: binary semaphore, no priority inheritance
The low priority task is trying to take the mutex and enter the critical section...
The low priority task now holds the mutex. Took 0 ms to get it
The high priority task is trying to grab the mutex and enter the critical section
uh oh we got the CPU hog here at medium priority on some nonsense!
Finally the CPU hog is done...for now
The low priority task is now releasing the lock
The high priority process waited 550 ms for the lock
The high priority task is now releasing the lock
The low priority task is trying to take the mutex and enter the critical section...
The low priority task now holds the mutex. Took 0 ms to get it
The high priority task is trying to grab the mutex and enter the critical section
uh oh we got the CPU hog here at medium priority on some nonsense!
Finally the CPU hog is done...for now
The low priority task is now releasing the lock
The high priority process waited 550 ms for the lock
The high priority task is now releasing the lock
The low priority task is trying to take the mutex and enter the critical section...
The low priority task now holds the mutex. Took 0 ms to get it
The high priority task is trying to grab the mutex and enter the critical section
```

Here the high priority process waits the time the medium priority task is CPU bound for plus the time the low priority task is in the critical section. 
