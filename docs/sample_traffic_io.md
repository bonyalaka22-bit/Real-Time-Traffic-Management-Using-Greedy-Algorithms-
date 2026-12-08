# Sample Traffic Input and Output (Issue #2)

This document provides sample inputs and observed outputs for the **Traffic Data Input and Management** module (`TrafficDataManager` in `src/traffic_data.cpp`), including valid multi-road data entry, invalid-input validation/recovery, and default sample intersection loading.

## Build & Run Commands

```bash
# Build main application
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude src/main.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o traffic_system

# Run with the sample input file
./traffic_system < tests/sample_input.txt

# Build and run unit tests for TrafficDataManager
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_data.cpp src/traffic_data.cpp -o test_traffic_data
./test_traffic_data
```

---

## Sample 1: Valid Multi-Road Manual Input (`tests/sample_input.txt`)

### Input (`tests/sample_input.txt`)

```text
1
Central 4-Way Intersection
4
1
Northbound Road
2
12.5
0.50
8
1
2
Southbound Road
2
8.0
0.50
5
0
3
Eastbound Road
1
6.5
0.45
3
0
4
Westbound Road
2
15.0
0.55
10
2
```

### Interactive Session & Output

```text
=== Real-Time Traffic Management System ===
Select traffic data input mode:
  1. Enter traffic data manually
  2. Load default sample intersection
Enter choice (1 or 2): 1

--- Traffic Data Input ---
Enter Intersection Name (press Enter for default "Central 4-Way Intersection"): Central 4-Way Intersection
Enter number of incoming roads (1-50): 4

[Road 1 of 4]
  Enter Road ID (positive integer): 1
  Enter Road Name (e.g., Northbound Road): Northbound Road
  Enter number of lanes (1-50): 2
  Enter arrival rate (vehicles/min, >= 0): 12.5
  Enter saturation flow rate (vehicles/sec, > 0): 0.50
  Enter number of waiting vehicles (0-10000): 8
  Enter number of emergency vehicles among waiting vehicles (0-8): 1

[Road 2 of 4]
  Enter Road ID (positive integer): 2
  Enter Road Name (e.g., Northbound Road): Southbound Road
  Enter number of lanes (1-50): 2
  Enter arrival rate (vehicles/min, >= 0): 8.0
  Enter saturation flow rate (vehicles/sec, > 0): 0.50
  Enter number of waiting vehicles (0-10000): 5
  Enter number of emergency vehicles among waiting vehicles (0-5): 0

[Road 3 of 4]
  Enter Road ID (positive integer): 3
  Enter Road Name (e.g., Northbound Road): Eastbound Road
  Enter number of lanes (1-50): 1
  Enter arrival rate (vehicles/min, >= 0): 6.5
  Enter saturation flow rate (vehicles/sec, > 0): 0.45
  Enter number of waiting vehicles (0-10000): 3
  Enter number of emergency vehicles among waiting vehicles (0-3): 0

[Road 4 of 4]
  Enter Road ID (positive integer): 4
  Enter Road Name (e.g., Northbound Road): Westbound Road
  Enter number of lanes (1-50): 2
  Enter arrival rate (vehicles/min, >= 0): 15.0
  Enter saturation flow rate (vehicles/sec, > 0): 0.55
  Enter number of waiting vehicles (0-10000): 10
  Enter number of emergency vehicles among waiting vehicles (0-10): 2

--- Current Intersection Traffic Summary ---
Intersection: Central 4-Way Intersection (4 roads)
  Road #1 [Northbound Road] - Lanes: 2, Arrival: 12.50/min, SatFlow: 0.50/s, Queued: 8, Emergency: 1
  Road #2 [Southbound Road] - Lanes: 2, Arrival: 8.00/min, SatFlow: 0.50/s, Queued: 5, Emergency: 0
  Road #3 [Eastbound Road] - Lanes: 1, Arrival: 6.50/min, SatFlow: 0.45/s, Queued: 3, Emergency: 0
  Road #4 [Westbound Road] - Lanes: 2, Arrival: 15.00/min, SatFlow: 0.55/s, Queued: 10, Emergency: 2
  Total Waiting Vehicles: 26 (Emergency: 3)
```

