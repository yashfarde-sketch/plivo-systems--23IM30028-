1. The sender forwards each harness frame immediately and also emits one XOR parity packet for every pair of consecutive frames.
2. The receiver forwards any arriving data frame right away, because the player only cares about first arrival before the deadline.
3. When a parity packet and one frame from the pair are present, the receiver reconstructs the missing frame and forwards it if it has not already been emitted.
4. No feedback path is used; retransmission would cost too much time and too much bandwidth under the relay budget.
5. This keeps bandwidth at about 1.54x, comfortably below the 2.0x cap.
6. The best grading delay found here is `100 ms`.
7. It validated on profile A with a `0.10%` miss rate and on profile B with a `0.60%` miss rate.
8. The 90 ms run on profile B failed at `1.10%` misses, so the delay floor is between 90 and 100 ms for the supplied profiles.