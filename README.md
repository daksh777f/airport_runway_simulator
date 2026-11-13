# Airport Runway Simulator (C)

A console simulation of a single airport runway, written in C to practise linked lists, priority queues and time-stepped simulation.

## How it works

- **Two priority queues** (linked lists) — landings and take-offs. Landing requests are ordered by remaining fuel, so the most fuel-critical plane lands first.
- **Emergency landings** — planes with fuel ≤ 3 (on a 1–10 scale) jump the queue.
- **Runway model** — one runway, separate landing and take-off durations; the runway is busy until the current operation finishes.
- **Statistics** — total landings, take-offs, emergency landings, delays and cumulative waiting time.

Menu options: request landing, request take-off, advance time, view each queue, view statistics, auto-simulate 10 time units, exit.

## Build and run

```bash
gcc airport_simulator.c -o airport_simulator
./airport_simulator
```

## License

MIT — see [LICENSE](LICENSE).