---

## Sample 2: Invalid Input Handling & Recovery

```text
=== Real-Time Traffic Management System ===
Select traffic data input mode:
  1. Enter traffic data manually
  2. Load default sample intersection
Enter choice (1 or 2): 3
  [Invalid choice] Please enter 1 or 2.
Enter choice (1 or 2): 1

--- Traffic Data Input ---
Enter Intersection Name (press Enter for default "Central 4-Way Intersection"): Downtown Hub
Enter number of incoming roads (1-50): abc
  [Invalid input] Please enter a valid integer.
Enter number of incoming roads (1-50): 0
  [Out of range] Value must be between 1 and 50.
Enter number of incoming roads (1-50): 2

[Road 1 of 2]
  Enter Road ID (positive integer): xyz
  [Invalid input] Please enter a valid integer.
  Enter Road ID (positive integer): -1
  [Out of range] Value must be at least 1.
  Enter Road ID (positive integer): 1
  Enter Road Name (e.g., Northbound Road):
  [Invalid input] Value cannot be empty.
  Enter Road Name (e.g., Northbound Road): Main St
  Enter number of lanes (1-50): 0
  [Out of range] Value must be between 1 and 50.
  Enter number of lanes (1-50): 2
  Enter arrival rate (vehicles/min, >= 0): -5
  [Out of range] Value must be >= 0 and <= 10000.
  Enter arrival rate (vehicles/min, >= 0): 10.5
  Enter saturation flow rate (vehicles/sec, > 0): 0
  [Out of range] Value must be > 0 and <= 100.
  Enter saturation flow rate (vehicles/sec, > 0): 0.5
  Enter number of waiting vehicles (0-10000): -2
  [Out of range] Value must be between 0 and 10000.
  Enter number of waiting vehicles (0-10000): 4
  Enter number of emergency vehicles among waiting vehicles (0-4): 6
  [Out of range] Value must be between 0 and 4.
  Enter number of emergency vehicles among waiting vehicles (0-4): 1

[Road 2 of 2]
  Enter Road ID (positive integer): 1
  [Duplicate ID] Road ID 1 is already assigned. Please enter a unique ID.
  Enter Road ID (positive integer): 2
  Enter Road Name (e.g., Northbound Road): main st
  [Duplicate Name] Road name "main st" already exists. Please enter a unique name.
  Enter Road Name (e.g., Northbound Road): Oak St
  Enter number of lanes (1-50): 1
  Enter arrival rate (vehicles/min, >= 0): 5
  Enter saturation flow rate (vehicles/sec, > 0): 0.4
  Enter number of waiting vehicles (0-10000): 0

--- Current Intersection Traffic Summary ---
Intersection: Downtown Hub (2 roads)
  Road #1 [Main St] - Lanes: 2, Arrival: 10.50/min, SatFlow: 0.50/s, Queued: 4, Emergency: 1
  Road #2 [Oak St] - Lanes: 1, Arrival: 5.00/min, SatFlow: 0.40/s, Queued: 0, Emergency: 0
  Total Waiting Vehicles: 4 (Emergency: 1)
```

---

## Sample 3: Default Sample Intersection Mode

```text
=== Real-Time Traffic Management System ===
Select traffic data input mode:
  1. Enter traffic data manually
  2. Load default sample intersection
Enter choice (1 or 2): 2

--- Current Intersection Traffic Summary ---
Intersection: Central 4-Way Intersection (4 roads)
  Road #1 [Northbound Road] - Lanes: 2, Arrival: 12.00/min, SatFlow: 0.50/s, Queued: 5, Emergency: 0
  Road #2 [Southbound Road] - Lanes: 2, Arrival: 8.00/min, SatFlow: 0.50/s, Queued: 3, Emergency: 0
  Road #3 [Eastbound Road] - Lanes: 1, Arrival: 6.00/min, SatFlow: 0.45/s, Queued: 4, Emergency: 1
  Road #4 [Westbound Road] - Lanes: 2, Arrival: 15.00/min, SatFlow: 0.55/s, Queued: 7, Emergency: 0
  Total Waiting Vehicles: 19 (Emergency: 1)
```
