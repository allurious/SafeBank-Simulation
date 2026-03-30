# SafeBank Simulation - Makefile

# Compiler settings
CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra

# Platform detection
ifeq ($(OS),Windows_NT)
    # Windows settings
    TARGET_SERVER = bank_server.exe
    TARGET_CONSOLE = bank_console.exe
    LIBS = -lws2_32
    RM = del /Q
else
    # Linux/Unix settings
    TARGET_SERVER = bank_server
    TARGET_CONSOLE = bank_console
    LIBS =
    RM = rm -f
endif

# Source files
SERVER_SRC = src/enhanced_server.cpp
CONSOLE_SRC = src/console_banking.cpp

# Default target: build both
all: server console

# Build enhanced server
server: $(SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET_SERVER) $(SERVER_SRC) $(LIBS)
	@echo "Built: $(TARGET_SERVER)"

# Build console version
console: $(CONSOLE_SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET_CONSOLE) $(CONSOLE_SRC) $(LIBS)
	@echo "Built: $(TARGET_CONSOLE)"

# Run server
run-server: server
	./$(TARGET_SERVER)

# Run console
run-console: console
	./$(TARGET_CONSOLE)

# Clean build files
clean:
	$(RM) $(TARGET_SERVER) $(TARGET_CONSOLE)
	$(RM) bank_db.txt

# Help
help:
	@echo "SafeBank Simulation Build System"
	@echo "================================"
	@echo "make              - Build both versions"
	@echo "make server       - Build enhanced server"
	@echo "make console      - Build console version"
	@echo "make run-server   - Build and run server"
	@echo "make run-console  - Build and run console"
	@echo "make clean        - Remove compiled files"
	@echo "make help         - Show this help"

.PHONY: all server console run-server run-console clean help
