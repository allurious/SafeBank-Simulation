# Build Instructions

## Quick Build Guide

### Option 1: Using Make (Recommended)

#### On Windows (with MinGW)
```bash
# Build both versions
make

# Build only server
make server

# Build only console
make console

# Run server
make run-server

# Clean build files
make clean
```

#### On Linux
```bash
# Build both versions
make

# Build only server
make server

# Run server
./bank_server
```

### Option 2: Manual Compilation

#### Enhanced Web Server (src/enhanced_server.cpp)

**Windows (MinGW):**
```bash
g++ -std=c++11 -o bank_server.exe src/enhanced_server.cpp -lws2_32
```

**Linux:**
```bash
g++ -std=c++11 -o bank_server src/enhanced_server.cpp
```

**Windows (Visual Studio):**
```cmd
cl /EHsc /Fe:bank_server.exe src/enhanced_server.cpp ws2_32.lib
```

#### Console Version (src/console_banking.cpp)

**Windows:**
```bash
g++ -std=c++11 -o bank_console.exe src/console_banking.cpp
```

**Linux:**
```bash
g++ -std=c++11 -o bank_console src/console_banking.cpp
```

## Running the Application

### Enhanced Server
1. Run `bank_server.exe` (Windows) or `./bank_server` (Linux)
2. Open browser and navigate to `http://localhost:8080`
3. Default demo accounts: 1001-1025, PIN: `1234`
4. Admin password: `admin123`

### Console Version
1. Run `bank_console.exe` or `./bank_console`
2. Follow on-screen menu prompts
3. Options include: Create Account, Deposit, Withdraw, View Balance, etc.

## Troubleshooting

### Windows Socket Issues
- Make sure to link with `-lws2_32` when compiling on Windows
- Run as Administrator if port 8080 is blocked

### Port Already in Use
- Change the port in `src/enhanced_server.cpp` line 1759:
  ```cpp
  HttpServer server(8080);  // Change to another port like 3000
  ```

### Database Not Loading
- The database `bank_db.txt` is auto-created on first run
- 25 demo accounts are auto-generated if no database exists

## Compiler Requirements

- **Minimum**: C++11 support
- **Recommended**: GCC 7+, Clang 5+, or MSVC 2017+
- **Libraries**: Standard C++ library only (no external dependencies)

## Development

### Adding New Features
1. Edit source files in `src/`
2. Rebuild with `make`
3. Test changes
4. Update documentation if needed
