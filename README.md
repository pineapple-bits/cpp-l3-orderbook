# orderbook_engine: High-Performance C++ L3 Matching Engine 

![C++](https://img.shields.io/badge/C%2B%2B-20-blue) ![Python](https://img.shields.io/badge/Python-3.8%2B-yellow) ![pybind11](https://img.shields.io/badge/pybind11-Native_Binding-red) ![Google Benchmark](https://img.shields.io/badge/Google_Benchmark-Testing-lightgrey)

An ultra-low-latency, Level-3 (L3) Limit Order Book (LOB) matching engine written in C++20, exposed directly to Python via `pybind11`. It is engineered specifically for High-Frequency Trading (HFT) backtesting, market microstructure simulation, and high-throughput Reinforcement Learning (RL) environments.

## 🚀 Core Features
* **Level-3 Granularity:** Tracks individual resting order IDs inside doubly-linked FIFO price queues, allowing for exact queue-position simulation rather than aggregated L2 approximations.
* **Asymptotic Optimization:** Achieves $O(1)$ order cancellations and volume modifications via an internal hash map, paired with $O(\log N)$ best-bid/best-ask discovery via red-black trees (`std::map`).
* **RL-Native Vectorization:** The built-in `get_observation_vector(depth)` method computes a live 24-float state tensor (imbalances, spreads, and normalized level volumes) formatted instantly for OpenAI Gym / PettingZoo agent consumption.
* **Aggressive & Passive Execution:** Fully resolves `GTC` (Good-'Til-Cancelled), `FAK` (Fill-and-Kill / IOC), and `MARKET` orders, handling instantaneous spread-crossing and partial-fill logic safely.
* **Deterministic Micro-benchmarking:** Packaged with Google Benchmark to isolate and measure queue insertion overhead, aggressive book sweeping, and memory pool stability down to the nanosecond.

## 🧮 Microstructural Framework
The engine calculates standard high-frequency quantitative indicators inside the C++ memory space before passing them to Python, keeping the interpreter loop free of heavy math. 

**Orderbook Volume Imbalance ($I$):**
$$I = \frac{V_{bid} - V_{ask}}{V_{bid} + V_{ask}}$$

**Micro-Price ($P_{\mu}$):** Weighted by the opposing best-level volumes to capture short-term quote instability:
$$P_{\mu} = \frac{P_{bid}V_{ask} + P_{ask}V_{bid}}{V_{bid} + V_{ask}}$$

*(Both values, alongside the Micro-Price deviation from Mid-Price, are automatically injected into indices `[0]`, `[1]`, and `[2]` of the observation vector).*

## 📂 Project Architecture
* `Types.h`: Core data primitives, strict type aliases (`Price`, `Quantity`, `OrderID`), and trade execution payload structures.
* `Order.h`: The doubly-linked node representing a discrete resting order.
* `Limit.h`: Represents a single price level; manages the FIFO queue of `Order*` pointers and tracks aggregate level depth.
* `Orderbook.h`: The central matching engine containing the dual price maps, the ID lookup table, and the clearing logic.
* `bindings.cpp` & `setup.py`: The `pybind11` bridge exposing the C++ classes to the Python runtime.
* `benchmark.cpp`: Google Benchmark test suite testing passive queue stacking, aggressive liquidity taking, and vector generation speeds.

## 🛠️ Installation & Usage

### 1. Python Extension Install
*Requires a C++20 compatible compiler (GCC 10+, Clang 11+, or MSVC 2019+).*

```bash
pip install .
```

```python
import orderbook_engine as obe

ob = obe.Orderbook()

# 1. Add passive liquidity (GTC)
# AddOrder signature: (OrderType, OrderID, Side, Price, Quantity)
ob.add_order(obe.OrderType.GTC, 1001, obe.Side.BUY, 50000, 100)  # $500.00
ob.add_order(obe.OrderType.GTC, 1002, obe.Side.SELL, 50020, 150) # $500.20

# 2. Sweep the book aggressively with a Market Order
trades = ob.add_order(obe.OrderType.MARKET, 1003, obe.Side.BUY, 0, 120)

for trade in trades:
    ask_fill = trade.get_ask_trade()
    print(f"Filled order {ask_fill.order_id} at price {ask_fill.price}. Left in queue: {ask_fill.quantity_remaining}")

# 3. Pull an instantaneous Gym State Vector (e.g., looking 5 levels deep)
# Returns: [Imbalance, Spread, Micro-Mid Diff, 0.0, Bid_0_px, Bid_0_vol, ... Ask_4_vol]
gym_state = ob.get_observation_vector(5)
```

### 2. Running the Google C++ Benchmarks
To test raw execution speeds without the Python GIL overhead:

```bash
mkdir build && cd build
cmake ..
make -j4
./bm
```