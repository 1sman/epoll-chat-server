#!/usr/bin/env bash
set -euo pipefail
PORT=${1:-5005}
./build/chat_server "$PORT" --mode=lt > /tmp/epoll_chat_engineered_lt.log 2>&1 &
SERVER_PID=$!
trap 'kill $SERVER_PID 2>/dev/null || true' EXIT
sleep 0.5
{
  echo "LOGIN alice"
  sleep 0.1
  echo "JOIN room1"
  sleep 0.1
  echo "MSG hello in LT"
  sleep 0.1
  echo "STATS"
  sleep 0.1
  echo "QUIT"
} | ./build/chat_client 127.0.0.1 "$PORT"
