# Contributing to SafeBank Simulation

Thank you for your interest in contributing to this project! This document provides guidelines for contributing.

## How to Contribute

### Reporting Bugs
- Check if the issue has already been reported
- Include a clear description of the problem
- Provide steps to reproduce the issue
- Include system information (OS, compiler version)

### Suggesting Enhancements
- Open an issue describing your proposed feature
- Explain why it would be useful
- Provide examples of how it would work

### Pull Requests
1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## Code Style

### C++ Style Guide
- Use 4 spaces for indentation
- Follow consistent naming conventions:
  - Classes: `PascalCase` (e.g., `BankSystem`)
  - Functions: `camelCase` (e.g., `createAccount`)
  - Variables: `snake_case` (e.g., `account_number`)
  - Constants: `UPPER_SNAKE_CASE` (e.g., `MAX_ACCOUNTS`)
- Add comments for complex logic
- Keep functions focused and small
- Use meaningful variable names

### Documentation
- Update README.md if adding features
- Add comments for public API methods
- Include examples where helpful

## Testing

Before submitting a PR:
- Test your changes locally
- Verify both console and web versions compile
- Check that existing functionality still works
- Test edge cases (empty inputs, large values, etc.)

## Areas for Contribution

- [ ] Bug fixes
- [ ] Performance optimizations
- [ ] Additional data structure implementations
- [ ] UI/UX improvements
- [ ] Documentation improvements
- [ ] Unit tests
- [ ] Cross-platform compatibility fixes

## Questions?

Feel free to open an issue for any questions or concerns.

## Code of Conduct

- Be respectful and constructive
- Welcome newcomers
- Focus on what's best for the project

Thank you for contributing!
