# Changelog

All notable changes to this project will be documented in this file.

## [1.0.0] - 2024-01-29

### Added
- Initial release of SafeBank Simulation System
- Console-based banking application with linked list data structure
- Transaction history using stack (LIFO) implementation
- Input validation and error handling
- Basic CRUD operations for accounts

### Features
- Account creation, deposit, withdrawal
- View balance and transaction history
- Update account details
- Delete accounts
- Linked list for account management
- Stack for transaction tracking

## [2.0.0] - 2024-01-29

### Added
- Complete rewrite with enhanced features
- HTTP web server with socket programming
- RESTful JSON API
- Web-based frontend interface
- Security system with PIN authentication
- Account lockout mechanism (3 failed attempts)
- Financial engine with fee calculations
- Virtual card generation
- QR code payment system
- EMI calculator with amortization schedules
- Spending analytics by category
- Admin panel for system management
- File-based persistent storage
- 25 auto-generated demo accounts

### Security
- 4-digit PIN validation
- Account lockout after 3 failed attempts
- 5-minute cooldown period
- Daily withdrawal limits ($50,000)
- Single transaction limits ($25,000)

### Data Structures
- **Singly Linked List**: Account storage
- **Stack**: Transaction history
- **Hash Map**: Security tracking
- **Tree Map**: Fee structure and categories

## [2.1.0] - 2024-03-30

### Added
- Professional GitHub repository structure
- Comprehensive README with badges
- MIT License
- Contributing guidelines
- Build system with Makefile
- .gitignore for C++ projects
- Documentation folder structure
- Build instructions

### Changed
- Reorganized file structure
- Moved source files to `src/`
- Moved frontend to `frontend/`
- Moved documentation to `docs/`
- Improved code documentation

### Project Structure
```
├── src/
│   ├── console_banking.cpp
│   └── enhanced_server.cpp
├── frontend/
│   └── index.html
├── docs/
│   ├── BUILD.md
│   ├── screenshots/
│   └── presentation/
├── .gitignore
├── LICENSE
├── CONTRIBUTING.md
├── CHANGELOG.md
├── Makefile
└── README.md
```

---

**Note**: Dates are based on file modification timestamps from the original project.
