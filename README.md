# Distributed Order Server

A multithreaded TCP backend in C that accepts client order requests, places them into a bounded work queue, and processes them with a worker pool. The project is designed to showcase concurrency control, systems performance analysis, and production-minded engineering practices in a portfolio-friendly format.

## Why this project

This repository turns a strong systems assignment into a more professional engineering case study:

- Concurrent TCP server with configurable thread pool and bounded queue
- Backpressure when the queue reaches capacity
- Thread-safe metrics for accepted, rejected, and completed requests
- Structured logging for request lifecycle events
- Reproducible load-generation client for baseline benchmarking

## Architecture

1. A listener thread accepts TCP connections.
2. Each accepted client socket becomes a work item in a bounded queue.
3. Worker threads dequeue sockets, parse a simple order protocol, simulate processing time, update metrics, and return a response.
4. Shutdown signals stop the listener, wake sleeping workers, and free resources cleanly.

## Simple protocol

Clients send a single line:

```text
ORDER <order_id> <quantity>
```

Example:

```text
ORDER 1042 3
```

Server responses:

```text
ACCEPTED order=1042 quantity=3 worker=2
ERROR invalid request
BUSY queue full
```

## Build

```bash
make
```

## Run

```bash
./bin/order_server --port 9090 --workers 4 --queue-size 16
```

In a second terminal:

```bash
./bin/load_client --host 127.0.0.1 --port 9090 --requests 20 --concurrency 4
```

## Current status

The initial scaffold already includes:

- Listener, worker pool, bounded queue, metrics, and structured logging
- CLI options for port, worker count, queue capacity, and simulated work time
- A small threaded load client for local benchmarking

## Next milestones

- Add latency histograms and percentile reporting
- Introduce scheduling policies such as FIFO vs priority
- Export metrics for plotting and comparative performance analysis
- Add a fault-tolerant multi-node mode or front-end load balancer

