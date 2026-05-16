CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude
BUILD := build
SERVER_OBJS := $(BUILD)/main.o $(BUILD)/TcpServer.o $(BUILD)/Epoller.o $(BUILD)/Buffer.o $(BUILD)/ChatService.o
CLIENT_OBJS := $(BUILD)/client.o $(BUILD)/Buffer.o

.PHONY: all clean lt et demo benchmark

all: $(BUILD)/chat_server $(BUILD)/chat_client

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/client.o: client/client.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/chat_server: $(SERVER_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD)/chat_client: $(CLIENT_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

lt: all
	./build/chat_server 5005 --mode=lt

et: all
	./build/chat_server 5005 --mode=et

demo: all
	bash scripts/run_lt.sh
	bash scripts/run_et.sh

benchmark: all
	python3 scripts/benchmark.py --host 127.0.0.1 --port 5005 --clients 100 --messages 5

clean:
	rm -rf $(BUILD)
