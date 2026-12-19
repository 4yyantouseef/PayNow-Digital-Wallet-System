#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
using namespace std;

const int MAX_ACC = 50;
const int MAX_T = 500;
const int TYPES = 5;
const double DAILY_LIMIT = 100000.0;
const double FLAG_LIMIT = 50000.0;
const double BANK_LIMIT = 25000.0;
const double CASHOUT_RATE = 0.015;
const double AGENT_RATE = 0.005;
const double BILL_FEE = 10.0;
const string TYPE_NAME[TYPES] = {"SEND", "CASHIN", "CASHOUT", "BILL", "BANKIN"};
const string BILL_NAME[4] = {"ELECTRICITY", "GAS", "INTERNET", "MOBILE_LOAD"};
const string BANK_NAME[4] = {"HBL", "UBL", "MEEZAN", "ALLIED"};

struct Account {
    string phone;
    string name;
    string pin;
    int role;          // 1 = Admin, 2 = Agent, 3 = Customer
    double balance;
    int blocked;
    double dailySent;
};

struct Transaction {
    int id;
    int type;
    string from;
    string to;
    double amount;
    double fee;
    int flagged;
};

Account accounts[MAX_ACC];
int ac = 0;
Transaction trans[MAX_T];
int tc = 0;
double revenue = 0;

int readInt(const string &msg, int lo, int hi) {
    int v;
    while (true) {
        cout << msg;
        if (cin >> v && v >= lo && v <= hi) return v;
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input. Enter a number from " << lo << " to " << hi << "." << endl;
    }
}

double readDouble(const string &msg, double lo, double hi) {
    double v;
    while (true) {
        cout << msg;
        if (cin >> v && v >= lo && v <= hi) return v;
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid amount. Enter a value from " << lo << " to " << hi << "." << endl;
    }
}

bool isDigits(const string &s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

bool isValidPhone(const string &p) {
    return p.size() == 11 && isDigits(p) && p[0] == '0' && p[1] == '3';
}

bool isValidPin(const string &p) {
    return p.size() == 4 && isDigits(p);
}

string pretty(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == '_') s[i] = ' ';
    return s;
}

string roleName(int role) {
    switch (role) {
        case 1: return "Admin";
        case 2: return "Agent";
        case 3: return "Customer";
        default: return "Unknown";
    }
}

void saveAll() {
    ofstream a("accounts.txt");
    a << fixed << setprecision(2);
    for (int i = 0; i < ac; i++)
        a << accounts[i].phone << " " << accounts[i].name << " " << accounts[i].pin << " "
          << accounts[i].role << " " << accounts[i].balance << " " << accounts[i].blocked << " "
          << accounts[i].dailySent << endl;
    ofstream t("transactions.txt");
    t << fixed << setprecision(2);
    for (int i = 0; i < tc; i++)
        t << trans[i].id << " " << trans[i].type << " " << trans[i].from << " " << trans[i].to << " "
          << trans[i].amount << " " << trans[i].fee << " " << trans[i].flagged << endl;
    ofstream r("company.txt");
    r << fixed << setprecision(2) << revenue << endl;
}

void loadAll() {
    ifstream a("accounts.txt");
    while (ac < MAX_ACC && a >> accounts[ac].phone >> accounts[ac].name >> accounts[ac].pin >>
           accounts[ac].role >> accounts[ac].balance >> accounts[ac].blocked >>
           accounts[ac].dailySent) ac++;
    ifstream t("transactions.txt");
    while (tc < MAX_T && t >> trans[tc].id >> trans[tc].type >> trans[tc].from >> trans[tc].to >>
           trans[tc].amount >> trans[tc].fee >> trans[tc].flagged) tc++;
    ifstream r("company.txt");
    r >> revenue;
}

void seedData() {
    accounts[0] = {"03000000001", "Admin", "0001", 1, 0.0, 0, 0.0};
    accounts[1] = {"03000000002", "Ali_Agent", "0002", 2, 100000.0, 0, 0.0};
    ac = 2;
    saveAll();
}

Account *findAccount(const string &phone) {
    for (int i = 0; i < ac; i++)
        if (accounts[i].phone == phone) return &accounts[i];
    return nullptr;
}

void transfer(Account &from, Account &to, double amount) {
    from.balance -= amount;
    to.balance += amount;
}

