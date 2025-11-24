## **Solution #1 — No-Starve Readers–Writers**  
This solution ensures that neither readers nor writers starve by using a turnstile semaphore so that all threads enter in arrival order. Readers can read concurrently while writers still get fair access.

![Problem 1 Output](problem1.png)

---

## **Solution #2 — Writer-Priority Readers–Writers**  
This solution gives priority to writers by blocking new readers whenever any writer is waiting. Writers enter 1 at a time and readers enter concurrently only when no writers need access.

![Problem 2 Output](problem2.png)

---

## **Solution #3 — Dining Philosophers #1**  
Deadlock is prevented by allowing only 4 philosophers to sit by using a semaphore initialized to N−1. This ensures no circular wait can occur, and forks are taken safely using fork semaphores.

![Problem 3 Output Part 1](problem3_1.png)
![Problem 3 Output Part 2](problem3_2.png)

---

## **Solution #4 — Dining Philosophers #2**  
Deadlock is prevented by breaking symmetry. The even philosophers will pick up the left fork first and odd philosophers pick up the right fork first. This avoids circular wait without needing a footman.

![Problem 4 Output Part 1](problem4_1.png)
![Problem 4 Output Part 2](problem4_2.png)