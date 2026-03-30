#include <iostream>
#include <string>
#include <limits> // For numeric_limits
#include <iomanip> // For setprecision
#include <cctype>  // For isdigit, isalpha

using namespace std;

// ==========================================
// 1. INPUT VALIDATION HELPERS
// ==========================================

// Helper to pause execution so user can read messages
void waitForEnter() {
    cout << "\nPress ENTER to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Clear leftover inputs
    cin.get(); // Wait for single enter press
}

// Helper: robustly get a double (Balance/Amount)
// Solves the "User typed letters in balance" issue
double getValidDouble(string prompt) {
    double value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            // Check if positive
            if (value < 0) {
                cout << "   [!] Error: Amount cannot be negative. Try again.\n";
            } else {
                // Success: Clear buffer incase they typed "100abc"
                cin.ignore(numeric_limits<streamsize>::max(), '\n'); 
                return value;
            }
        } else {
            // Failure: User typed text instead of number
            cout << "   [!] Error: Invalid input. Please enter numbers only (e.g., 500.50).\n";
            cin.clear(); // Clear error flag
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Discard bad input
        }
    }
}

// Helper: Validate Phone (Digits and dashes only)
bool isValidPhone(const string& phone) {
    if (phone.empty()) return false;
    for (char c : phone) {
        if (!isdigit(c) && c != '-') return false; // Fail if letter or symbol
    }
    return true; // All characters valid
}

// Helper: Validate Name (Letters and spaces only)
bool isValidName(const string& name) {
    if (name.empty()) return false;
    for (char c : name) {
        if (!isalpha(c) && c != ' ' && c != '.') return false; // Fail if number
    }
    return true;
}

// ==========================================
// 2. TRANSACTION STACK
// ==========================================

struct TransactionNode {
    string type;
    double amount;
    TransactionNode* next;
};

class TransactionStack {
private:
    TransactionNode* top;

public:
    TransactionStack() { top = nullptr; }

    void push(string t, double a) {
        TransactionNode* newNode = new TransactionNode;
        newNode->type = t;
        newNode->amount = a;
        newNode->next = top;
        top = newNode;
    }

    void printLast5() {
        if (top == nullptr) {
            cout << "   [No transactions yet]" << endl;
            return;
        }
        TransactionNode* current = top;
        int count = 0;
        cout << "   --- Recent Activity ---" << endl;
        while (current != nullptr && count < 5) {
            cout << "   " << (count + 1) << ". " << current->type 
                 << ": $" << fixed << setprecision(2) << current->amount << endl;
            current = current->next;
            count++;
        }
    }

    void clearStack() {
        while (top != nullptr) {
            TransactionNode* temp = top;
            top = top->next;
            delete temp;
        }
    }
};

// ==========================================
// 3. ACCOUNT LINKED LIST
// ==========================================

struct AccountNode {
    int accNumber;
    string name;
    string phone;
    string address;
    double balance;
    TransactionStack history;
    AccountNode* next;
};

class BankSystem {
private:
    AccountNode* head;
    int nextID;

    AccountNode* findAccount(int accNum) {
        AccountNode* current = head;
        while (current != nullptr) {
            if (current->accNumber == accNum) return current;
            current = current->next;
        }
        return nullptr;
    }

public:
    BankSystem() {
        head = nullptr;
        nextID = 1001; 
    }

    // 1. Create Account (Strict Validation)
    void createAccount() {
        AccountNode* newNode = new AccountNode;
        newNode->accNumber = nextID++; 
        
        cout << "\n--- New Account Form (ID: " << newNode->accNumber << ") ---" << endl;
        
        // 1. Valid Name Loop
        while (true) {
            cout << "Enter Name: ";
            // Using getline directly handles spaces, no ignore needed if logic is clean
            getline(cin, newNode->name);
            if (isValidName(newNode->name)) break;
            cout << "   [!] Invalid Name. Please use letters only.\n";
        }
        
        // 2. Valid Phone Loop
        while (true) {
            cout << "Enter Phone: ";
            getline(cin, newNode->phone);
            if (isValidPhone(newNode->phone)) break;
            cout << "   [!] Invalid Phone. Please use digits only.\n";
        }
        
        // 3. Address (Length Check)
        while (true) {
            cout << "Enter Address: ";
            getline(cin, newNode->address);
            if (newNode->address.length() > 3) break; // Arbitrary min length
            cout << "   [!] Address too short. Please be more specific.\n";
        }

        // 4. Valid Balance
        newNode->balance = getValidDouble("Enter Initial Balance: ");

        // Setup Node
        newNode->next = nullptr;
        newNode->history.push("Account Opened", newNode->balance);

        // Insert
        if (head == nullptr) {
            head = newNode;
        } else {
            AccountNode* temp = head;
            while (temp->next != nullptr) temp = temp->next;
            temp->next = newNode;
        }
        cout << ">> Success: Account created successfully!\n";
        waitForEnter();
    }

    // 2. Deposit
    void deposit() {
        // Robust ID input (Handles letters in menu selection logic mostly, 
        // but here we use simple cin. If fail, we return.)
        int accNum;
        cout << "\nEnter Account Number: ";
        if (!(cin >> accNum)) {
            cout << "   [!] Invalid input type.\n";
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            waitForEnter(); return;
        }

        AccountNode* acc = findAccount(accNum);
        if (!acc) {
            cout << "   [!] Account not found.\n";
            waitForEnter(); return;
        }

        // Strict Double Input
        double amount = getValidDouble("Enter Deposit Amount: ");
        
        if (amount > 0) {
            acc->balance += amount;
            acc->history.push("Deposit", amount);
            cout << ">> Success. New Balance: $" << fixed << setprecision(2) << acc->balance << endl;
        }
        waitForEnter();
    }