void addDailyUsage(Account *a, double amount) {
    a->dailySent += amount;
}

int logTransaction(int type, const string &from, const string &to, double amount, double fee) {
    if (tc >= MAX_T) {
        for (int i = 0; i < tc - 1; i++) trans[i] = trans[i + 1];
        tc--;
    }
    int id = (tc > 0 ? trans[tc - 1].id : 0) + 1;
    int flagged = (amount >= FLAG_LIMIT && from != "COMPANY") ? 1 : 0;
    trans[tc++] = {id, type, from, to, amount, fee, flagged};
    return id;
}

bool confirmPin(const Account &a) {
    string p;
    cout << "Enter your PIN to confirm: ";
    cin >> p;
    if (p != a.pin) {
        cout << "Wrong PIN. Transaction cancelled." << endl;
        return false;
    }
    return true;
}

bool authorize(const Account &a, double total) {
    if (a.balance < total) {
        cout << "Insufficient balance." << endl;
        return false;
    }
    if (a.dailySent + total > DAILY_LIMIT) {
        cout << "This would pass your daily limit of Rs " << DAILY_LIMIT << "." << endl;
        return false;
    }
    return confirmPin(a);
}

void createAccount(int role) {
    if (ac >= MAX_ACC) {
        cout << "No more accounts can be created." << endl;
        return;
    }
    string phone, name, pin, pin2;
    cout << "Mobile number (03XXXXXXXXX): ";
    cin >> phone;
    if (!isValidPhone(phone)) {
        cout << "Invalid number. It must be 11 digits starting with 03." << endl;
        return;
    }
    if (findAccount(phone) != nullptr) {
        cout << "That number is already registered." << endl;
        return;
    }
    cout << "Name (no spaces, use _): ";
    cin >> name;
    cout << "Choose a 4-digit PIN: ";
    cin >> pin;
    if (!isValidPin(pin)) {
        cout << "The PIN must be exactly 4 digits." << endl;
        return;
    }
    cout << "Confirm PIN: ";
    cin >> pin2;
    if (pin != pin2) {
        cout << "PINs do not match." << endl;
        return;
    }
    accounts[ac++] = {phone, name, pin, role, 0.0, 0, 0.0};
    saveAll();
    cout << roleName(role) << " account created for " << pretty(name) << "." << endl;
}

Account *login() {
    string phone, pin;
    cout << "Mobile number: ";
    cin >> phone;
    Account *a = findAccount(phone);
    if (a == nullptr) {
        cout << "No account with that number." << endl;
        return nullptr;
    }
    if (a->blocked) {
        cout << "This account is blocked. Contact the admin." << endl;
        return nullptr;
    }
    for (int attempt = 1; attempt <= 3; attempt++) {
        cout << "PIN: ";
        cin >> pin;
        if (pin == a->pin) return a;
        cout << "Wrong PIN (" << attempt << "/3)." << endl;
    }
    if (a->role != 1) {
        a->blocked = 1;
        saveAll();
        cout << "Too many wrong attempts. The account has been blocked." << endl;
    }
    return nullptr;
}

void sendMoney(Account &me) {
    string phone;
    cout << "Receiver's number: ";
    cin >> phone;
    Account *to = findAccount(phone);
    if (to == nullptr || to->role != 3) {
        cout << "No customer wallet found with that number." << endl;
        return;
    }
    if (to == &me) {
        cout << "You cannot send money to yourself." << endl;
        return;
    }
    if (to->blocked) {
        cout << "The receiver's account is blocked." << endl;
        return;
    }
    double amount = readDouble("Amount (Rs): ", 1, 1000000);
    if (!authorize(me, amount)) return;
    transfer(me, *to, amount);
    addDailyUsage(&me, amount);
    int id = logTransaction(0, me.phone, to->phone, amount, 0);
    saveAll();
    cout << "Money sent. Transaction ID: " << id << endl;
    if (amount >= FLAG_LIMIT) cout << "Note: large transfers are flagged for admin review." << endl;
    cout << "New balance: Rs " << me.balance << endl;
}

