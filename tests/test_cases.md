# Test Coverage

## Traffic Data Manager

`test_traffic_data.cpp` verifies:

- Road queue and emergency-vehicle counts.
- Default intersection data.
- Normalization of invalid road, vehicle, and intersection values.
- Manual input, duplicate values, invalid input recovery, and end-of-input handling.
- Printed intersection summaries.

Build and run:

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_data.cpp src/traffic_data.cpp -o test_traffic_data
./test_traffic_data
```

## Greedy Scheduler

`test_greedy_scheduler.cpp` verifies:

- Priority scoring from queued vehicles, arrival rate, saturation flow, and emergency vehicles.
- Greedy ordering across roads with different priorities.
- Deterministic equal-score handling by longest wait and road ID.
- A single road, an empty intersection, and roads with no queued vehicles.
- Green budget limits and expected vehicle clearances.
- Rejection of invalid road data and timing configuration.

Build and run:

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_greedy_scheduler.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_greedy_scheduler
./test_greedy_scheduler
```
