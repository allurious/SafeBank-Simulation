# SafeBank Simulation System

[![C++](https://img.shields.io/badge/C++-17-blue.svg)](https://isocpp.org/)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey.svg)]()

A comprehensive banking simulation system built in C++ featuring both console and web-based interfaces. Implements core banking operations using data structures like linked lists and stacks, with persistent storage and REST API capabilities.

## Features

### Core Banking Operations
- **Account Management**: Create, view, update, and delete accounts
- **Transactions**: Deposit, withdraw, and transfer funds between accounts
- **Transaction History**: Stack-based storage of last 5 transactions per account
- **PIN Security**: 4-digit PIN authentication with account lockout protection
- **Account Types**: Savings, Current, and Premium with different fee structures

### Advanced Features (Enhanced Version)
- **HTTP Web Server**: Built-in socket-based server (port 8080)
- **REST API**: JSON-based API for all banking operations
- **Security System**:
  - Account lockout after 3 failed login attempts (5-minute cooldown)
  - Daily withdrawal limits ($50,000)
  - Single transaction limits ($25,000)
- **Financial Tools**:
  - EMI Calculator with amortization schedules
  - Virtual card generation
  - QR code payments
  - Spending analytics by category
- **Admin Panel**: Manage all accounts and view system statistics

### Data Structures Implementation
| Structure | Usage |
|-----------|-------|
| **Singly Linked List** | Account storage and management |
| **Stack (LIFO)** | Transaction history tracking |
| **Hash Map** | Security tracking (failed attempts, lockouts) |
| **Tree Map** | Fee structure and category keywords |

## Project Structure

```
├── src/
│   ├── console_banking.cpp    # Basic console version
│   └── enhanced_server.cpp    # Full web server version
├── frontend/
│   └── index.html             # Web interface
├── docs/
│   ├── BUILD.md               # Build instructions
│   ├── screenshots/           # UI screenshots (8 images)
│   └── presentation/          # Project presentation (.pptx)
├── .gitignore
├── CHANGELOG.md               # Version history
├── CONTRIBUTING.md            # Contribution guidelines
├── LICENSE                    # MIT License
├── Makefile                   # Build system
└── README.md                  # This file
```

## Quick Start

### Prerequisites
- C++ compiler (GCC, Clang, or MSVC)
- Windows: MinGW-w64 or Visual Studio
- Linux: g++ with standard libraries

### Running the Enhanced Web Version

```bash
# Compile
g++ -std=c++11 -o bank_server src/enhanced_server.cpp -lws2_32  # Windows
g++ -std=c++11 -o bank_server src/enhanced_server.cpp           # Linux

# Run
./bank_server

# Access the application
# Open browser and navigate to: http://localhost:8080
```

**Default Demo Accounts:**
- Account Numbers: 1001-1025
- PIN: `1234`
- Admin Password: `admin123`

### Running the Basic Console Version

```bash
# Compile
g++ -std=c++11 -o bank_console src/console_banking.cpp

# Run
./bank_console
```

Or build both with the included Makefile:

```bash
make
```

## API Endpoints

### Authentication
| Method | Endpoint | Description |
|--------|----------|-------------|
| POST | `/api/login` | Authenticate with accNum and pin |

### Account Operations
| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/balance?accNumber={id}` | Check account balance |
| POST | `/api/deposit` | Deposit funds |
| POST | `/api/withdraw` | Withdraw funds |
| POST | `/api/transfer` | Transfer between accounts |
| GET | `/api/transactions?accNumber={id}` | View transaction history |

### Financial Tools
| Method | Endpoint | Description |
|--------|----------|-------------|
| POST | `/api/loan/calculate` | Calculate EMI |
| POST | `/api/qr/generate` | Generate payment QR code |
| POST | `/api/qr/pay` | Pay via QR code |
| POST | `/api/card/generate` | Generate virtual card |

### Admin
| Method | Endpoint | Description |
|--------|----------|-------------|
| POST | `/api/admin/login` | Admin authentication |
| GET | `/api/admin/accounts` | List all accounts |
| GET | `/api/admin/stats` | System statistics |
| POST | `/api/admin/reset` | Reset with demo accounts |

## Banking Limits

| Limit | Value |
|-------|-------|
| Minimum Balance | $1,000 |
| Daily Withdrawal Limit | $50,000 |
| Single Transaction Limit | $25,000 |
| Failed Login Attempts | 3 (before lockout) |
| Account Lockout Duration | 5 minutes |

## Fee Structure

| Account Type | Withdraw Fee | Transfer Fee | Deposit Fee |
|--------------|--------------|--------------|-------------|
| Savings | 1% (max $100) | 0.5% (max $50) | Free |
| Current | 0.5% (max $50) | 0.2% (max $25) | Free |
| Premium | Free | Free | Free |

## Technical Details

### Security Implementation
- **Authentication**: 4-digit PIN verification
- **Account Lockout**: Tracks failed attempts per account number
- **Input Validation**: Sanitizes all user inputs
- **Transaction Fees**: Automatically calculated based on account type

### Data Persistence
- Accounts stored in `bank_db.txt`
- Auto-load on startup
- Auto-save on exit
- Creates 25 demo accounts if database not found

### Transaction Categories
The system automatically categorizes transactions:
- Food & Dining
- Shopping
- Bills & Utilities
- Entertainment
- Transportation
- Healthcare
- Other

## Screenshots

*Screenshots are available in the `docs/screenshots/` directory.*

## Future Enhancements

- [ ] Database migration to SQLite or MySQL
- [ ] GUI desktop application (Qt/SDL)
- [ ] Multi-threading support for concurrent transactions
- [ ] Email notifications for transactions
- [ ] Mobile app integration
- [ ] Two-factor authentication (2FA)

## Contributing

Contributions are welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

## License

This project is licensed under the MIT License - see [LICENSE](LICENSE) for details.

## Acknowledgments

- Project developed for Data Structures course
- Group 3 - Contributors and collaborators

## Contact

For questions or feedback, please open an issue on GitHub.

---

**Note**: This is a simulation system for educational purposes. Do not use for real financial transactions.