void addFromBank(Account &me) {
    cout << endl;
    cout << "1. HBL" << endl;
    cout << "2. UBL" << endl;
    cout << "3. Meezan" << endl;
    cout << "4. Allied" << endl;
    int k = readInt("Choose your bank: ", 1, 4);
    double amount = readDouble("Amount to add (Rs, max 25000 per transfer): ", 1, BANK_LIMIT);
    if (!confirmPin(me)) return;
    me.balance += amount;
    int id = logTransaction(4, "BANK:" + BANK_NAME[k - 1], me.phone, amount, 0);
    saveAll();
    cout << "Money added from your bank. Transaction ID: " << id << endl;
    cout << "New balance: Rs " << me.balance << endl;
}

void cashOut(Account &me) {
    string phone;
    cout << "Agent's number: ";
    cin >> phone;
    Account *ag = findAccount(phone);
    if (ag == nullptr || ag->role != 2 || ag->blocked) {
        cout << "No active agent found with that number." << endl;
        return;
    }
    double amount = readDouble("Cash to withdraw (Rs): ", 1, 500000);
    double fee = amount * CASHOUT_RATE;
    double total = amount + fee;
    cout << "Fee: Rs " << fee << " | Total to be deducted: Rs " << total << endl;
    if (!authorize(me, total)) return;
    double commission = amount * AGENT_RATE;
    me.balance -= total;
    addDailyUsage(&me, total);
    ag->balance += amount + commission;
    revenue += fee - commission;
    int id = logTransaction(2, me.phone, ag->phone, amount, fee);
    saveAll();
    cout << "Done. Collect Rs " << amount << " cash from " << pretty(ag->name)
         << ". Transaction ID: " << id << endl;
    cout << "New balance: Rs " << me.balance << endl;
}

void payBill(Account &me) {
    cout << endl;
    cout << "1. Electricity" << endl;
    cout << "2. Gas" << endl;
    cout << "3. Internet" << endl;
    cout << "4. Mobile load" << endl;
    int k = readInt("Bill type: ", 1, 4);
    string ref;
    cout << "Consumer / reference number: ";
    cin >> ref;
    if (!isDigits(ref)) {
        cout << "The reference number must contain digits only." << endl;
        return;
    }
    double amount = readDouble("Bill amount (Rs): ", 1, 500000);
    double total = amount + BILL_FEE;
    cout << "Service fee: Rs " << BILL_FEE << " | Total: Rs " << total << endl;
    if (!authorize(me, total)) return;
    me.balance -= total;
    addDailyUsage(&me, total);
    revenue += BILL_FEE;
    int id = logTransaction(3, me.phone, BILL_NAME[k - 1] + ":" + ref, amount, BILL_FEE);
    saveAll();
    cout << pretty(BILL_NAME[k - 1]) << " bill paid. Transaction ID: " << id << endl;
    cout << "New balance: Rs " << me.balance << endl;
}

void cashIn(Account &agent) {
    string phone;
    cout << "Customer's number: ";
    cin >> phone;
    Account *c = findAccount(phone);
    if (c == nullptr || c->role != 3 || c->blocked) {
        cout << "No active customer found with that number." << endl;
        return;
    }
    double amount = readDouble("Cash received (Rs): ", 1, 500000);
    if (amount > agent.balance) {
        cout << "Your float is too low. Ask the admin for a top-up." << endl;
        return;
    }
    transfer(agent, *c, amount);
    int id = logTransaction(1, agent.phone, c->phone, amount, 0);
    saveAll();
    cout << "Rs " << amount << " added to " << pretty(c->name) << "'s wallet. Transaction ID: " << id << endl;
    cout << "Your remaining float: Rs " << agent.balance << endl;
}

void printRow(const Transaction &t) {
    cout << left << setw(6) << t.id << setw(9) << TYPE_NAME[t.type] << setw(13) << t.from
         << setw(24) << t.to << setw(12) << t.amount << t.fee;
    if (t.flagged) cout << "  FLAGGED";
    cout << endl;
}

void showHistory(const string &phone) {
    cout << endl;
    cout << left << setw(6) << "ID" << setw(9) << "Type" << setw(13) << "From"
         << setw(24) << "To" << setw(12) << "Amount" << "Fee" << endl;
    cout << string(72, '-') << endl;
    int shown = 0;
    for (int i = tc - 1; i >= 0 && shown < 10; i--) {
        if (trans[i].from != phone && trans[i].to != phone) continue;
        printRow(trans[i]);
        shown++;
    }
    if (shown == 0) cout << "No transactions yet." << endl;
}

