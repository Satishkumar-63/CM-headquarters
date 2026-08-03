# CM-headquarters
M Headquarters Real-Time District Data Aggregation uses multithreading in C to simulate multiple districts sending live updates (population, complaints, rainfall, budget) to a central aggregator. Each district runs as a pthread; shared data is protected by a mutex to avoid race conditions. The main thread periodically prints aggregated snapshots.
