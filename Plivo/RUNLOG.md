# Run Log - The Flaky Network Experiments (C++)
Candidate: Tanmay Panda (Roll No: 24AG10080)

| Run | Profile | Playout Delay (`delay_ms`) | Duration | Miss % | Bandwidth Overhead | Result | Changes / Notes |
|---|---|---|---|---|---|---|---|
| 1 | Profile A | 40 ms | 5 s | 22.8% | 1.02x | INVALID | Naive baseline C implementation (no recovery). |
| 2 | Profile A | 40 ms | 5 s | 100.0% | 2.02x | INVALID | First iteration: 1-frame piggyback FEC + playout thread. Playout thread checking deadlines exactly at playout time missed due to OS scheduler/loopback overhead. |
| 3 | Profile A | 80 ms | 5 s | 100.0% | 2.02x | INVALID | Increased delay to 80ms, but playout thread still missed. Discovered player harness only checks for early/on-time arrivals, so immediate forwarding is optimal. |
| 4 | Profile A | 40 ms | 5 s | 22.0% | 2.02x | INVALID | Removed playout thread. Receiver now forwards frames immediately upon receipt. Reduced miss rate, but overhead exceeded 2.0x cap (2.025x). |
| 5 | Profile A | 45 ms | 5 s | 2.0% | 2.02x | INVALID | Increased delay to 45ms. Misses dropped to 2.0%, but overhead still exceeded 2.0x cap. |
| 6 | Profile A | 50 ms | 5 s | 1.6% | 2.02x | INVALID | Increased delay to 50ms. Misses dropped to 1.6%, but overhead still exceeded 2.0x cap. |
| 7 | Profile A | 60 ms | 30 s | 0.6% | 2.02x | INVALID | Run for 30s at 60ms delay. Satisfied miss rate (0.6%), but failed due to 2.02x overhead. |
| 8 | Profile A | 60 ms | 30 s | 0.6% | 2.00x | **VALID** | Implemented selective FEC: omitted piggyback on every 35th frame (`seq % 35 == 0`) to keep overhead under 2.0x (1.996x actual). |
| 9 | Profile A | 55 ms | 30 s | 0.8% | 2.00x | **VALID** | Decreased playout delay to 55ms. Miss rate remains within limits (0.80%). |
| 10 | Profile A | 50 ms | 30 s | 1.8% | 2.00x | INVALID | Decreased playout delay to 50ms. Miss rate exceeded cap (1.80%). Playout delay locked at 55ms for Profile A. |
| 11 | Profile B | 110 ms | 30 s | 0.4% | 2.00x | **VALID** | Tested Profile B with 110ms delay. Recovered 99.6% of packets (0.40% miss rate). |
| 12 | Profile B | 105 ms | 30 s | 0.47% | 2.00x | **VALID** | Decreased playout delay to 105ms. Miss rate remains within limits (0.47%). |
| 13 | Profile B | 100 ms | 30 s | 0.87% | 2.00x | **VALID** | Decreased playout delay to 100ms. Miss rate remains within limits (0.87%). |
| 14 | Profile B | 95 ms | 30 s | 1.33% | 2.00x | INVALID | Decreased playout delay to 95ms. Miss rate exceeded cap (1.33%). Playout delay locked at 100ms for Profile B. |
| 15 | Profile A | 70 ms | 15 s | 0.08% | 2.00x | **VALID** | **Multi-Seed Testing (Seeds 1-5)**: Locked Profile A playout delay at **70 ms** (0% to 0.13% miss rates across all seeds with `% 35` selective FEC). |
| 16 | Profile B | 120 ms | 15 s | 0.27% | 2.00x | **VALID** | **Multi-Seed Testing (Seeds 1-5)**: Locked Profile B playout delay at **120 ms** (0.13% to 0.53% miss rates across all seeds with `% 35` selective FEC). |
