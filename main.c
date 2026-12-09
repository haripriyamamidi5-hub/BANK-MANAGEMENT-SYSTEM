#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define ACCOUNT_FILE "data/accounts.dat"
#define TXN_FILE "data/transactions.dat"
#define MAX_NAME 60
#define MAX_PHONE 20
#define MAX_PIN 16

typedef struct {
    int account_no;
    char name[MAX_NAME];
    char phone[MAX_PHONE];
    char pin[MAX_PIN];
    double balance;
    int active;
} Account;

typedef struct {
    int account_no;
    char type[20];
    double amount;
    char details[100];
    char timestamp[32];
} Transaction;

static void pause_screen(void) {
    printf("\nPress Enter to continue...");
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
    getchar();
}


static void read_line(const char *prompt, char *buffer, size_t size) {
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin)) {
        buffer[strcspn(buffer, "\n")] = '\0';
    } else {
        buffer[0] = '\0';
    }
}

static int read_int(const char *prompt) {
    char line[64], *end;
    long value;
    for (;;) {
        read_line(prompt, line, sizeof line);
        value = strtol(line, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (line[0] && *end == '\0' && value >= 0 && value <= 2147483647L)
            return (int)value;
        puts("Invalid number. Please try again.");
    }
}

static double read_amount(const char *prompt) {
    char line[64], *end;
    double value;
    for (;;) {
        read_line(prompt, line, sizeof line);
        value = strtod(line, &end);
        while (isspace((unsigned char)*end)) end++;
        if (line[0] && *end == '\0' && value > 0.0 && value < 1000000000000.0)
            return value;
        puts("Enter a valid amount greater than zero.");
    }
}

static void ensure_data_folder(void) {
#ifdef _WIN32
    system("if not exist data mkdir data");
#else
    system("mkdir -p data");
#endif
}

static int next_account_number(void) {
    FILE *fp = fopen(ACCOUNT_FILE, "rb");
    Account a;
    int max_no = 100000;
    if (!fp) return max_no + 1;
    while (fread(&a, sizeof a, 1, fp) == 1)
        if (a.account_no > max_no) max_no = a.account_no;
    fclose(fp);
    return max_no + 1;
}

static int phone_exists(const char *phone) {
    FILE *fp = fopen(ACCOUNT_FILE, "rb");
    Account a;
    if (!fp) return 0;
    while (fread(&a, sizeof a, 1, fp) == 1) {
        if (a.active && strcmp(a.phone, phone) == 0) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static int save_new_account(const Account *account) {
    FILE *fp = fopen(ACCOUNT_FILE, "ab");
    if (!fp) return 0;
    int ok = fwrite(account, sizeof *account, 1, fp) == 1;
    fclose(fp);
    return ok;
}

static int find_account(int account_no, Account *out) {
    FILE *fp = fopen(ACCOUNT_FILE, "rb");
    Account a;
    if (!fp) return 0;
    while (fread(&a, sizeof a, 1, fp) == 1) {
        if (a.account_no == account_no && a.active) {
            if (out) *out = a;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static int update_account(const Account *updated) {
    FILE *fp = fopen(ACCOUNT_FILE, "r+b");
    Account a;
    if (!fp) return 0;
    while (fread(&a, sizeof a, 1, fp) == 1) {
        if (a.account_no == updated->account_no) {
            long pos = ftell(fp) - (long)sizeof a;
            if (fseek(fp, pos, SEEK_SET) != 0) { fclose(fp); return 0; }
            int ok = fwrite(updated, sizeof *updated, 1, fp) == 1;
            fclose(fp);
            return ok;
        }
    }
    fclose(fp);
    return 0;
}

static void add_transaction(int account_no, const char *type, double amount, const char *details) {
    FILE *fp = fopen(TXN_FILE, "ab");
    if (!fp) {
        puts("Warning: transaction history could not be saved.");
        return;
    }
    Transaction t;
    memset(&t, 0, sizeof t);
    t.account_no = account_no;
    snprintf(t.type, sizeof t.type, "%s", type);
    t.amount = amount;
    snprintf(t.details, sizeof t.details, "%s", details);
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info) strftime(t.timestamp, sizeof t.timestamp, "%Y-%m-%d %H:%M:%S", tm_info);
    else strcpy(t.timestamp, "Time unavailable");
    fwrite(&t, sizeof t, 1, fp);
    fclose(fp);
}

static void create_account(void) {
    Account a;
    memset(&a, 0, sizeof a);
    puts("\n========== CREATE NEW ACCOUNT ==========");
    read_line("Full name: ", a.name, sizeof a.name);
    if (strlen(a.name) < 2) { puts("Name must contain at least 2 characters."); return; }
    read_line("Phone number: ", a.phone, sizeof a.phone);
    if (strlen(a.phone) < 7 || phone_exists(a.phone)) {
        puts("Phone number is invalid or already registered.");
        return;
    }
    read_line("Set a PIN (4-15 characters): ", a.pin, sizeof a.pin);
    if (strlen(a.pin) < 4) { puts("PIN must contain at least 4 characters."); return; }
    a.account_no = next_account_number();
    a.balance = 0.0;
    a.active = 1;
    if (!save_new_account(&a)) { puts("Could not save account. Check folder permissions."); return; }
    printf("\nAccount created successfully!\nYour account number: %d\n", a.account_no);
    puts("Please keep your account number and PIN safe.");
}

static int customer_login(Account *logged_in) {
    int no = read_int("\nEnter account number: ");
    char pin[MAX_PIN];
    read_line("Enter PIN: ", pin, sizeof pin);
    Account a;
    if (find_account(no, &a) && strcmp(a.pin, pin) == 0) {
        *logged_in = a;
        return 1;
    }
    puts("Login failed. Check account number and PIN.");
    return 0;
}

static void show_balance(const Account *a) {
    printf("\nAccount holder : %s\nAccount number : %d\nAvailable balance: Rs. %.2f\n",
           a->name, a->account_no, a->balance);
}

static void deposit(Account *a) {
    double amount = read_amount("Amount to deposit (Rs.): ");
    a->balance += amount;
    if (!update_account(a)) { puts("Deposit could not be saved."); a->balance -= amount; return; }
    add_transaction(a->account_no, "DEPOSIT", amount, "Cash deposit");
    printf("Deposit successful. New balance: Rs. %.2f\n", a->balance);
}

static void withdraw(Account *a) {
    double amount = read_amount("Amount to withdraw (Rs.): ");
    if (amount > a->balance) { puts("Insufficient available balance."); return; }
    a->balance -= amount;
    if (!update_account(a)) { puts("Withdrawal could not be saved."); a->balance += amount; return; }
    add_transaction(a->account_no, "WITHDRAW", amount, "Cash withdrawal");
    printf("Withdrawal successful. New balance: Rs. %.2f\n", a->balance);
}

static void transfer(Account *sender) {
    int receiver_no = read_int("Receiver account number: ");
    if (receiver_no == sender->account_no) { puts("You cannot transfer to the same account."); return; }
    Account receiver;
    if (!find_account(receiver_no, &receiver)) { puts("Receiver account not found."); return; }
    double amount = read_amount("Amount to transfer (Rs.): ");
    if (amount > sender->balance) { puts("Insufficient available balance."); return; }

    sender->balance -= amount;
    receiver.balance += amount;
    if (!update_account(sender)) { puts("Transfer failed while updating sender."); sender->balance += amount; return; }
    if (!update_account(&receiver)) {
        sender->balance += amount;
        update_account(sender);
        puts("Transfer failed. Sender balance was restored.");
        return;
    }
    char detail[100];
    snprintf(detail, sizeof detail, "Transferred to account %d", receiver_no);
    add_transaction(sender->account_no, "TRANSFER", amount, detail);
    snprintf(detail, sizeof detail, "Received from account %d", sender->account_no);
    add_transaction(receiver.account_no, "RECEIVED", amount, detail);
    printf("Transfer successful to %s (A/C %d).\nNew balance: Rs. %.2f\n",
           receiver.name, receiver.account_no, sender->balance);
}

static void mini_statement(const Account *a) {
    FILE *fp = fopen(TXN_FILE, "rb");
    Transaction t;
    int count = 0;
    if (!fp) { puts("No transactions available."); return; }
    printf("\n================ MINI STATEMENT ================\n");
    printf("%-20s %-12s %12s  %s\n", "Date & Time", "Type", "Amount", "Details");
    puts("---------------------------------------------------------------");
    while (fread(&t, sizeof t, 1, fp) == 1) {
        if (t.account_no == a->account_no) {
            printf("%-20s %-12s %12.2f  %s\n", t.timestamp, t.type, t.amount, t.details);
            count++;
        }
    }
    fclose(fp);
    if (!count) puts("No transactions recorded for this account.");
    puts("===============================================================");
}

static void customer_menu(Account *a) {
    int choice;
    do {
        printf("\n========== NOVA BANK | CUSTOMER ==========\n");
        printf("Welcome, %s\n", a->name);
        puts("1. Balance Enquiry");
        puts("2. Deposit");
        puts("3. Withdraw");
        puts("4. Transfer Money");
        puts("5. Mini Statement");
        puts("6. Logout");
        choice = read_int("Choose an option: ");
        switch (choice) {
            case 1: show_balance(a); break;
            case 2: deposit(a); break;
            case 3: withdraw(a); break;
            case 4: transfer(a); break;
            case 5: mini_statement(a); break;
            case 6: puts("Logged out successfully."); break;
            default: puts("Please choose a valid option.");
        }
        if (choice >= 1 && choice <= 5) pause_screen();
    } while (choice != 6);
}

static void admin_menu(void) {
    int choice;
    do {
        puts("\n========== NOVA BANK | ADMIN ==========");
        puts("1. View all active accounts");
        puts("2. Search account");
        puts("3. Back to main menu");
        choice = read_int("Choose an option: ");
        if (choice == 1) {
            FILE *fp = fopen(ACCOUNT_FILE, "rb");
            Account a;
            int count = 0;
            if (!fp) { puts("No accounts created yet."); continue; }
            printf("\n%-10s %-24s %-16s %12s\n", "A/C No.", "Name", "Phone", "Balance");
            puts("----------------------------------------------------------------");
            while (fread(&a, sizeof a, 1, fp) == 1) {
                if (a.active) {
                    printf("%-10d %-24.24s %-16s %12.2f\n", a.account_no, a.name, a.phone, a.balance);
                    count++;
                }
            }
            fclose(fp);
            printf("Total active accounts: %d\n", count);
        } else if (choice == 2) {
            int no = read_int("Enter account number: ");
            Account a;
            if (find_account(no, &a)) show_balance(&a);
            else puts("Account not found.");
        } else if (choice != 3) puts("Please choose a valid option.");
        if (choice != 3) pause_screen();
    } while (choice != 3);
}

int main(void) {
    ensure_data_folder();
    int choice;
    for (;;) {
        puts("\n================================================");
        puts("                 NOVA BANK");
        puts("          C LANGUAGE BANKING SYSTEM");
        puts("================================================");
        puts("1. Create New Account");
        puts("2. Customer Login");
        puts("3. Admin Login");
        puts("4. Exit");
        choice = read_int("Choose an option: ");
        switch (choice) {
            case 1:
                create_account();
                pause_screen();
                break;
            case 2: {
                Account a;
                if (customer_login(&a)) customer_menu(&a);
                else pause_screen();
                break;
            }
            case 3: {
                char username[32], password[32];
                read_line("Admin username: ", username, sizeof username);
                read_line("Admin password: ", password, sizeof password);
                if (strcmp(username, "admin") == 0 && strcmp(password, "nova123") == 0)
                    admin_menu();
                else { puts("Invalid admin credentials."); pause_screen(); }
                break;
            }
            case 4:
                puts("Thank you for banking with NOVA BANK.");
                return 0;
            default:
                puts("Invalid choice. Please select 1-4.");
                pause_screen();
        }
    }
}

