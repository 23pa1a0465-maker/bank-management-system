/*
 * ============================================================
 *   Bank Management Application
 *   C++ OOP-based console banking system with file handling
 *   Features: Deposit, Withdrawal, Balance Check, Transactions
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <ctime>

using namespace std;

// ─── Utility Functions ──────────────────────────────────────

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\n  Press Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(char c = '-', int width = 62) {
    cout << "  " << string(width, c) << "\n";
}

void printHeader(const string& title) {
    clearScreen();
    cout << "\n";
    printLine('=');
    cout << "  " << setw(31 + title.size() / 2) << title << "\n";
    printLine('=');
    cout << "\n";
}

void printError(const string& msg)   { cout << "\n  [ERROR] " << msg << "\n"; }
void printSuccess(const string& msg) { cout << "\n  [OK]    " << msg << "\n"; }

string currentTimestamp() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buf);
}

// ─── Input Helpers ──────────────────────────────────────────

string inputString(const string& prompt) {
    string val;
    cout << "  " << prompt;
    getline(cin, val);
    size_t s = val.find_first_not_of(" \t");
    size_t e = val.find_last_not_of(" \t");
    return (s == string::npos) ? "" : val.substr(s, e - s + 1);
}

int inputInt(const string& prompt) {
    int val;
    while (true) {
        cout << "  " << prompt;
        if (cin >> val) { cin.ignore(numeric_limits<streamsize>::max(), '\n'); return val; }
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        printError("Invalid input. Enter a whole number.");
    }
}

double inputDouble(const string& prompt) {
    double val;
    while (true) {
        cout << "  " << prompt;
        if (cin >> val && val >= 0) { cin.ignore(numeric_limits<streamsize>::max(), '\n'); return val; }
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        printError("Invalid amount. Enter a positive number.");
    }
}

// ─── Transaction Class ──────────────────────────────────────

class Transaction {
public:
    string type;      // DEPOSIT / WITHDRAW / OPEN
    double amount;
    double balanceAfter;
    string timestamp;

    Transaction() {}
    Transaction(const string& t, double amt, double bal)
        : type(t), amount(amt), balanceAfter(bal), timestamp(currentTimestamp()) {}

    string serialise() const {
        ostringstream oss;
        oss << type << "|" << fixed << setprecision(2) << amount
            << "|" << balanceAfter << "|" << timestamp;
        return oss.str();
    }

    static Transaction deserialise(const string& line) {
        Transaction tx;
        istringstream iss(line);
        string token;
        getline(iss, tx.type,      '|');
        getline(iss, token,        '|'); tx.amount       = stod(token);
        getline(iss, token,        '|'); tx.balanceAfter = stod(token);
        getline(iss, tx.timestamp, '|');
        return tx;
    }
};

// ─── Account Class ──────────────────────────────────────────

class Account {
private:
    int    accountNo;
    string holderName;
    string email;
    string phone;
    string accountType;   // SAVINGS / CURRENT
    double balance;
    string pin;           // stored as plain text for demo purposes
    vector<Transaction> transactions;

public:
    // Constructors
    Account() : accountNo(0), balance(0.0) {}

    Account(int accNo, const string& name, const string& em,
            const string& ph,  const string& type,
            double initialDeposit, const string& p)
        : accountNo(accNo), holderName(name), email(em),
          phone(ph), accountType(type), balance(initialDeposit), pin(p) {
        transactions.emplace_back("OPEN", initialDeposit, balance);
    }

    // ── Getters ──
    int           getAccountNo()   const { return accountNo;   }
    string        getHolderName()  const { return holderName;  }
    string        getEmail()       const { return email;       }
    string        getPhone()       const { return phone;       }
    string        getAccountType() const { return accountType; }
    double        getBalance()     const { return balance;     }
    const vector<Transaction>& getTransactions() const { return transactions; }

    bool verifyPin(const string& p) const { return pin == p; }

    // ── Core Banking Operations ──

    bool deposit(double amount) {
        if (amount <= 0) return false;
        balance += amount;
        transactions.emplace_back("DEPOSIT", amount, balance);
        return true;
    }

    bool withdraw(double amount) {
        if (amount <= 0 || amount > balance) return false;
        balance -= amount;
        transactions.emplace_back("WITHDRAW", amount, balance);
        return true;
    }

    // ── Serialisation ──

    string serialise() const {
        ostringstream oss;
        oss << accountNo  << "|"
            << holderName << "|"
            << email      << "|"
            << phone      << "|"
            << accountType<< "|"
            << fixed << setprecision(2) << balance << "|"
            << pin        << "|"
            << transactions.size() << "\n";

        for (const auto& tx : transactions)
            oss << "  TX:" << tx.serialise() << "\n";

        return oss.str();
    }

    static Account deserialise(const string& header,
                                const vector<string>& txLines) {
        Account a;
        istringstream iss(header);
        string token;

        getline(iss, token, '|'); a.accountNo   = stoi(token);
        getline(iss, a.holderName,  '|');
        getline(iss, a.email,       '|');
        getline(iss, a.phone,       '|');
        getline(iss, a.accountType, '|');
        getline(iss, token, '|');  a.balance = stod(token);
        getline(iss, a.pin, '|');

        for (const auto& line : txLines) {
            string data = line.substr(5); // strip "  TX:"
            a.transactions.push_back(Transaction::deserialise(data));
        }
        return a;
    }
};

// ─── Bank Class ─────────────────────────────────────────────

class Bank {
private:
    vector<Account> accounts;
    const string DATA_FILE = "bank_accounts.dat";

    int nextAccountNo() {
        int maxNo = 100000;
        for (const auto& a : accounts)
            if (a.getAccountNo() > maxNo) maxNo = a.getAccountNo();
        return maxNo + 1;
    }

    Account* findAccount(int accNo) {
        for (auto& a : accounts)
            if (a.getAccountNo() == accNo) return &a;
        return nullptr;
    }

public:
    Bank() { load(); }

    // ── Persistence ──

    void save() {
        ofstream file(DATA_FILE, ios::trunc);
        for (const auto& a : accounts)
            file << a.serialise() << "---\n";
        file.close();
    }

    void load() {
        accounts.clear();
        ifstream file(DATA_FILE);
        if (!file.is_open()) return;

        string line, header;
        vector<string> txLines;
        bool readingAccount = false;

        while (getline(file, line)) {
            if (line == "---") {
                if (readingAccount && !header.empty()) {
                    accounts.push_back(Account::deserialise(header, txLines));
                }
                header.clear(); txLines.clear(); readingAccount = false;
            } else if (!readingAccount) {
                header = line; readingAccount = true;
            } else if (line.substr(0, 5) == "  TX:") {
                txLines.push_back(line);
            }
        }
        file.close();
    }

    // ── Operations ──

    void createAccount() {
        printHeader("OPEN NEW ACCOUNT");

        string name  = inputString("Full Name     : ");
        if (name.empty()) { printError("Name cannot be empty."); pauseScreen(); return; }

        string email = inputString("Email         : ");
        string phone = inputString("Phone         : ");

        cout << "\n  Account Type:\n"
             << "  1. Savings\n"
             << "  2. Current\n";
        int typeChoice = inputInt("Choice (1/2)  : ");
        string accType = (typeChoice == 2) ? "CURRENT" : "SAVINGS";

        double initial = inputDouble("Initial Deposit (min 500): Rs. ");
        if (initial < 500) {
            printError("Minimum initial deposit is Rs. 500.");
            pauseScreen(); return;
        }

        string pin1 = inputString("Set 4-digit PIN: ");
        if (pin1.size() != 4) { printError("PIN must be exactly 4 digits."); pauseScreen(); return; }
        string pin2 = inputString("Confirm PIN   : ");
        if (pin1 != pin2)     { printError("PINs do not match.");             pauseScreen(); return; }

        int accNo = nextAccountNo();
        accounts.emplace_back(accNo, name, email, phone, accType, initial, pin1);
        save();

        printSuccess("Account created successfully!");
        cout << "\n  ┌─────────────────────────────┐\n"
             << "  │  Account Number : " << setw(10) << accNo << "   │\n"
             << "  │  Type           : " << setw(10) << accType << "   │\n"
             << "  │  Opening Bal    : Rs." << setw(8) << fixed << setprecision(2) << initial << "   │\n"
             << "  └─────────────────────────────┘\n";
        pauseScreen();
    }

    void depositMoney() {
        printHeader("DEPOSIT MONEY");

        int accNo = inputInt("Account Number : ");
        Account* acc = findAccount(accNo);
        if (!acc) { printError("Account not found."); pauseScreen(); return; }

        string pin = inputString("Enter PIN      : ");
        if (!acc->verifyPin(pin)) { printError("Incorrect PIN."); pauseScreen(); return; }

        cout << "\n  Current Balance: Rs." << fixed << setprecision(2) << acc->getBalance() << "\n\n";
        double amount = inputDouble("Deposit Amount : Rs. ");

        if (acc->deposit(amount)) {
            save();
            printSuccess("Rs." + to_string((int)amount) + ".00 deposited successfully!");
            cout << "  New Balance    : Rs." << fixed << setprecision(2) << acc->getBalance() << "\n";
        } else {
            printError("Invalid deposit amount.");
        }
        pauseScreen();
    }

    void withdrawMoney() {
        printHeader("WITHDRAW MONEY");

        int accNo = inputInt("Account Number : ");
        Account* acc = findAccount(accNo);
        if (!acc) { printError("Account not found."); pauseScreen(); return; }

        string pin = inputString("Enter PIN      : ");
        if (!acc->verifyPin(pin)) { printError("Incorrect PIN."); pauseScreen(); return; }

        cout << "\n  Current Balance: Rs." << fixed << setprecision(2) << acc->getBalance() << "\n\n";
        double amount = inputDouble("Withdraw Amount: Rs. ");

        if (acc->withdraw(amount)) {
            save();
            printSuccess("Rs." + to_string((int)amount) + ".00 withdrawn successfully!");
            cout << "  Remaining Bal  : Rs." << fixed << setprecision(2) << acc->getBalance() << "\n";
        } else {
            printError("Insufficient balance or invalid amount.");
        }
        pauseScreen();
    }

    void checkBalance() {
        printHeader("BALANCE ENQUIRY");

        int accNo = inputInt("Account Number : ");
        Account* acc = findAccount(accNo);
        if (!acc) { printError("Account not found."); pauseScreen(); return; }

        string pin = inputString("Enter PIN      : ");
        if (!acc->verifyPin(pin)) { printError("Incorrect PIN."); pauseScreen(); return; }

        cout << "\n";
        printLine('-', 50);
        cout << "  Account No   : " << acc->getAccountNo()   << "\n"
             << "  Holder Name  : " << acc->getHolderName()  << "\n"
             << "  Account Type : " << acc->getAccountType() << "\n"
             << "  Email        : " << acc->getEmail()        << "\n"
             << "  Phone        : " << acc->getPhone()        << "\n";
        printLine('-', 50);
        cout << "  Balance      : Rs." << fixed << setprecision(2) << acc->getBalance() << "\n";
        printLine('-', 50);
        pauseScreen();
    }

    void viewTransactions() {
        printHeader("TRANSACTION HISTORY");

        int accNo = inputInt("Account Number : ");
        Account* acc = findAccount(accNo);
        if (!acc) { printError("Account not found."); pauseScreen(); return; }

        string pin = inputString("Enter PIN      : ");
        if (!acc->verifyPin(pin)) { printError("Incorrect PIN."); pauseScreen(); return; }

        const auto& txs = acc->getTransactions();
        if (txs.empty()) { cout << "  No transactions found.\n"; pauseScreen(); return; }

        cout << "\n  " << left
             << setw(12) << "Type"
             << setw(14) << "Amount (Rs.)"
             << setw(16) << "Balance (Rs.)"
             << "Timestamp\n";
        printLine('-', 62);

        for (const auto& tx : txs) {
            cout << "  " << left
                 << setw(12) << tx.type
                 << setw(14) << fixed << setprecision(2) << tx.amount
                 << setw(16) << tx.balanceAfter
                 << tx.timestamp << "\n";
        }
        printLine('-', 62);
        cout << "  Total transactions: " << txs.size() << "\n";
        pauseScreen();
    }

    void displayAllAccounts() {
        printHeader("ALL ACCOUNTS");

        if (accounts.empty()) {
            cout << "  No accounts found.\n";
            pauseScreen(); return;
        }

        cout << "  " << left
             << setw(12) << "Acc. No"
             << setw(22) << "Holder Name"
             << setw(10) << "Type"
             << "Balance (Rs.)\n";
        printLine('-', 62);

        for (const auto& a : accounts) {
            cout << "  " << left
                 << setw(12) << a.getAccountNo()
                 << setw(22) << a.getHolderName()
                 << setw(10) << a.getAccountType()
                 << fixed << setprecision(2) << a.getBalance() << "\n";
        }
        printLine('-', 62);
        cout << "  Total Accounts: " << accounts.size() << "\n";
        pauseScreen();
    }

    void deleteAccount() {
        printHeader("CLOSE ACCOUNT");

        int accNo = inputInt("Account Number : ");
        auto it = find_if(accounts.begin(), accounts.end(),
                          [accNo](const Account& a){ return a.getAccountNo() == accNo; });

        if (it == accounts.end()) { printError("Account not found."); pauseScreen(); return; }

        string pin = inputString("Enter PIN      : ");
        if (!it->verifyPin(pin)) { printError("Incorrect PIN."); pauseScreen(); return; }

        cout << "\n  Closing account for: " << it->getHolderName()
             << "  (Balance: Rs." << fixed << setprecision(2) << it->getBalance() << ")\n";
        string confirm = inputString("Type 'CLOSE' to confirm: ");
        if (confirm != "CLOSE") { cout << "  Cancelled.\n"; pauseScreen(); return; }

        accounts.erase(it);
        save();
        printSuccess("Account closed and records removed.");
        pauseScreen();
    }
};

// ─── Main Menu ──────────────────────────────────────────────

int main() {
    Bank bank;
    int choice;

    do {
        printHeader("BANK MANAGEMENT APPLICATION");
        printLine('-');
        cout << "  1.  Open New Account\n"
             << "  2.  Deposit Money\n"
             << "  3.  Withdraw Money\n"
             << "  4.  Balance Enquiry\n"
             << "  5.  Transaction History\n"
             << "  6.  Display All Accounts\n"
             << "  7.  Close Account\n"
             << "  8.  Exit\n";
        printLine('-');
        cout << "\n";

        choice = inputInt("Enter your choice (1-8): ");

        switch (choice) {
            case 1: bank.createAccount();       break;
            case 2: bank.depositMoney();         break;
            case 3: bank.withdrawMoney();        break;
            case 4: bank.checkBalance();         break;
            case 5: bank.viewTransactions();     break;
            case 6: bank.displayAllAccounts();   break;
            case 7: bank.deleteAccount();        break;
            case 8:
                clearScreen();
                cout << "\n  Thank you for using Bank Management App. Goodbye!\n\n";
                break;
            default:
                printError("Invalid choice. Enter a number between 1 and 8.");
                pauseScreen();
        }
    } while (choice != 8);

    return 0;
}