double sumFor(const Transaction t[], int n, const string &phone, bool sent) {
    if (n == 0) return 0;
    double here = 0;
    if (sent && t[n - 1].from == phone) here = t[n - 1].amount;
    if (!sent && t[n - 1].to == phone) here = t[n - 1].amount;
    return here + sumFor(t, n - 1, phone, sent);
}

void showSummary(const Account &me) {
    cout << endl << "=== ACCOUNT SUMMARY ===" << endl;
    cout << "Name: " << pretty(me.name) << endl;
    cout << "Number: " << me.phone << endl;
    cout << "Balance: Rs " << me.balance << endl;
    cout << "Total sent: Rs " << sumFor(trans, tc, me.phone, true) << endl;
    cout << "Total received: Rs " << sumFor(trans, tc, me.phone, false) << endl;
    cout << "Used today: Rs " << me.dailySent << " of Rs " << DAILY_LIMIT << endl;
}

void showAccount(Account a) {
    cout << left << setw(14) << a.phone << setw(14) << pretty(a.name) << setw(10) << roleName(a.role)
         << setw(14) << a.balance << (a.blocked ? "BLOCKED" : "Active") << endl;
}

void listAccounts() {
    cout << endl;
    cout << left << setw(14) << "Number" << setw(14) << "Name" << setw(10) << "Role"
         << setw(14) << "Balance" << "Status" << endl;
    cout << string(58, '-') << endl;
    for (int i = 0; i < ac; i++) showAccount(accounts[i]);
}

void toggleBlock() {
    string phone;
    cout << "Mobile number: ";
    cin >> phone;
    Account *a = findAccount(phone);
    if (a == nullptr) {
        cout << "No account with that number." << endl;
        return;
    }
    if (a->role == 1) {
        cout << "Admin accounts cannot be blocked." << endl;
        return;
    }
    a->blocked = a->blocked ? 0 : 1;
    saveAll();
    cout << pretty(a->name) << " is now " << (a->blocked ? "BLOCKED" : "active") << "." << endl;
}

void deleteAccount() {
    string phone;
    cout << "Mobile number to delete: ";
    cin >> phone;
    for (int i = 0; i < ac; i++) {
        if (accounts[i].phone == phone) {
            if (accounts[i].role == 1) {
                cout << "Admin accounts cannot be deleted." << endl;
                return;
            }
            if (accounts[i].balance > 0) {
                cout << "The balance must be zero before deleting this account." << endl;
                return;
            }
            for (int j = i; j < ac - 1; j++) accounts[j] = accounts[j + 1];
            ac--;
            saveAll();
            cout << "Account deleted." << endl;
            return;
        }
    }
    cout << "No account with that number." << endl;
}

void topUpAgent() {
    string phone;
    cout << "Agent's number: ";
    cin >> phone;
    Account *ag = findAccount(phone);
    if (ag == nullptr || ag->role != 2) {
        cout << "No agent found with that number." << endl;
        return;
    }
    double amount = readDouble("Float to add (Rs): ", 1, 10000000);
    ag->balance += amount;
    logTransaction(1, "COMPANY", ag->phone, amount, 0);
    saveAll();
    cout << "Agent float updated. New float: Rs " << ag->balance << endl;
}

void resetLimits() {
    for (int i = 0; i < ac; i++) accounts[i].dailySent = 0;
    saveAll();
    cout << "Daily limits reset for all accounts." << endl;
}

void showFlagged() {
    cout << endl << "=== FLAGGED TRANSACTIONS (Rs " << FLAG_LIMIT << " and above) ===" << endl;
    int found = 0;
    for (int i = 0; i < tc; i++) {
        if (!trans[i].flagged) continue;
        printRow(trans[i]);
        found++;
    }
    if (found == 0) cout << "Nothing flagged." << endl;
}

void buildReport(const Transaction t[], int n, double report[][2]) {
    for (int i = 0; i < TYPES; i++) {
        report[i][0] = 0;
        report[i][1] = 0;
    }
    for (int i = 0; i < n; i++) {
        report[t[i].type][0] += 1;
        report[t[i].type][1] += t[i].amount;
    }
}

