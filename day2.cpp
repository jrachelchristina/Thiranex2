#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

class BankAccount {
private:
    int accountNumber;
    string customerName;
    string pinHash;
    double balance;

public:
    BankAccount() : accountNumber(0), balance(0.0) {}

    BankAccount(int accountNumber, string customerName, string pinHash, double balance)
        : accountNumber(accountNumber),
          customerName(customerName),
          pinHash(pinHash),
          balance(balance) {}

    static string hashPin(const string& pin) {
        return to_string(hash<string>{}(pin));
    }

    int getAccountNumber() const {
        return accountNumber;
    }

    string getCustomerName() const {
        return customerName;
    }

    double getBalance() const {
        return balance;
    }

    bool verifyPin(const string& enteredPin) const {
        return pinHash == hashPin(enteredPin);
    }

    void deposit(double amount) {
        balance += amount;
    }

    bool withdraw(double amount) {
        if (amount > balance) {
            return false;
        }

        balance -= amount;
        return true;
    }

    string toFileRecord() const {
        ostringstream record;
        record << accountNumber << '|'
               << customerName << '|'
               << pinHash << '|'
               << fixed << setprecision(2) << balance;
        return record.str();
    }

    static bool fromFileRecord(const string& line, BankAccount& account) {
        string accountText;
        string name;
        string pinHashText;
        string balanceText;
        stringstream input(line);

        if (!getline(input, accountText, '|') ||
            !getline(input, name, '|') ||
            !getline(input, pinHashText, '|') ||
            !getline(input, balanceText)) {
            return false;
        }

        try {
            account = BankAccount(stoi(accountText), name, pinHashText, stod(balanceText));
        } catch (...) {
            return false;
        }

        return true;
    }
};

class BankManagementSystem {
private:
    const string fileName;
    vector<BankAccount> accounts;

    int findAccountIndex(int accountNumber) const {
        for (int i = 0; i < static_cast<int>(accounts.size()); ++i) {
            if (accounts[i].getAccountNumber() == accountNumber) {
                return i;
            }
        }

        return -1;
    }

    bool saveAccounts() const {
        ofstream output(fileName);
        if (!output) {
            return false;
        }

        for (const BankAccount& account : accounts) {
            output << account.toFileRecord() << '\n';
        }

        return true;
    }

    bool authenticate(int accountNumber, int& accountIndex) const {
        string enteredPin;

        accountIndex = findAccountIndex(accountNumber);
        if (accountIndex == -1) {
            cout << "Account not found.\n";
            return false;
        }

        cout << "Enter PIN: ";
        cin >> enteredPin;

        if (!accounts[accountIndex].verifyPin(enteredPin)) {
            cout << "Invalid PIN. Access denied.\n";
            return false;
        }

        return true;
    }

public:
    BankManagementSystem() : fileName("bank_records.txt") {
        loadAccounts();
    }

    void loadAccounts() {
        ifstream input(fileName);
        string line;

        accounts.clear();

        while (getline(input, line)) {
            BankAccount account;
            if (BankAccount::fromFileRecord(line, account)) {
                accounts.push_back(account);
            }
        }
    }

    void createAccount() {
        int accountNumber;
        string name;
        string pin;
        double openingBalance;

        cout << "Enter account number: ";
        cin >> accountNumber;

        if (findAccountIndex(accountNumber) != -1) {
            cout << "An account with this number already exists.\n";
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Enter customer name: ";
        getline(cin, name);

        cout << "Create a PIN: ";
        cin >> pin;

        cout << "Enter opening balance: ";
        cin >> openingBalance;

        if (openingBalance < 0) {
            cout << "Opening balance cannot be negative.\n";
            return;
        }

        accounts.push_back(BankAccount(accountNumber, name, BankAccount::hashPin(pin), openingBalance));

        if (saveAccounts()) {
            cout << "Account created successfully.\n";
        } else {
            cout << "Unable to save account data.\n";
        }
    }

    void depositMoney() {
        int accountNumber;
        int accountIndex;
        double amount;

        cout << "Enter account number: ";
        cin >> accountNumber;

        if (!authenticate(accountNumber, accountIndex)) {
            return;
        }

        cout << "Enter deposit amount: ";
        cin >> amount;

        if (amount <= 0) {
            cout << "Deposit amount must be greater than zero.\n";
            return;
        }

        accounts[accountIndex].deposit(amount);

        if (saveAccounts()) {
            cout << "Deposit successful. New balance: Rs. "
                 << fixed << setprecision(2) << accounts[accountIndex].getBalance() << '\n';
        } else {
            cout << "Unable to save account data.\n";
        }
    }

    void withdrawMoney() {
        int accountNumber;
        int accountIndex;
        double amount;

        cout << "Enter account number: ";
        cin >> accountNumber;

        if (!authenticate(accountNumber, accountIndex)) {
            return;
        }

        cout << "Enter withdrawal amount: ";
        cin >> amount;

        if (amount <= 0) {
            cout << "Withdrawal amount must be greater than zero.\n";
            return;
        }

        if (!accounts[accountIndex].withdraw(amount)) {
            cout << "Insufficient balance.\n";
            return;
        }

        if (saveAccounts()) {
            cout << "Withdrawal successful. New balance: Rs. "
                 << fixed << setprecision(2) << accounts[accountIndex].getBalance() << '\n';
        } else {
            cout << "Unable to save account data.\n";
        }
    }

    void checkBalance() const {
        int accountNumber;
        int accountIndex;

        cout << "Enter account number: ";
        cin >> accountNumber;

        if (!authenticate(accountNumber, accountIndex)) {
            return;
        }

        cout << "\nAccount Holder: " << accounts[accountIndex].getCustomerName() << '\n';
        cout << "Account Number: " << accounts[accountIndex].getAccountNumber() << '\n';
        cout << "Available Balance: Rs. "
             << fixed << setprecision(2) << accounts[accountIndex].getBalance() << "\n";
    }
};

int main() {
    BankManagementSystem bank;
    int choice;

    do {
        cout << "\n========== Bank Management Application ==========\n";
        cout << "1. Create Account\n";
        cout << "2. Deposit Money\n";
        cout << "3. Withdraw Money\n";
        cout << "4. Check Balance\n";
        cout << "5. Exit\n";
        cout << "Enter your choice: ";
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a valid numeric choice.\n";
            continue;
        }

        switch (choice) {
            case 1:
                bank.createAccount();
                break;
            case 2:
                bank.depositMoney();
                break;
            case 3:
                bank.withdrawMoney();
                break;
            case 4:
                bank.checkBalance();
                break;
            case 5:
                cout << "Thank you for using the banking system.\n";
                break;
            default:
                cout << "Invalid choice. Please try again.\n";
        }
    } while (choice != 5);

    return 0;
}
