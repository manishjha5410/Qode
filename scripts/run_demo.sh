#!/bin/bash
# Start server in background
./scripts/run_server.sh &
SERVER_PID=$!
sleep 2
./scripts/run_client.sh
kill $SERVER_PID