    // 3. Withdraw
    void withdraw() {
        int accNum;
        cout << "\nEnter Account Number: ";
        if (!(cin >> accNum)) {
            cout << "   [!] Invalid input type.\n";
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            waitForEnter(); return;
        }

        AccountNode* acc = findAccount(accNum);
        if (!acc) {
            cout << "   [!] Account not found.\n";
            waitForEnter(); return;
        }

        double amount = getValidDouble("Enter Withdraw Amount: ");

        if (amount > acc->balance) {
            cout << "   [!] Insufficient Funds. You have $" << acc->balance << endl;
        } else if (amount > 0) {
            acc->balance -= amount;
            acc->history.push("Withdraw", amount);
            cout << ">> Success. New Balance: $" << fixed << setprecision(2) << acc->balance << endl;
        }
        waitForEnter();
    }

    void viewBalance() {
        int accNum;
        cout << "\nEnter Account Number: ";
        cin >> accNum;
        // Clean buffer after simple int input to prevent issues
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); 

        AccountNode* acc = findAccount(accNum);
        if (acc) {
            cout << "\n--- Account Details ---\n";
            cout << "ID:      " << acc->accNumber << endl;
            cout << "Name:    " << acc->name << endl;
            cout << "Phone:   " << acc->phone << endl;
            cout << "Address: " << acc->address << endl;
            cout << "Balance: $" << fixed << setprecision(2) << acc->balance << endl;
        } else {
            cout << "   [!] Account not found.\n";
        }
        waitForEnter();
    }

    void printHistory() {
        int accNum;
        cout << "\nEnter Account Number: ";
        cin >> accNum;
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); 

        AccountNode* acc = findAccount(accNum);
        if (acc) {
            acc->history.printLast5();
        } else {
            cout << "   [!] Account not found.\n";
        }
        waitForEnter();
    }

    void deleteAccount() {
        int accNum;
        cout << "\nEnter Account Number to Delete: ";
        cin >> accNum;
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); 

        if (!head) { cout << "List is empty.\n"; waitForEnter(); return; }

        AccountNode* temp = head;
        AccountNode* prev = nullptr;

        if (temp != nullptr && temp->accNumber == accNum) {
            head = temp->next;
            temp->history.clearStack();
            delete temp;
            cout << ">> Account Deleted.\n";
            waitForEnter(); return;
        }

        while (temp != nullptr && temp->accNumber != accNum) {
            prev = temp;
            temp = temp->next;
        }

        if (temp == nullptr) {
            cout << "   [!] Account not found.\n";
        } else {
            prev->next = temp->next;
            temp->history.clearStack();
            delete temp;
            cout << ">> Account Deleted.\n";
        }
        waitForEnter();
    }
    
    // 6. Update Details (Also needs validation!)
    void updateAccount() {
        int accNum;
        cout << "\nEnter Account Number to Update: ";
        if (!(cin >> accNum)) {
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Clear buffer for getline

        AccountNode* acc = findAccount(accNum);
        if (!acc) {
            cout << "   [!] Account not found.\n";
            waitForEnter(); return;
        }

        cout << "Updating details for " << acc->name << "...\n";
        
        // Strict Phone Update
        while (true) {
            string p;
            cout << "Enter New Phone: ";
            getline(cin, p);
            if (isValidPhone(p)) {
                acc->phone = p;
                break;
            }
            cout << "   [!] Invalid Phone. Digits only.\n";
        }

        // Strict Address Update
        while (true) {
            string a;
            cout << "Enter New Address: ";
            getline(cin, a);
            if (a.length() > 3) {
                acc->address = a;
                break;
            }
            cout << "   [!] Address too short.\n";
        }
        
        cout << ">> Details Updated.\n";
        waitForEnter();
    }
};

// ==========================================
// 4. MAIN MENU
// ==========================================
int main() {
    BankSystem bank;
    int choice;

    while (true) {
        cout << "\n========== BANKING SYSTEM ==========" << endl;
        cout << "1. Create Account" << endl;
        cout << "2. Deposit Money" << endl;
        cout << "3. Withdraw Money" << endl;
        cout << "4. View Balance" << endl;
        cout << "5. Print Last 5 Transactions" << endl;
        cout << "6. Update Details" << endl;
        cout << "7. Delete Account" << endl;
        cout << "8. Exit" << endl;
        cout << "Enter choice: ";
        
        // Strict Menu Input
        if (!(cin >> choice)) {
            cout << "   [!] Invalid input. Please enter a number (1-8).\n";
            cin.clear(); 
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        
        // Clear buffer after reading choice integer to ensure next getlines work
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
            case 1: bank.createAccount(); break;
            case 2: bank.deposit(); break;
            case 3: bank.withdraw(); break;
            case 4: bank.viewBalance(); break;
            case 5: bank.printHistory(); break;
            case 6: bank.updateAccount(); break;
            case 7: bank.deleteAccount(); break;
            case 8: cout << "Exiting...\n"; return 0;
            default: cout << "   [!] Invalid Choice.\n";
        }
    }
    return 0;
}