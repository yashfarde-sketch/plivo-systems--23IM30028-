# RUNLOG

## 2026-07-15
- Profile: `A.json`
- Delay: `120 ms`
- Duration: `5 s`
- Result: `VALID`
- Miss rate: `0.00%`
- Overhead: `1.62x`
- Change: replaced the Windows-only stubs with POSIX sockets, pair parity, and a narrow NACK/resend path.

## 2026-07-15
- Profile: `B.json`
- Delay: `160 ms`
- Duration: `5 s`
- Result: `VALID`
- Miss rate: `0.80%`
- Overhead: `1.76x`
- Change: tightened NACKs so only the immediately previous missing frame is requested when a later frame appears.

## 2026-07-15
- Profile: `B.json`
- Delay: `100 ms`
- Duration: `30 s`
- Result: `VALID`
- Miss rate: `0.60%`
- Overhead: `1.54x`
- Change: locked the final parity-forwarding design and confirmed it on the full B harness duration.

## 2026-07-15
- Profile: `A.json`
- Delay: `100 ms`
- Duration: `20 s`
- Result: `VALID`
- Miss rate: `0.10%`
- Overhead: `1.54x`
- Change: verified the final sender/receiver logic at the chosen grading delay.

## 2026-07-15
- Profile: `B.json`
- Delay: `90 ms`
- Duration: `20 s`
- Result: `INVALID`
- Miss rate: `1.10%`
- Overhead: `1.54x`
- Change: confirmed the delay floor is above 90 ms on the harder profile.