#!/usr/bin/env bash
set -euo pipefail
PORT=${1:-5006}
./build/chat_server "$PORT" --mode=et > /tmp/epoll_chat_engineered_et.log 2>&1 &
SERVER_PID=$!
trap 'kill $SERVER_PID 2>/dev/null || true' EXIT
sleep 0.5
{
  echo "LOGIN bob"
  sleep 0.1
  echo "JOIN room2"
  sleep 0.1
  echo "MSG hello in ET"
  sleep 0.1
  echo "ROOMS"
  sleep 0.1
  echo "QUIT"
} | ./build/chat_client 127.0.0.1 "$PORT"
