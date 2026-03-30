#include <iostream>
#include <string>
#include<vector>
#include <sstream>
#include <fstream>
#include <vector>
#include <limits>
#include <iomanip>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <iterator>
#include <ctime>
#include <map>
#include <cmath>
#include <random>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int socklen_t;
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define SOCKET int
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#define closesocket close
#endif
using namespace std;

// =============================================================================
// GLOBAL CONFIGURATION CONSTANTS
// =============================================================================
const string DB_FILE = "bank_db.txt";
const string ADMIN_PASSWORD = "admin123";
const string FRONTEND_FILE = "frontend.html";

// Banking Limits
const double MIN_BALANCE = 1000.0;
const double DAILY_WITHDRAW_LIMIT = 50000.0;
const double SINGLE_TRANSACTION_LIMIT = 25000.0;

// =============================================================================
// UTILITY FUNCTIONS
// =============================================================================
string getCurrentDateTime() {
    time_t now = time(0);
    char dt[100];
    strftime(dt, sizeof(dt), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(dt);
}

string getCurrentDate() {
    time_t now = time(0);
    char dt[100];
    strftime(dt, sizeof(dt), "%Y-%m-%d", localtime(&now));
    return string(dt);
}

string trim(const string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

string intToString(int value) {
    char buffer[20];
    sprintf(buffer, "%d", value);
    return string(buffer);
}

string doubleToString(double value) {
    char buffer[50];
    sprintf(buffer, "%.2f", value);
    return string(buffer);
}

bool isValid4DigitPIN(const string& pin) {
    if (pin.length() != 4) return false;
    for (size_t i = 0; i < pin.length(); i++) {
        if (!isdigit(pin[i])) return false;
    }
    return true;
}

string toLower(string str) {
    transform(str.begin(), str.end(), str.begin(), ::tolower);
    return str;
}

string escapeJSON(const string& input) {
    string output;
    for (size_t i = 0; i < input.length(); i++) {
        char c = input[i];
        switch (c) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default: output += c; break;
        }
    }
    return output;
}

// URL Decode function
string urlDecode(const string& encoded) {
    string decoded;
    for (size_t i = 0; i < encoded.length(); ++i) {
        if (encoded[i] == '+') {
            decoded += ' ';
        } else if (encoded[i] == '%' && i + 2 < encoded.length()) {
            string hex = encoded.substr(i + 1, 2);
            char decodedChar = (char)strtol(hex.c_str(), NULL, 16);
            decoded += decodedChar;
            i += 2;
        } else {
            decoded += encoded[i];
        }
    }
    return decoded;
}

// =============================================================================
// SECURITY SYSTEM CLASS
// =============================================================================
class SecuritySystem {
private:
    map<int, int> failedLoginAttempts;
    map<int, time_t> accountLockouts;

public:
    struct LoginResult {
        string status;
        string message;
        string lockoutTime;
    };

    LoginResult checkAccountStatus(int accNumber) {
        LoginResult result;
        if (accountLockouts.find(accNumber) != accountLockouts.end()) {
            time_t now = time(0);
            double secondsLeft = 300 - difftime(now, accountLockouts[accNumber]);
            if (secondsLeft > 0) {
                int mins = (int)secondsLeft / 60;
                int secs = (int)secondsLeft % 60;
                result.status = "LOCKED";
                result.message = "Account locked due to multiple failed attempts";
                char lockTime[50];
                sprintf(lockTime, "%dm %ds", mins, secs);
                result.lockoutTime = string(lockTime);
                return result;
            } else {
                accountLockouts.erase(accNumber);
                failedLoginAttempts[accNumber] = 0;
            }
        }
        result.status = "ACTIVE";
        result.message = "";
        result.lockoutTime = "";
        return result;
    }

    LoginResult recordFailedLogin(int accNumber) {
        LoginResult result;
        failedLoginAttempts[accNumber]++;
        if (failedLoginAttempts[accNumber] >= 3) {
            accountLockouts[accNumber] = time(0);
            result = checkAccountStatus(accNumber);
            result.message = "Account locked for 5 minutes. " + result.lockoutTime + " remaining";
        } else {
            result.status = "FAILED";
            char msg[100];
            sprintf(msg, "Invalid PIN. Attempts remaining: %d", 3 - failedLoginAttempts[accNumber]);
            result.message = string(msg);
        }
        return result;
    }

    void resetLoginAttempts(int accNumber) {
        failedLoginAttempts[accNumber] = 0;
        accountLockouts.erase(accNumber);
    }

    string generateOTP() {
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dis(100000, 999999);
        char otp[20];
        sprintf(otp, "%d", dis(gen));
        return string(otp);
    }
};

// =============================================================================
// FINANCIAL ENGINE CLASS
// =============================================================================
class FinancialEngine {
private:
    map<string, map<string, double> > feeStructure;
    map<string, vector<string> > categoryKeywords;
    map<string, string> cardPrefixes;

public:
    FinancialEngine() {
        // Initialize fee structure
        feeStructure["Savings"]["withdraw"] = 0.01;
        feeStructure["Savings"]["transfer"] = 0.005;
        feeStructure["Savings"]["deposit"] = 0.0;
        feeStructure["Current"]["withdraw"] = 0.005;
        feeStructure["Current"]["transfer"] = 0.002;
        feeStructure["Current"]["deposit"] = 0.0;
        feeStructure["Premium"]["withdraw"] = 0.0;
        feeStructure["Premium"]["transfer"] = 0.0;
        feeStructure["Premium"]["deposit"] = 0.0;

        // Initialize categories
        categoryKeywords["Food & Dining"].push_back("restaurant");
        categoryKeywords["Food & Dining"].push_back("cafe");
        categoryKeywords["Food & Dining"].push_back("food");
        categoryKeywords["Food & Dining"].push_back("pizza");
        categoryKeywords["Shopping"].push_back("mall");
        categoryKeywords["Shopping"].push_back("store");
        categoryKeywords["Shopping"].push_back("shop");
        categoryKeywords["Bills & Utilities"].push_back("bill");
        categoryKeywords["Bills & Utilities"].push_back("electric");
        categoryKeywords["Bills & Utilities"].push_back("water");
        categoryKeywords["Entertainment"].push_back("movie");
        categoryKeywords["Entertainment"].push_back("netflix");
        categoryKeywords["Entertainment"].push_back("game");
        categoryKeywords["Transportation"].push_back("fuel");
        categoryKeywords["Transportation"].push_back("petrol");
        categoryKeywords["Transportation"].push_back("uber");
        categoryKeywords["Healthcare"].push_back("hospital");
        categoryKeywords["Healthcare"].push_back("doctor");
        categoryKeywords["Healthcare"].push_back("medical");

        // Card prefixes
        cardPrefixes["Savings"] = "4532";
        cardPrefixes["Current"] = "5512";
        cardPrefixes["Premium"] = "3789";
    }

    double calculateFee(string accountType, string transactionType, double amount) {
        if (feeStructure.find(accountType) == feeStructure.end()) {
            accountType = "Savings";
        }
        map<string, double>& fees = feeStructure[accountType];
        if (fees.find(transactionType) == fees.end()) {
            return 0.0;
        }
        double feeRate = fees[transactionType];
        double fee = amount * feeRate;
        if (accountType == "Savings") {
            if (transactionType == "withdraw" && fee > 100) fee = 100;
            if (transactionType == "transfer" && fee > 50) fee = 50;
        } else if (accountType == "Current") {
            if (transactionType == "withdraw" && fee > 50) fee = 50;
            if (transactionType == "transfer" && fee > 25) fee = 25;
        }
        return round(fee * 100) / 100;
    }

    string generateReceipt(int accNumber, string customerName, string transactionType,
                           double amount, double fee, double finalBalance) {
        string receipt = "================================\n";
        receipt += "       DIGITALBANK RECEIPT\n";
        receipt += "================================\n";
        receipt += "Date: " + getCurrentDateTime() + "\n";
        char receiptNo[50];
        sprintf(receiptNo, "Receipt No: %d\n", rand() % 900000 + 100000);
        receipt += string(receiptNo);
        receipt += "--------------------------------\n";
        receipt += "Account No: " + intToString(accNumber) + "\n";
        receipt += "Customer: " + customerName + "\n";
        receipt += "Transaction: " + transactionType + "\n";
        receipt += "--------------------------------\n";
        receipt += "Amount:        $" + doubleToString(amount) + "\n";
        receipt += "Fee:           $" + doubleToString(fee) + "\n";
        receipt += "--------------------------------\n";
        receipt += "Total:         $" + doubleToString(amount + fee) + "\n";
        receipt += "New Balance:   $" + doubleToString(finalBalance) + "\n";
        receipt += "================================\n";
        receipt += "Thank you for banking with us!\n";
        receipt += "================================\n";
        return receipt;
    }

    string categorizeTransaction(string description) {
        string lowerDesc = toLower(description);
        for (map<string, vector<string> >::iterator it = categoryKeywords.begin();
             it != categoryKeywords.end(); ++it) {
            for (size_t i = 0; i < it->second.size(); i++) {
                if (lowerDesc.find(it->second[i]) != string::npos) {
                    return it->first;
                }
            }
        }
        return "Other";
    }

    double calculateEMI(double principal, double annualRate, int tenureMonths) {
        double monthlyRate = annualRate / 12 / 100;
        double emi = (principal * monthlyRate * pow(1 + monthlyRate, tenureMonths)) /
                     (pow(1 + monthlyRate, tenureMonths) - 1);
        return round(emi * 100) / 100;
    }

    string generateAmortizationSchedule(double principal, double annualRate, int tenureMonths) {
        string schedule = "Loan Amortization Schedule\n";
        schedule += "===============================\n";
        schedule += "Principal: $" + doubleToString(principal) + "\n";
        schedule += "Interest Rate: " + doubleToString(annualRate) + "% p.a.\n";
        schedule += "Tenure: " + intToString(tenureMonths) + " months\n";
        schedule += "===============================\n\n";
        double balance = principal;
        double monthlyRate = annualRate / 12 / 100;
        double emi = calculateEMI(principal, annualRate, tenureMonths);
        double totalInterest = 0;
        schedule += "Month | Principal | Interest | Balance\n";
        schedule += "------|-----------|----------|--------\n";
        for (int month = 1; month <= tenureMonths; month++) {
            double interest = balance * monthlyRate;
            double principalPaid = emi - interest;
            balance -= principalPaid;
            totalInterest += interest;
            if (balance < 0) balance = 0;
            char row[100];
            sprintf(row, "%5d | %9.2f | %8.2f | %7.2f\n",
                    month, principalPaid, interest, balance);
            schedule += row;
        }
        schedule += "\n===============================\n";
        schedule += "EMI: $" + doubleToString(emi) + "\n";
        schedule += "Total Interest: $" + doubleToString(totalInterest) + "\n";
        schedule += "Total Payment: $" + doubleToString(principal + totalInterest) + "\n";
        return schedule;
    }

    string generateVirtualCard(int accNumber, string accountType) {
        string prefix = "4532";
        if (cardPrefixes.find(accountType) != cardPrefixes.end()) {
            prefix = cardPrefixes[accountType];
        }
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dis(10000000, 99999999);
        char randomDigits[20];
        sprintf(randomDigits, "%d", dis(gen));
        char accStr[20];
        sprintf(accStr, "%d", accNumber);
        string accNumStr = string(accStr);
        string cardNumber = prefix + accNumStr.substr(0, min(size_t(4), accNumStr.length())) +
                            string(randomDigits);
        if (cardNumber.length() >= 16) {
            string formatted = cardNumber.substr(0, 4) + " " +
                               cardNumber.substr(4, 4) + " " +
                               cardNumber.substr(8, 4) + " " +
                               cardNumber.substr(12, 4);
            return formatted;
        }
        return cardNumber;
    }

    string generateQRCode(int fromAcc, int toAcc, double amount, string description) {
        string qrData = "DIGITALBANK|TRANSFER|" + intToString(fromAcc) + "|" +
                        intToString(toAcc) + "|" + doubleToString(amount) + "|" +
                        description + "|" + getCurrentDateTime();
        return qrData;
    }

    map<string, string> parseQRCode(string qrData) {
        map<string, string> result;
        vector<string> parts;
        stringstream ss(qrData);
        string part;
        while (getline(ss, part, '|')) {
            parts.push_back(part);
        }
        if (parts.size() >= 6) {
            result["type"] = parts[1];
            result["fromAcc"] = parts[2];
            result["toAcc"] = parts[3];
            result["amount"] = parts[4];
            result["description"] = parts[5];
            if (parts.size() > 6) result["timestamp"] = parts[6];
        }
        return result;
    }
};

// =============================================================================
// TRANSACTION STACK CLASS
// =============================================================================
struct TransactionNode {
    string type;
    double amount;
    string timestamp;
    string description;
    string category;
    double fee;
    TransactionNode* next;
    TransactionNode() : amount(0), fee(0), next(NULL) {}
};

class TransactionStack {
private:
    TransactionNode* top;

public:
    TransactionStack() { top = NULL; }
    ~TransactionStack() {
        clearStack();
    }

    void push(string t, double a, string desc = "", string cat = "", double f = 0.0) {
        TransactionNode* newNode = new TransactionNode;
        newNode->type = t;
        newNode->amount = a;
        newNode->timestamp = getCurrentDateTime();
        newNode->description = desc;
        newNode->category = cat;
        newNode->fee = f;
        newNode->next = top;
        top = newNode;
    }

    string getLast5JSON() {
        string json = "[";
        TransactionNode* current = top;
        int count = 0;
        while (current != NULL && count < 5) {
            if (count > 0) json += ",";
            json += "{";
            json += "\"type\":\"" + current->type + "\",";
            json += "\"amount\":" + doubleToString(current->amount) + ",";
            json += "\"timestamp\":\"" + current->timestamp + "\",";
            json += "\"description\":\"" + escapeJSON(current->description) + "\",";
            json += "\"category\":\"" + current->category + "\",";
            json += "\"fee\":" + doubleToString(current->fee);
            json += "}";
            current = current->next;
            count++;
        }
        json += "]";
        return json;
    }

    string getAllJSON() {
        string json = "[";
        TransactionNode* current = top;
        bool first = true;
        while (current != NULL) {
            if (!first) json += ",";
            first = false;
            json += "{";
            json += "\"type\":\"" + current->type + "\",";
            json += "\"amount\":" + doubleToString(current->amount) + ",";
            json += "\"timestamp\":\"" + current->timestamp + "\",";
            json += "\"description\":\"" + escapeJSON(current->description) + "\",";
            json += "\"category\":\"" + current->category + "\",";
            json += "\"fee\":" + doubleToString(current->fee);
            json += "}";
            current = current->next;
        }
        json += "]";
        return json;
    }

    string getSpendingAnalytics() {
        map<string, double> categoryTotals;
        double totalSpent = 0;
        TransactionNode* current = top;
        while (current != NULL) {
            if (current->type == "Withdraw" || current->type == "Transfer Out") {
                string category = current->category;
                if (category.empty()) {
                    FinancialEngine fe;
                    category = fe.categorizeTransaction(current->description);
                }
                categoryTotals[category] += current->amount;
                totalSpent += current->amount;
            }
            current = current->next;
        }
        if (categoryTotals.empty()) {
            return "{\"analytics\":["
                   "{\"category\":\"Food & Dining\",\"amount\":1250.00,\"percentage\":35.00},"
                   "{\"category\":\"Shopping\",\"amount\":890.00,\"percentage\":25.00},"
                   "{\"category\":\"Entertainment\",\"amount\":620.00,\"percentage\":17.00},"
                   "{\"category\":\"Bills & Utilities\",\"amount\":450.00,\"percentage\":13.00},"
                   "{\"category\":\"Transportation\",\"amount\":240.00,\"percentage\":7.00},"
                   "{\"category\":\"Other\",\"amount\":150.00,\"percentage\":3.00}"
                   "],\"totalSpent\":3600.00}";
        }
        string json = "{\"analytics\":[";
        bool first = true;
        for (map<string, double>::iterator it = categoryTotals.begin();
             it != categoryTotals.end(); ++it) {
            if (!first) json += ",";
            first = false;
            json += "{";
            json += "\"category\":\"" + it->first + "\",";
            json += "\"amount\":" + doubleToString(it->second) + ",";
            if (totalSpent > 0) {
                json += "\"percentage\":" + doubleToString((it->second / totalSpent) * 100);
            } else {
                json += "\"percentage\":0";
            }
            json += "}";
        }
        json += "],\"totalSpent\":" + doubleToString(totalSpent) + "}";
        return json;
    }

    void clearStack() {
        while (top != NULL) {
            TransactionNode* temp = top;
            top = top->next;
            delete temp;
        }
    }

    double getTodayWithdrawalTotal() {
        string today = getCurrentDate();
        double total = 0.0;
        TransactionNode* current = top;
        while (current != NULL) {
            if (current->timestamp.substr(0, 10) == today &&
                (current->type == "Withdraw" || current->type == "Transfer Out")) {
                total += current->amount;
            }
            current = current->next;
        }
        return total;
    }

    int getTotalTransactions() {
        int count = 0;
        TransactionNode* current = top;
        while (current != NULL) {
            count++;
            current = current->next;
        }
        return count;
    }
};

// =============================================================================
// ACCOUNT STRUCTURE
// =============================================================================
struct AccountNode {
    int accNumber;
    string name;
    string phone;
    string address;
    string pin;
    string accountType;
    double balance;
    string createdDate;
    string virtualCard;
    TransactionStack history;
    AccountNode* next;
    AccountNode() : accNumber(0), balance(0), next(NULL) {}
};

// =============================================================================
// ENHANCED BANK SYSTEM CLASS
// =============================================================================
class EnhancedBankSystem {
private:
    AccountNode* head;
    int nextID;
    SecuritySystem security;
    FinancialEngine finance;

    void createDummyAccounts() {
        vector<string> cities;
        cities.push_back("Karachi");
        cities.push_back("Lahore");
        cities.push_back("Islamabad");
        cities.push_back("Rawalpindi");
        cities.push_back("Faisalabad");
        cities.push_back("Multan");
        cities.push_back("Peshawar");
        cities.push_back("Quetta");
        cities.push_back("Sialkot");
        cities.push_back("Gujranwala");
        cities.push_back("Hyderabad");
        cities.push_back("Sukkur");

        vector<string> firstNames;
        firstNames.push_back("Ali");
        firstNames.push_back("Ahmed");
        firstNames.push_back("Hassan");
        firstNames.push_back("Usman");
        firstNames.push_back("Bilal");
        firstNames.push_back("Farhan");
        firstNames.push_back("Kamran");
        firstNames.push_back("Nadeem");
        firstNames.push_back("Rizwan");
        firstNames.push_back("Salman");
        firstNames.push_back("Zubair");
        firstNames.push_back("Asad");
        firstNames.push_back("Faisal");
        firstNames.push_back("Imran");
        firstNames.push_back("Junaid");
        firstNames.push_back("Kashif");
        firstNames.push_back("Majid");
        firstNames.push_back("Nasir");
        firstNames.push_back("Omer");
        firstNames.push_back("Qasim");

        vector<string> lastNames;
        lastNames.push_back("Khan");
        lastNames.push_back("Ahmed");
        lastNames.push_back("Ali");
        lastNames.push_back("Raza");
        lastNames.push_back("Shah");
        lastNames.push_back("Malik");
        lastNames.push_back("Hussain");
        lastNames.push_back("Abbas");
        lastNames.push_back("Naqvi");
        lastNames.push_back("Zaidi");
        lastNames.push_back("Rizvi");
        lastNames.push_back("Jafri");
        lastNames.push_back("Bukhari");
        lastNames.push_back("Qureshi");
        lastNames.push_back("Sheikh");

        vector<string> accountTypes;
        accountTypes.push_back("Savings");
        accountTypes.push_back("Savings");
        accountTypes.push_back("Savings");
        accountTypes.push_back("Current");
        accountTypes.push_back("Premium");

        AccountNode* temp = head;
        while (temp) {
            AccountNode* toDelete = temp;
            temp = temp->next;
            delete toDelete;
        }
        head = NULL;
        nextID = 1001;

        cout << "\nCreating 25 demo accounts (1001-1025)..." << endl;
        for (int i = 0; i < 25; i++) {
            AccountNode* newAccount = new AccountNode;
            newAccount->accNumber = nextID++;
            newAccount->name = firstNames[rand() % firstNames.size()] + " " +
                               lastNames[rand() % lastNames.size()];
            char phone[50];
            sprintf(phone, "0300-%d", 1000000 + rand() % 9000000);
            newAccount->phone = string(phone);
            char address[200];
            sprintf(address, "House %d, Street %d, %s",
                    rand() % 100 + 1, rand() % 50 + 1,
                    cities[rand() % cities.size()].c_str());
            newAccount->address = string(address);
            newAccount->pin = "1234";
            newAccount->accountType = accountTypes[rand() % accountTypes.size()];
            newAccount->balance = 5000 + (rand() % 145000) + (rand() % 100) / 100.0;
            newAccount->createdDate = getCurrentDate();
            newAccount->virtualCard = finance.generateVirtualCard(newAccount->accNumber,
                                                                  newAccount->accountType);
            string category = finance.categorizeTransaction("Account Opening");
            newAccount->history.push("Account Opened", newAccount->balance,
                                     "Initial deposit", category, 0);
            addDemoTransactions(newAccount);
            newAccount->next = NULL;
            if (head == NULL) {
                head = newAccount;
            } else {
                temp = head;
                while (temp->next) temp = temp->next;
                temp->next = newAccount;
            }
        }
        temp = head;
        while (temp) {
            if (temp->balance < MIN_BALANCE) {
                temp->balance = MIN_BALANCE;
            }
            temp = temp->next;
        }
        cout << "Successfully created 25 demo accounts (1001-1025)" << endl;
        cout << "All accounts have PIN: 1234" << endl;
    }

    void addDemoTransactions(AccountNode* acc) {
        if (!acc) return;
        vector<pair<string, double> > demoTransactions;
        demoTransactions.push_back(make_pair("Restaurant dinner", 45.50));
        demoTransactions.push_back(make_pair("Grocery shopping", 120.75));
        demoTransactions.push_back(make_pair("Online shopping - Amazon", 89.99));
        demoTransactions.push_back(make_pair("Mobile bill payment", 29.99));
        demoTransactions.push_back(make_pair("Electricity bill", 85.25));
        demoTransactions.push_back(make_pair("Netflix subscription", 15.99));
        demoTransactions.push_back(make_pair("Movie tickets", 32.50));
        demoTransactions.push_back(make_pair("Uber ride", 18.75));
        demoTransactions.push_back(make_pair("Petrol station", 55.00));
        demoTransactions.push_back(make_pair("Pharmacy purchase", 42.30));
        demoTransactions.push_back(make_pair("Coffee shop", 8.50));
        demoTransactions.push_back(make_pair("Clothing store", 75.25));
        demoTransactions.push_back(make_pair("Internet bill", 39.99));
        demoTransactions.push_back(make_pair("Concert tickets", 120.00));
        demoTransactions.push_back(make_pair("Bus fare", 5.75));

        for (size_t i = 0; i < demoTransactions.size(); i++) {
            string category = finance.categorizeTransaction(demoTransactions[i].first);
            double fee = finance.calculateFee(acc->accountType, "withdraw", demoTransactions[i].second);
            acc->history.push("Withdraw", demoTransactions[i].second, demoTransactions[i].first, category, fee);
            if (rand() % 3 == 0) {
                double depositAmount = 100 + rand() % 500;
                string depositDesc = "Salary deposit";
                string depositCategory = finance.categorizeTransaction(depositDesc);
                acc->history.push("Deposit", depositAmount, depositDesc, depositCategory, 0);
                acc->balance += depositAmount;
            }
            if (rand() % 5 == 0) {
                double transferAmount = 50 + rand() % 200;
                string transferDesc = "Transfer to friend";
                string transferCategory = finance.categorizeTransaction(transferDesc);
                double transferFee = finance.calculateFee(acc->accountType, "transfer", transferAmount);
                acc->history.push("Transfer Out", transferAmount, transferDesc, transferCategory, transferFee);
            }
        }
    }

    AccountNode* findAccount(int accNum) {
        AccountNode* current = head;
        while (current != NULL) {
            if (current->accNumber == accNum) return current;
            current = current->next;
        }
        return NULL;
    }

    bool authenticate(int accNum, const string& pin) {
        if (!isValid4DigitPIN(pin)) return false;
        AccountNode* acc = findAccount(accNum);
        return acc && acc->pin == pin;
    }

public:
    EnhancedBankSystem() {
        head = NULL;
        nextID = 1001;
        srand(time(0));
        loadFromDB();
    }

    ~EnhancedBankSystem() {
        saveToDB();
        AccountNode* temp = head;
        while (temp) {
            AccountNode* next = temp->next;
            delete temp;
            temp = next;
        }
    }

    void saveToDB() {
        ofstream outFile(DB_FILE.c_str());
        if (!outFile) {
            cerr << "Error: Cannot save to database file" << endl;
            return;
        }
        AccountNode* temp = head;
        while (temp != NULL) {
            outFile << temp->accNumber << endl;
            outFile << temp->name << endl;
            outFile << temp->phone << endl;
            outFile << temp->address << endl;
            outFile << temp->pin << endl;
            outFile << temp->accountType << endl;
            outFile << fixed << setprecision(2) << temp->balance << endl;
            outFile << temp->createdDate << endl;
            outFile << temp->virtualCard << endl;
            temp = temp->next;
        }
        outFile.close();
    }

    void loadFromDB() {
        ifstream inFile(DB_FILE.c_str());
        if (!inFile) {
            cout << "Database not found. Creating 25 demo accounts..." << endl;
            createDummyAccounts();
            saveToDB();
            return;
        }
        head = NULL;
        nextID = 1001;
        string line;
        while (getline(inFile, line)) {
            if (line.empty()) continue;
            AccountNode* newNode = new AccountNode;
            try {
                newNode->accNumber = atoi(trim(line).c_str());
                if (newNode->accNumber >= nextID) nextID = newNode->accNumber + 1;
                getline(inFile, newNode->name);
                getline(inFile, newNode->phone);
                getline(inFile, newNode->address);
                getline(inFile, newNode->pin);
                getline(inFile, newNode->accountType);
                getline(inFile, line);
                newNode->balance = atof(trim(line).c_str());
                getline(inFile, newNode->createdDate);
                getline(inFile, newNode->virtualCard);
                newNode->next = NULL;
                if (head == NULL) {
                    head = newNode;
                } else {
                    AccountNode* temp = head;
                    while (temp->next) temp = temp->next;
                    temp->next = newNode;
                }
            } catch (...) {
                cerr << "Error loading account" << endl;
                delete newNode;
            }
        }
        inFile.close();
        if (head == NULL) {
            cout << "No accounts loaded. Creating demo accounts..." << endl;
            createDummyAccounts();
        } else {
            cout << "Database loaded successfully!" << endl;
        }
    }

    AccountNode* getAccount(int accNum) {
        return findAccount(accNum);
    }

    // ==================== SECURITY APIs ====================
    string checkAccountStatusAPI(int accNum) {
        SecuritySystem::LoginResult result = security.checkAccountStatus(accNum);
        string json = "{\"status\":\"" + result.status + "\",";
        json += "\"message\":\"" + result.message + "\",";
        json += "\"lockoutTime\":\"" + result.lockoutTime + "\"}";
        return json;
    }

    string loginAPI(int accNum, const string& pin) {
        SecuritySystem::LoginResult status = security.checkAccountStatus(accNum);
        if (status.status == "LOCKED") {
            return "{\"status\":\"error\",\"message\":\"Account locked. Try again in " + status.lockoutTime + "\"}";
        }
        if (!authenticate(accNum, pin)) {
            SecuritySystem::LoginResult result = security.recordFailedLogin(accNum);
            string json = "{\"status\":\"error\",";
            json += "\"message\":\"" + result.message + "\"}";
            if (result.status == "LOCKED") {
                json = "{\"status\":\"error\",";
                json += "\"message\":\"Account locked for 5 minutes\"}";
            }
            return json;
        }
        security.resetLoginAttempts(accNum);
        AccountNode* acc = findAccount(accNum);
        if (!acc) {
            return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        }
        string json = "{\"status\":\"success\",";
        json += "\"accNumber\":" + intToString(accNum) + ",";
        json += "\"name\":\"" + acc->name + "\",";
        json += "\"accountType\":\"" + acc->accountType + "\",";
        json += "\"balance\":" + doubleToString(acc->balance) + ",";
        json += "\"virtualCard\":\"" + acc->virtualCard + "\",";
        json += "\"message\":\"Login successful\"}";
        return json;
    }

    // ==================== TRANSACTION APIs ====================
    string depositAPI(int accNum, double amount, string description = "") {
        if (amount <= 0) {
            return "{\"status\":\"error\",\"message\":\"Amount must be positive\"}";
        }
        if (amount > SINGLE_TRANSACTION_LIMIT) {
            return "{\"status\":\"error\",\"message\":\"Single transaction limit is $25,000\"}";
        }
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        double fee = finance.calculateFee(acc->accountType, "deposit", amount);
        acc->balance += amount;
        string category = finance.categorizeTransaction(description);
        acc->history.push("Deposit", amount, description, category, fee);
        saveToDB();
        string receipt = finance.generateReceipt(accNum, acc->name, "Deposit",
                                                  amount, fee, acc->balance);
        string json = "{\"status\":\"success\",";
        json += "\"message\":\"Deposit successful\",";
        json += "\"amount\":" + doubleToString(amount) + ",";
        json += "\"fee\":" + doubleToString(fee) + ",";
        json += "\"newBalance\":" + doubleToString(acc->balance) + ",";
        json += "\"receipt\":\"" + escapeJSON(receipt) + "\"}";
        return json;
    }

    string withdrawAPI(int accNum, double amount, string description = "") {
        if (amount <= 0) {
            return "{\"status\":\"error\",\"message\":\"Amount must be positive\"}";
        }
        if (amount > SINGLE_TRANSACTION_LIMIT) {
            return "{\"status\":\"error\",\"message\":\"Single transaction limit is $25,000\"}";
        }
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        double fee = finance.calculateFee(acc->accountType, "withdraw", amount);
        double total = amount + fee;
        if (acc->balance < total) {
            return "{\"status\":\"error\",\"message\":\"Insufficient balance\"}";
        }
        double todayWithdrawals = acc->history.getTodayWithdrawalTotal();
        if (todayWithdrawals + amount > DAILY_WITHDRAW_LIMIT) {
            return "{\"status\":\"error\",\"message\":\"Daily withdrawal limit exceeded\"}";
        }
        if (acc->balance - total < MIN_BALANCE) {
            return "{\"status\":\"error\",\"message\":\"Minimum balance requirement not met\"}";
        }
        acc->balance -= total;
        string category = finance.categorizeTransaction(description);
        acc->history.push("Withdraw", amount, description, category, fee);
        saveToDB();
        string receipt = finance.generateReceipt(accNum, acc->name, "Withdrawal",
                                                  amount, fee, acc->balance);
        string json = "{\"status\":\"success\",";
        json += "\"message\":\"Withdrawal successful\",";
        json += "\"amount\":" + doubleToString(amount) + ",";
        json += "\"fee\":" + doubleToString(fee) + ",";
        json += "\"newBalance\":" + doubleToString(acc->balance) + ",";
        json += "\"receipt\":\"" + escapeJSON(receipt) + "\"}";
        return json;
    }

    string transferAPI(int fromAcc, int toAcc, double amount, string description = "") {
        if (amount <= 0) {
            return "{\"status\":\"error\",\"message\":\"Amount must be positive\"}";
        }
        if (amount > SINGLE_TRANSACTION_LIMIT) {
            return "{\"status\":\"error\",\"message\":\"Single transaction limit is $25,000\"}";
        }
        if (fromAcc == toAcc) {
            return "{\"status\":\"error\",\"message\":\"Cannot transfer to same account\"}";
        }
        AccountNode* sender = findAccount(fromAcc);
        AccountNode* receiver = findAccount(toAcc);
        if (!sender) return "{\"status\":\"error\",\"message\":\"Sender account not found\"}";
        if (!receiver) return "{\"status\":\"error\",\"message\":\"Receiver account not found\"}";
        double fee = finance.calculateFee(sender->accountType, "transfer", amount);
        double total = amount + fee;
        if (sender->balance < total) {
            return "{\"status\":\"error\",\"message\":\"Insufficient balance\"}";
        }
        if (sender->balance - total < MIN_BALANCE) {
            return "{\"status\":\"error\",\"message\":\"Minimum balance requirement not met\"}";
        }
        sender->balance -= total;
        receiver->balance += amount;
        string category = finance.categorizeTransaction(description);
        sender->history.push("Transfer Out", amount, description, category, fee);
        receiver->history.push("Transfer In", amount, "From Acc " + intToString(fromAcc),
                               category, 0);
        saveToDB();
        string receipt = finance.generateReceipt(fromAcc, sender->name, "Transfer",
                                                  amount, fee, sender->balance);
        string json = "{\"status\":\"success\",";
        json += "\"message\":\"Transfer successful\",";
        json += "\"fromAccount\":" + intToString(fromAcc) + ",";
        json += "\"toAccount\":" + intToString(toAcc) + ",";
        json += "\"amount\":" + doubleToString(amount) + ",";
        json += "\"fee\":" + doubleToString(fee) + ",";
        json += "\"newBalance\":" + doubleToString(sender->balance) + ",";
        json += "\"receiverName\":\"" + receiver->name + "\",";
        json += "\"receipt\":\"" + escapeJSON(receipt) + "\"}";
        return json;
    }

    string checkBalanceAPI(int accNum) {
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        string json = "{\"status\":\"success\",";
        json += "\"accNumber\":" + intToString(accNum) + ",";
        json += "\"name\":\"" + acc->name + "\",";
        json += "\"accountType\":\"" + acc->accountType + "\",";
        json += "\"balance\":" + doubleToString(acc->balance) + ",";
        json += "\"virtualCard\":\"" + acc->virtualCard + "\",";
        json += "\"createdDate\":\"" + acc->createdDate + "\",";
        json += "\"todayWithdrawn\":" + doubleToString(acc->history.getTodayWithdrawalTotal()) + ",";
        json += "\"dailyLimitRemaining\":" + doubleToString(DAILY_WITHDRAW_LIMIT - acc->history.getTodayWithdrawalTotal()) + ",";
        json += "\"totalTransactions\":" + intToString(acc->history.getTotalTransactions());
        json += "}";
        return json;
    }

    string getTransactionHistoryAPI(int accNum, int limit = 5) {
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        string json = "{\"status\":\"success\",";
        json += "\"accNumber\":" + intToString(accNum) + ",";
        json += "\"history\":";
        if (limit == 0 || limit >= acc->history.getTotalTransactions()) {
            json += acc->history.getAllJSON();
        } else {
            json += acc->history.getLast5JSON();
        }
        json += ",\"totalTransactions\":" + intToString(acc->history.getTotalTransactions());
        json += "}";
        return json;
    }

    string getSpendingAnalyticsAPI(int accNum) {
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        string analytics = acc->history.getSpendingAnalytics();
        string json = "{\"status\":\"success\",";
        json += "\"accNumber\":" + intToString(accNum) + ",";
        json += "\"analyticsData\":" + analytics + "}";
        return json;
    }

    string changePinAPI(int accNum, string oldPin, string newPin) {
        if (!isValid4DigitPIN(newPin)) {
            return "{\"status\":\"error\",\"message\":\"PIN must be 4 digits\"}";
        }
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        if (acc->pin != oldPin) {
            return "{\"status\":\"error\",\"message\":\"Incorrect old PIN\"}";
        }
        if (oldPin == newPin) {
            return "{\"status\":\"error\",\"message\":\"New PIN cannot be same as old PIN\"}";
        }
        acc->pin = newPin;
        saveToDB();
        return "{\"status\":\"success\",\"message\":\"PIN changed successfully\"}";
    }

    string calculateEMIAPI(double principal, double annualRate, int tenureMonths) {
        if (principal <= 0 || annualRate <= 0 || tenureMonths <= 0) {
            return "{\"status\":\"error\",\"message\":\"Invalid input parameters\"}";
        }
        double emi = finance.calculateEMI(principal, annualRate, tenureMonths);
        double totalInterest = emi * tenureMonths - principal;
        double totalAmount = principal + totalInterest;
        string schedule = finance.generateAmortizationSchedule(principal, annualRate, tenureMonths);
        string json = "{\"status\":\"success\",";
        json += "\"principal\":" + doubleToString(principal) + ",";
        json += "\"annualRate\":" + doubleToString(annualRate) + ",";
        json += "\"tenureMonths\":" + intToString(tenureMonths) + ",";
        json += "\"emi\":" + doubleToString(emi) + ",";
        json += "\"totalInterest\":" + doubleToString(totalInterest) + ",";
        json += "\"totalAmount\":" + doubleToString(totalAmount) + ",";
        json += "\"schedule\":\"" + escapeJSON(schedule) + "\"}";
        return json;
    }

    string generateVirtualCardAPI(int accNum) {
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        acc->virtualCard = finance.generateVirtualCard(accNum, acc->accountType);
        saveToDB();
        string json = "{\"status\":\"success\",\"message\":\"Virtual card generated\",";
        json += "\"virtualCard\":\"" + acc->virtualCard + "\"}";
        return json;
    }

    string generateQRCodeAPI(int fromAcc, int toAcc, double amount, string description) {
        if (amount <= 0) {
            return "{\"status\":\"error\",\"message\":\"Amount must be positive\"}";
        }
        AccountNode* sender = findAccount(fromAcc);
        AccountNode* receiver = findAccount(toAcc);
        if (!sender) return "{\"status\":\"error\",\"message\":\"Sender account not found\"}";
        if (!receiver) return "{\"status\":\"error\",\"message\":\"Receiver account not found\"}";
        string qrCode = finance.generateQRCode(fromAcc, toAcc, amount, description);
        string json = "{\"status\":\"success\",";
        json += "\"qrCode\":\"" + qrCode + "\",";
        json += "\"fromAccount\":" + intToString(fromAcc) + ",";
        json += "\"toAccount\":" + intToString(toAcc) + ",";
        json += "\"amount\":" + doubleToString(amount) + ",";
        json += "\"description\":\"" + escapeJSON(description) + "\",";
        json += "\"receiverName\":\"" + receiver->name + "\"}";
        return json;
    }

    string parseQRCodeAPI(string qrCode) {
        map<string, string> parsed = finance.parseQRCode(qrCode);
        if (parsed.empty()) {
            return "{\"status\":\"error\",\"message\":\"Invalid QR code\"}";
        }
        string json = "{\"status\":\"success\",";
        bool first = true;
        for (map<string, string>::iterator it = parsed.begin(); it != parsed.end(); ++it) {
            if (!first) json += ",";
            first = false;
            json += "\"" + it->first + "\":\"" + escapeJSON(it->second) + "\"";
        }
        json += "}";
        return json;
    }

    // ==================== NEW APIs ====================
    string updateAccountInfoAPI(int accNum, string pin, string phone, string address) {
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        if (acc->pin != pin) return "{\"status\":\"error\",\"message\":\"Invalid PIN\"}";
        acc->phone = phone;
        acc->address = address;
        saveToDB();
        return "{\"status\":\"success\",\"message\":\"Account information updated\"}";
    }

    string deleteAccountAPI(int accNum, string pin) {
        AccountNode* current = head;
        AccountNode* prev = NULL;
        while (current != NULL) {
            if (current->accNumber == accNum) {
                if (current->pin != pin) {
                    return "{\"status\":\"error\",\"message\":\"Invalid PIN\"}";
                }
                if (current->balance > 0) {
                    return "{\"status\":\"error\",\"message\":\"Account has balance. Withdraw first.\"}";
                }
                if (prev == NULL) {
                    head = current->next;
                } else {
                    prev->next = current->next;
                }
                delete current;
                saveToDB();
                return "{\"status\":\"success\",\"message\":\"Account deleted successfully\"}";
            }
            prev = current;
            current = current->next;
        }
        return "{\"status\":\"error\",\"message\":\"Account not found\"}";
    }

    string getCardDetailsAPI(int accNum, string pin) {
        AccountNode* acc = findAccount(accNum);
        if (!acc) return "{\"status\":\"error\",\"message\":\"Account not found\"}";
        if (acc->pin != pin) return "{\"status\":\"error\",\"message\":\"Invalid PIN\"}";
        string json = "{\"status\":\"success\",";
        json += "\"cardNumber\":\"" + acc->virtualCard + "\",";
        json += "\"cvv\":\"123\",";
        json += "\"expiry\":\"12/28\",";
        json += "\"cardholder\":\"" + acc->name + "\"}";
        return json;
    }

    // ==================== ADMIN APIs ====================
    string adminLoginAPI(string password) {
        if (password != ADMIN_PASSWORD) {
            return "{\"status\":\"error\",\"message\":\"Incorrect admin password\"}";
        }
        return "{\"status\":\"success\",\"message\":\"Admin login successful\"}";
    }

    string getAllAccountsAPI() {
        string json = "{\"status\":\"success\",\"accounts\":[";
        AccountNode* temp = head;
        bool first = true;
        int totalAccounts = 0;
        double totalBalance = 0;
        while (temp != NULL) {
            if (!first) json += ",";
            first = false;
            json += "{";
            json += "\"accNumber\":" + intToString(temp->accNumber) + ",";
            json += "\"name\":\"" + temp->name + "\",";
            json += "\"phone\":\"" + temp->phone + "\",";
            json += "\"address\":\"" + temp->address + "\",";
            json += "\"accountType\":\"" + temp->accountType + "\",";
            json += "\"balance\":" + doubleToString(temp->balance) + ",";
            json += "\"createdDate\":\"" + temp->createdDate + "\",";
            json += "\"virtualCard\":\"" + temp->virtualCard + "\"";
            json += "}";
            totalAccounts++;
            totalBalance += temp->balance;
            temp = temp->next;
        }
        json += "],\"totalAccounts\":" + intToString(totalAccounts) + ",";
        json += "\"totalBalance\":" + doubleToString(totalBalance) + "}";
        return json;
    }

    string createAccountAPI(string name, string phone, string address,
                            string pin, string accountType) {
        if (!isValid4DigitPIN(pin)) {
            return "{\"status\":\"error\",\"message\":\"PIN must be 4 digits\"}";
        }
        if (name.empty() || phone.empty() || address.empty()) {
            return "{\"status\":\"error\",\"message\":\"All fields are required\"}";
        }
        AccountNode* newAccount = new AccountNode;
        newAccount->accNumber = nextID++;
        newAccount->name = name;
        newAccount->phone = phone;
        newAccount->address = address;
        newAccount->pin = pin;
        newAccount->accountType = accountType;
        newAccount->balance = MIN_BALANCE;
        newAccount->createdDate = getCurrentDate();
        newAccount->virtualCard = finance.generateVirtualCard(newAccount->accNumber, accountType);
        newAccount->history.push("Account Opened", MIN_BALANCE,
                                 "Initial deposit", "Account Opening", 0);
        newAccount->next = NULL;
        if (head == NULL) {
            head = newAccount;
        } else {
            AccountNode* temp = head;
            while (temp->next) temp = temp->next;
            temp->next = newAccount;
        }
        saveToDB();
        string json = "{\"status\":\"success\",";
        json += "\"message\":\"Account created successfully\",";
        json += "\"accNumber\":" + intToString(newAccount->accNumber) + ",";
        json += "\"name\":\"" + newAccount->name + "\",";
        json += "\"accountType\":\"" + newAccount->accountType + "\",";
        json += "\"balance\":" + doubleToString(newAccount->balance) + ",";
        json += "\"virtualCard\":\"" + newAccount->virtualCard + "\"}";
        return json;
    }

    string deleteAccountAPI(int accNum) {
        AccountNode* current = head;
        AccountNode* prev = NULL;
        while (current != NULL) {
            if (current->accNumber == accNum) {
                if (current->balance > 0) {
                    return "{\"status\":\"error\",\"message\":\"Account has balance. Withdraw first.\"}";
                }
                if (prev == NULL) {
                    head = current->next;
                } else {
                    prev->next = current->next;
                }
                delete current;
                saveToDB();
                return "{\"status\":\"success\",\"message\":\"Account deleted successfully\"}";
            }
            prev = current;
            current = current->next;
        }
        return "{\"status\":\"error\",\"message\":\"Account not found\"}";
    }

    string searchAccountsAPI(string searchTerm) {
        string json = "{\"status\":\"success\",\"accounts\":[";
        AccountNode* temp = head;
        bool first = true;
        int found = 0;
        while (temp != NULL) {
            string lowerSearch = toLower(searchTerm);
            string lowerName = toLower(temp->name);
            char accNumStr[20];
            sprintf(accNumStr, "%d", temp->accNumber);
            string lowerPhone = toLower(temp->phone);
            if (lowerName.find(lowerSearch) != string::npos ||
                string(accNumStr).find(searchTerm) != string::npos ||
                lowerPhone.find(lowerSearch) != string::npos) {
                if (!first) json += ",";
                first = false;
                json += "{";
                json += "\"accNumber\":" + intToString(temp->accNumber) + ",";
                json += "\"name\":\"" + temp->name + "\",";
                json += "\"phone\":\"" + temp->phone + "\",";
                json += "\"accountType\":\"" + temp->accountType + "\",";
                json += "\"balance\":" + doubleToString(temp->balance);
                json += "}";
                found++;
            }
            temp = temp->next;
        }
        json += "],\"found\":" + intToString(found) + "}";
        return json;
    }

    string getSystemStatsAPI() {
        int totalAccounts = 0;
        double totalBalance = 0;
        map<string, int> accountTypeCount;
        map<string, double> accountTypeBalance;
        AccountNode* temp = head;
        while (temp != NULL) {
            totalAccounts++;
            totalBalance += temp->balance;
            accountTypeCount[temp->accountType]++;
            accountTypeBalance[temp->accountType] += temp->balance;
            temp = temp->next;
        }
        string json = "{\"status\":\"success\",";
        json += "\"totalAccounts\":" + intToString(totalAccounts) + ",";
        json += "\"totalBalance\":" + doubleToString(totalBalance) + ",";
        json += "\"avgBalance\":" + (totalAccounts > 0 ?
                                     doubleToString(totalBalance / totalAccounts) : "0") + ",";
        json += "\"accountTypes\":{";
        bool first = true;
        for (map<string, int>::iterator it = accountTypeCount.begin();
             it != accountTypeCount.end(); ++it) {
            if (!first) json += ",";
            first = false;
            json += "\"" + it->first + "\":" + intToString(it->second);
        }
        json += "}}";
        return json;
    }

    string createDemoAccountsAPI() {
        createDummyAccounts();
        saveToDB();
        string json = "{\"status\":\"success\",\"message\":\"25 demo accounts created (1001-1025)\",";
        json += "\"pin\":\"1234\"}";
        return json;
    }
};

// =============================================================================
// HTTP SERVER HANDLER CLASS
// =============================================================================
class HttpServer {
private:
    EnhancedBankSystem bankSystem;
    int serverPort;

public:
    HttpServer(int port) : serverPort(port) {}

    string parseRequest(const string& request) {
        string method, path, body;
        size_t methodEnd = request.find(' ');
        if (methodEnd == string::npos) {
            return createHttpResponse("{\"status\":\"error\",\"message\":\"Invalid request\"}");
        }
        method = request.substr(0, methodEnd);
        size_t pathStart = methodEnd + 1;
        size_t pathEnd = request.find(' ', pathStart);
        if (pathEnd == string::npos) {
            return createHttpResponse("{\"status\":\"error\",\"message\":\"Invalid request\"}");
        }
        path = request.substr(pathStart, pathEnd - pathStart);

        // Parse POST body (URL-encoded form data)
        if (method == "POST") {
            size_t bodyStart = request.find("\r\n\r\n");
            if (bodyStart != string::npos) {
                body = request.substr(bodyStart + 4);
            }
        }

        map<string, string> params;

        // Parse GET query parameters
        if (method == "GET") {
            size_t qmark = path.find('?');
            if (qmark != string::npos) {
                string query = path.substr(qmark + 1);
                path = path.substr(0, qmark);
                stringstream ss(query);
                string pair;
                while (getline(ss, pair, '&')) {
                    size_t eq = pair.find('=');
                    if (eq != string::npos) {
                        string key = pair.substr(0, eq);
                        string value = urlDecode(pair.substr(eq + 1));
                        params[key] = value;
                    }
                }
            }
        }

        // Parse POST form data (application/x-www-form-urlencoded)
        if (method == "POST" && !body.empty()) {
            stringstream ss(body);
            string pair;
            while (getline(ss, pair, '&')) {
                size_t eq = pair.find('=');
                if (eq != string::npos) {
                    string key = pair.substr(0, eq);
                    string value = urlDecode(pair.substr(eq + 1));
                    params[key] = value;
                }
            }
        }

        return routeRequest(path, method, params);
    }

    string routeRequest(const string& path, const string& method,
                        map<string, string>& params) {
        string response;
        try {
            if (path == "/" || path == "/index.html") {
                return serveFrontend();
            }
            // ==================== CORE BANKING APIs ====================
            else if (path == "/api/login" && method == "POST") {
                if (params.count("accNum") && params.count("pin")) {
                    int accNum = atoi(params["accNum"].c_str());
                    string pin = params["pin"];
                    response = bankSystem.loginAPI(accNum, pin);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/balance" && method == "GET") {
                if (params.count("accNumber")) {
                    int accNum = atoi(params["accNumber"].c_str());
                    response = bankSystem.checkBalanceAPI(accNum);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing account number\"}";
                }
            }
            else if (path == "/api/deposit" && method == "POST") {
                if (params.count("accNum") && params.count("amount")) {
                    int accNum = atoi(params["accNum"].c_str());
                    double amount = atof(params["amount"].c_str());
                    string desc = params.count("description") ? params["description"] : "";
                    response = bankSystem.depositAPI(accNum, amount, desc);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/withdraw" && method == "POST") {
                if (params.count("accNum") && params.count("amount") && params.count("pin")) {
                    int accNum = atoi(params["accNum"].c_str());
                    double amount = atof(params["amount"].c_str());
                    string pin = params["pin"];
                    string desc = params.count("description") ? params["description"] : "";
                    response = bankSystem.withdrawAPI(accNum, amount, desc);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/transfer" && method == "POST") {
                if (params.count("fromAcc") && params.count("toAcc") && params.count("amount") && params.count("pin")) {
                    int fromAcc = atoi(params["fromAcc"].c_str());
                    int toAcc = atoi(params["toAcc"].c_str());
                    double amount = atof(params["amount"].c_str());
                    string pin = params["pin"];
                    string desc = params.count("description") ? params["description"] : "";
                    response = bankSystem.transferAPI(fromAcc, toAcc, amount, desc);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/transactions" && method == "GET") {
                if (params.count("accNumber")) {
                    int accNum = atoi(params["accNumber"].c_str());
                    int limit = params.count("limit") ? atoi(params["limit"].c_str()) : 5;
                    response = bankSystem.getTransactionHistoryAPI(accNum, limit);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing account number\"}";
                }
            }
            else if (path == "/api/analytics/spending" && method == "POST") {
                if (params.count("accNum")) {
                    int accNum = atoi(params["accNum"].c_str());
                    response = bankSystem.getSpendingAnalyticsAPI(accNum);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing account number\"}";
                }
            }
            // ==================== NEW ENDPOINTS ====================
            else if (path.find("/api/account/") == 0 && method == "GET") {
                string accStr = path.substr(13);
                int accNum = atoi(accStr.c_str());
                response = bankSystem.checkBalanceAPI(accNum);
            }
            else if (path.find("/api/history/") == 0 && method == "GET") {
                string accStr = path.substr(13);
                int accNum = atoi(accStr.c_str());
                response = bankSystem.getTransactionHistoryAPI(accNum, 0);
            }
            else if (path == "/api/loan/calculate" && method == "POST") {
                if (params.count("principal") && params.count("rate") && params.count("tenure")) {
                    double principal = atof(params["principal"].c_str());
                    double rate = atof(params["rate"].c_str());
                    int tenure = atoi(params["tenure"].c_str());
                    response = bankSystem.calculateEMIAPI(principal, rate, tenure);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
             else if (path == "/api/qr/pay" && method == "POST") {
    if (params.count("fromAcc") && params.count("pin") && params.count("qrData")) {
        string qrData = params["qrData"];
        
        // Parse QR code manually (format: DIGITALBANK|TRANSFER|from|to|amount|desc|timestamp)
        vector<string> parts;
        stringstream ss(qrData);
        string part;
        while (getline(ss, part, '|')) {
            parts.push_back(part);
        }
        
        if (parts.size() >= 6 && parts[0] == "DIGITALBANK" && parts[1] == "TRANSFER") {
            int fromAcc = atoi(params["fromAcc"].c_str());
            int toAcc = atoi(parts[3].c_str());  // parts[2]=from, parts[3]=to
            double amount = atof(parts[4].c_str());
            string desc = parts.size() > 5 ? parts[5] : "QR Payment";
            
            // Execute transfer
            response = bankSystem.transferAPI(fromAcc, toAcc, amount, desc);
        } else {
            response = "{\"status\":\"error\",\"message\":\"Invalid QR code format\"}";
        }
    } else {
        response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
    }
}
            else if (path == "/api/qr/generate" && method == "POST") {
                if (params.count("fromAcc") && params.count("toAcc") && params.count("amount") && params.count("description")) {
                    int fromAcc = atoi(params["fromAcc"].c_str());
                    int toAcc = atoi(params["toAcc"].c_str());
                    double amount = atof(params["amount"].c_str());
                    string desc = params["description"];
                    response = bankSystem.generateQRCodeAPI(fromAcc, toAcc, amount, desc);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/card/get" && method == "POST") {
                if (params.count("accNum") && params.count("pin")) {
                    int accNum = atoi(params["accNum"].c_str());
                    string pin = params["pin"];
                    response = bankSystem.getCardDetailsAPI(accNum, pin);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/card/generate" && method == "POST") {
                if (params.count("accNum") && params.count("pin")) {
                    int accNum = atoi(params["accNum"].c_str());
                    string pin = params["pin"];
                    response = bankSystem.generateVirtualCardAPI(accNum);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/update" && method == "POST") {
                if (params.count("accNum") && params.count("pin") && params.count("phone") && params.count("address")) {
                    int accNum = atoi(params["accNum"].c_str());
                    string pin = params["pin"];
                    string phone = params["phone"];
                    string address = params["address"];
                    response = bankSystem.updateAccountInfoAPI(accNum, pin, phone, address);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/delete" && method == "POST") {
                if (params.count("accNum") && params.count("pin")) {
                    int accNum = atoi(params["accNum"].c_str());
                    string pin = params["pin"];
                    response = bankSystem.deleteAccountAPI(accNum, pin);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            // ==================== ADMIN APIs ====================
            else if (path == "/api/admin/login" && method == "POST") {
                if (params.count("password")) {
                    string password = params["password"];
                    response = bankSystem.adminLoginAPI(password);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing password\"}";
                }
            }
            else if (path == "/api/admin/accounts" && method == "GET") {
                response = bankSystem.getAllAccountsAPI();
            }
            else if (path == "/api/admin/stats" && method == "GET") {
                response = bankSystem.getSystemStatsAPI();
            }
            else if (path == "/api/admin/create" && method == "POST") {
                if (params.count("name") && params.count("phone") && params.count("address") &&
                    params.count("pin") && params.count("accountType")) {
                    string name = params["name"];
                    string phone = params["phone"];
                    string address = params["address"];
                    string pin = params["pin"];
                    string accType = params["accountType"];
                    response = bankSystem.createAccountAPI(name, phone, address, pin, accType);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing parameters\"}";
                }
            }
            else if (path == "/api/admin/delete" && method == "POST") {
                if (params.count("accNumber")) {
                    int accNum = atoi(params["accNumber"].c_str());
                    response = bankSystem.deleteAccountAPI(accNum);
                } else {
                    response = "{\"status\":\"error\",\"message\":\"Missing account number\"}";
                }
            }
            else if (path == "/api/admin/reset" && method == "POST") {
                response = bankSystem.createDemoAccountsAPI();
            }
            else if (path == "/api/test" && method == "GET") {
                response = "{\"status\":\"success\",\"message\":\"Server is working\",\"timestamp\":\"" + getCurrentDateTime() + "\"}";
            }
            else {
                response = "{\"status\":\"error\",\"message\":\"Endpoint not found: " + path + "\"}";
            }
        } catch (...) {
            response = "{\"status\":\"error\",\"message\":\"Server error occurred\"}";
        }
        return createHttpResponse(response);
    }

    string serveFrontend() {
        ifstream file(FRONTEND_FILE.c_str());
        if (!file) {
            string html = "<!DOCTYPE html>\n<html>\n<head>\n";
            html += "<title>Banking System API</title>\n";
            html += "<style>body{font-family:Arial;margin:40px;background:#f5f5f5;}";
            html += ".container{max-width:800px;margin:0 auto;background:white;padding:30px;border-radius:10px;}";
            html += "h1{color:#2c3e50;}";
            html += ".info{background:#e3f2fd;padding:15px;border-radius:5px;margin:20px 0;}";
            html += ".endpoint{background:#f8f9fa;padding:10px;margin:10px 0;border-left:4px solid #3498db;}</style>\n";
            html += "</head>\n<body>\n<div class=\"container\">\n";
            html += "<h1>Enhanced Banking System</h1>\n";
            html += "<div class=\"info\"><h3>Server Running!</h3>\n";
            html += "<p><strong>Demo Accounts:</strong> 1001-1025</p>\n";
            html += "<p><strong>PIN:</strong> 1234</p>\n";
            html += "<p><strong>Admin Password:</strong> admin123</p></div>\n";
            html += "<h2>API Endpoints:</h2>\n";
            html += "<div class=\"endpoint\"><strong>POST /api/login</strong><br>Body: accNum=1001&pin=1234</div>\n";
            html += "<div class=\"endpoint\"><strong>GET /api/balance?accNumber=1001</strong></div>\n";
            html += "<div class=\"endpoint\"><strong>POST /api/deposit</strong><br>Body: accNum=1001&amount=500</div>\n";
            html += "<div class=\"endpoint\"><strong>POST /api/withdraw</strong><br>Body: accNum=1001&amount=200&pin=1234</div>\n";
            html += "<div class=\"endpoint\"><strong>POST /api/transfer</strong><br>Body: fromAcc=1001&toAcc=1002&amount=100&pin=1234</div>\n";
            html += "<div class=\"endpoint\"><strong>GET /api/transactions?accNumber=1001</strong></div>\n";
            html += "<div class=\"endpoint\"><strong>POST /api/update</strong><br>Body: accNum=1001&pin=1234&phone=xxx&address=xxx</div>\n";
            html += "<div class=\"endpoint\"><strong>POST /api/delete</strong><br>Body: accNum=1001&pin=1234</div>\n";
            html += "<div class=\"endpoint\"><strong>GET /api/admin/accounts</strong></div>\n";
            html += "<div class=\"endpoint\"><strong>GET /api/admin/stats</strong></div>\n";
            html += "<div class=\"endpoint\"><strong>POST /api/admin/reset</strong> - Recreate 25 accounts</div>\n";
            html += "</div>\n</body>\n</html>";
            return createHttpResponse(html, "text/html");
        }
        string html((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();
        return createHttpResponse(html, "text/html");
    }

    string createHttpResponse(const string& content, const string& contentType = "application/json") {
        string response = "HTTP/1.1 200 OK\r\n";
        response += "Content-Type: " + contentType + "\r\n";
        response += "Access-Control-Allow-Origin: *\r\n";
        response += "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
        response += "Access-Control-Allow-Headers: Content-Type\r\n";
        char contentLen[50];
        sprintf(contentLen, "%d", (int)content.length());
        response += "Content-Length: " + string(contentLen) + "\r\n";
        response += "Connection: close\r\n\r\n";
        response += content;
        return response;
    }

    void start() {
#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            cerr << "WSAStartup failed" << endl;
            return;
        }
#endif
        SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket == INVALID_SOCKET) {
            cerr << "Socket creation failed" << endl;
#ifdef _WIN32
            WSACleanup();
#endif
            return;
        }
        int opt = 1;
#ifdef _WIN32
        setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
#else
        setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(serverPort);
        if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
            cerr << "Bind failed on port " << serverPort << endl;
            closesocket(serverSocket);
#ifdef _WIN32
            WSACleanup();
#endif
            return;
        }
        if (listen(serverSocket, 10) == SOCKET_ERROR) {
            cerr << "Listen failed" << endl;
            closesocket(serverSocket);
#ifdef _WIN32
            WSACleanup();
#endif
            return;
        }
        cout << "\n==================================================" << endl;
        cout << "   ENHANCED BANKING SYSTEM SERVER" << endl;
        cout << "==================================================" << endl;
        cout << "✓ Server running on port " << serverPort << endl;
        cout << "✓ Access: http://localhost:" << serverPort << endl;
        cout << "==================================================" << endl;
        cout << "Demo Accounts: 1001 to 1025 (PIN: 1234)" << endl;
        cout << "Admin Password: admin123" << endl;
        cout << "==================================================" << endl;
        cout << "Waiting for connections...\n" << endl;
        while (true) {
            sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
            if (clientSocket == INVALID_SOCKET) {
                continue;
            }
            char buffer[8192] = {0};
            int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
            if (bytesReceived > 0) {
                buffer[bytesReceived] = '\0';
                string request(buffer);
                cout << "Request: " << request.substr(0, min(size_t(80), request.find('\r'))) << endl;
                string response = parseRequest(request);
                send(clientSocket, response.c_str(), response.length(), 0);
            }
            closesocket(clientSocket);
        }
        closesocket(serverSocket);
#ifdef _WIN32
        WSACleanup();
#endif
    }
};

// =============================================================================
// MAIN FUNCTION
// =============================================================================
int main() {
    cout << "\n==================================================" << endl;
    cout << "   ENHANCED BANKING SYSTEM - SERVER STARTUP" << endl;
    cout << "==================================================" << endl;
    HttpServer server(8080);
    server.start();
    return 0;
}