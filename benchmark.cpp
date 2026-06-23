#include <benchmark/benchmark.h>
#include "Orderbook.h"
#include "Order.h"
#include "Types.h"

// Helper function to pre-fill the orderbook with liquidity
static void PreFillOrderbook(Orderbook& ob) {
    OrderID id = 1;
    // Add 100 levels of Bid and Ask depth
    for (int i = 1; i <= 100; ++i) {
        ob.AddOrder(new Order(OrderType::GTC, id++, Side::BUY, 10000 - (i * 10), 10, nullptr, nullptr));
        ob.AddOrder(new Order(OrderType::GTC, id++, Side::SELL, 10000 + (i * 10), 10, nullptr, nullptr));
    }
}

// ---------------------------------------------------------
// Benchmark 1: Passive Order Addition (O(1) / O(log N))
// ---------------------------------------------------------
static void BM_AddPassiveOrder(benchmark::State& state) {
    Orderbook ob;
    PreFillOrderbook(ob);
    
    OrderID id = 10000;
    for (auto _ : state) {
        // Adding deep out-of-the-money limit orders to isolate queue insertion speed
        ob.AddOrder(new Order(OrderType::GTC, id++, Side::BUY, 5000, 10, nullptr, nullptr));
    }
}
BENCHMARK(BM_AddPassiveOrder);

// ---------------------------------------------------------
// Benchmark 2: Aggressive Order Addition (Spread Crossing)
// ---------------------------------------------------------
static void BM_AddAggressiveOrder(benchmark::State& state) {
    OrderID id = 20000;
    for (auto _ : state) {
        state.PauseTiming();
        Orderbook ob;
        PreFillOrderbook(ob); // Re-build book so we always cross fresh liquidity
        state.ResumeTiming();
        
        // Market order that instantly executes against the resting asks
        ob.AddOrder(new Order(OrderType::MARKET, id++, Side::BUY, 0, 10, nullptr, nullptr));
    }
}
BENCHMARK(BM_AddAggressiveOrder);

// ---------------------------------------------------------
// Benchmark 3: Order Cancellation 
// ---------------------------------------------------------
static void BM_CancelOrder(benchmark::State& state) {
    for (auto _ : state) {
        state.PauseTiming();
        Orderbook ob;
        PreFillOrderbook(ob);
        // Pick an order ID we know exists inside the pre-filled book
        OrderID targetToCancel = 50; 
        state.ResumeTiming();
        
        ob.CancelOrder(targetToCancel);
    }
}
BENCHMARK(BM_CancelOrder);

// ---------------------------------------------------------
// Benchmark 4: State Generation (Vectorizing for Python)
// ---------------------------------------------------------
static void BM_GetObservationVector(benchmark::State& state) {
    Orderbook ob;
    PreFillOrderbook(ob);
    
    for (auto _ : state) {
        // Simulate the Gym environment requesting 5 levels of depth
        std::vector<double> state_vector = ob.get_observation_vector(5);
        
        // Prevent the C++ compiler from optimizing this away into nothingness
        benchmark::DoNotOptimize(state_vector); 
    }
}
BENCHMARK(BM_GetObservationVector);

// Generates the standard main() function for the Google Benchmark runner
BENCHMARK_MAIN();