double totalBalance(const Account a[], int n) {
    double sum = 0;
    for (int i = 0; i < n; i++) sum += a[i].balance;
    return sum;
}

void showReport() {
    double report[TYPES][2];
    buildReport(trans, tc, report);
    cout << endl << "=== BUSINESS REPORT ===" << endl;
    cout << left << setw(10) << "Type" << setw(8) << "Count" << "Total amount" << endl;
    cout << string(34, '-') << endl;
    for (int i = 0; i < TYPES; i++)
        cout << left << setw(10) << TYPE_NAME[i] << setw(8) << (int)report[i][0] << report[i][1] << endl;
    cout << endl;
    cout << "Company revenue (fees): Rs " << revenue << endl;
    cout << "Money held in all wallets: Rs " << totalBalance(accounts, ac) << endl;
    cout << "Registered accounts: " << ac << endl;
}

void customerMenu(Account &me) {
    while (true) {
        cout << endl << "=== PAYNOW | " << pretty(me.name) << " | Balance: Rs " << me.balance << " ===" << endl;
        cout << "1. Send money" << endl;
        cout << "2. Add money from bank" << endl;
        cout << "3. Cash out at an agent" << endl;
        cout << "4. Pay a bill" << endl;
        cout << "5. Transaction history" << endl;
        cout << "6. Account summary" << endl;
        cout << "0. Logout" << endl;
        int ch = readInt("Choice: ", 0, 6);
        switch (ch) {
            case 1: sendMoney(me); break;
            case 2: addFromBank(me); break;
            case 3: cashOut(me); break;
            case 4: payBill(me); break;
            case 5: showHistory(me.phone); break;
            case 6: showSummary(me); break;
            case 0: return;
        }
    }
}

void agentMenu(Account &me) {
    while (true) {
        cout << endl << "=== AGENT | " << pretty(me.name) << " | Float: Rs " << me.balance << " ===" << endl;
        cout << "1. Cash in for a customer" << endl;
        cout << "2. Transaction history" << endl;
        cout << "0. Logout" << endl;
        int ch = readInt("Choice: ", 0, 2);
        switch (ch) {
            case 1: cashIn(me); break;
            case 2: showHistory(me.phone); break;
            case 0: return;
        }
    }
}

void adminMenu() {
    while (true) {
        cout << endl << "=== ADMIN PANEL ===" << endl;
        cout << "1. View all accounts" << endl;
        cout << "2. Create agent account" << endl;
        cout << "3. Block / unblock account" << endl;
        cout << "4. Delete account" << endl;
        cout << "5. Top up agent float" << endl;
        cout << "6. Flagged transactions" << endl;
        cout << "7. Business report" << endl;
        cout << "8. Reset daily limits" << endl;
        cout << "0. Logout" << endl;
        int ch = readInt("Choice: ", 0, 8);
        switch (ch) {
            case 1: listAccounts(); break;
            case 2: createAccount(2); break;
            case 3: toggleBlock(); break;
            case 4: deleteAccount(); break;
            case 5: topUpAgent(); break;
            case 6: showFlagged(); break;
            case 7: showReport(); break;
            case 8: resetLimits(); break;
            case 0: return;
        }
    }
}

int main() {
    loadAll();
    if (ac == 0) seedData();
    cout << fixed << setprecision(2);

    cout << "=========================================" << endl;
    cout << "        PAYNOW  |  DIGITAL WALLET" << endl;
    cout << "=========================================" << endl;

    while (true) {
        cout << endl;
        cout << "1. Login" << endl;
        cout << "2. Register as a new customer" << endl;
        cout << "3. Exit" << endl;
        int c = readInt("Choice: ", 1, 3);
        if (c == 3) {
            cout << "Thank you for using PayNow." << endl;
            break;
        }
        if (c == 2) {
            createAccount(3);
            continue;
        }
        Account *cur = login();
        if (cur == nullptr) continue;
        cout << endl << "Welcome, " << pretty(cur->name) << " (" << roleName(cur->role) << ")" << endl;
        switch (cur->role) {
            case 1: adminMenu(); break;
            case 2: agentMenu(*cur); break;
            case 3: customerMenu(*cur); break;
        }
    }
    return 0;
}
