#!/bin/bash
echo "=== Microbenchmarks ==="
./build/benchmarks

echo ""
echo "=== End-to-End Latency Test ==="
# Kill any existing server on port 9876
fuser -k 9876/tcp > /dev/null 2>&1
sleep 1

echo "Starting Server..."
./build/server > /dev/null &
SERVER_PID=$!
sleep 2

echo "Starting Client (Measuring for 5 seconds)..."
# Run client in background, wait, then kill with SIGINT to get stats
./build/client --no-ui > client_output.txt &
CLIENT_PID=$!

sleep 5

echo "Stopping Client to capture stats..."
kill -SIGINT $CLIENT_PID
wait $CLIENT_PID 2>/dev/null

echo "Stopping Server..."
kill $SERVER_PID
wait $SERVER_PID 2>/dev/null

echo "--- Latency Report ---"
# Extract the stats block from output
grep -A 8 "Latency Statistics" client_output.txt
rm client_output.txt
