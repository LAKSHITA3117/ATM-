#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

#define MAX_TRANSACTIONS 100
#define PIN 1234
#define MAX_PIN_ATTEMPTS 3

typedef struct {
    int id;
    char type[12];
    double amount;
    double balance_after;
} Transaction;

typedef struct {
    Transaction items[MAX_TRANSACTIONS];
    int top;
} TransactionStack;

static double balance = 10000.00;
static int next_transaction_id = 1;

/* Read and validate an integer from the user. */
int read_int(const char *prompt, int *value) {
    char line[128], *end;
    long parsed;

    printf("%s", prompt);
    if (!fgets(line, sizeof(line), stdin)) return 0;

    errno = 0;
    parsed = strtol(line, &end, 10);
    while (isspace((unsigned char)*end)) end++;

    if (end == line || *end != '\0' || errno == ERANGE ||
        parsed < -2147483647L - 1 || parsed > 2147483647L) {
        printf("Invalid input. Please enter a whole number.\n");
        return -1;
    }
    *value = (int)parsed;
    return 1;
}

/* Read and validate a positive monetary amount. */
int read_amount(const char *prompt, double *amount) {
    char line[128], *end;
    double parsed;

    printf("%s", prompt);
    if (!fgets(line, sizeof(line), stdin)) return 0;

    errno = 0;
    parsed = strtod(line, &end);
    while (isspace((unsigned char)*end)) end++;

    if (end == line || *end != '\0' || errno == ERANGE ||
        parsed <= 0.0 || parsed != parsed || parsed > 1000000000.0) {
        printf("Invalid amount. Enter a positive amount.\n");
        return -1;
    }
    *amount = parsed;
    return 1;
}

void initialize_stack(TransactionStack *stack) {
    stack->top = -1;
}

/* Push a transaction. If full, discard the oldest record. */
void push_transaction(TransactionStack *stack, const char *type,
                      double amount, double new_balance) {
    int i;

    if (stack->top == MAX_TRANSACTIONS - 1) {
        for (i = 1; i <= stack->top; i++)
            stack->items[i - 1] = stack->items[i];
        stack->top--;
    }

    stack->top++;
    stack->items[stack->top].id = next_transaction_id++;
    snprintf(stack->items[stack->top].type,
             sizeof(stack->items[stack->top].type), "%s", type);
    stack->items[stack->top].amount = amount;
    stack->items[stack->top].balance_after = new_balance;
}

void check_balance(void) {
    printf("\nCurrent account balance: Rs. %.2f\n", balance);
}

void deposit(TransactionStack *stack) {
    double amount;
    int status = read_amount("Enter amount to deposit (Rs.): ", &amount);

    if (status == 0) exit(0);
    if (status < 0) return;

    balance += amount;
    push_transaction(stack, "DEPOSIT", amount, balance);
    printf("Deposit successful. Updated balance: Rs. %.2f\n", balance);
}

void withdraw(TransactionStack *stack) {
    double amount;
    int status = read_amount("Enter amount to withdraw (Rs.): ", &amount);

    if (status == 0) exit(0);
    if (status < 0) return;

    if (amount > balance) {
        printf("Insufficient balance. Withdrawal cancelled.\n");
        return;
    }

    balance -= amount;
    push_transaction(stack, "WITHDRAW", amount, balance);
    printf("Please collect your cash. Updated balance: Rs. %.2f\n", balance);
}

void display_history(const TransactionStack *stack) {
    int i;

    if (stack->top == -1) {
        printf("\nNo transactions available.\n");
        return;
    }

    printf("\n--- RECENT TRANSACTION HISTORY (Newest First) ---\n");
    printf("%-8s %-12s %-14s %-14s\n",
           "ID", "TYPE", "AMOUNT (Rs.)", "BALANCE (Rs.)");

    for (i = stack->top; i >= 0; i--) {
        printf("%-8d %-12s %-14.2f %-14.2f\n",
               stack->items[i].id,
               stack->items[i].type,
               stack->items[i].amount,
               stack->items[i].balance_after);
    }
}

/* Linear search through the transaction array. */
void search_transaction(const TransactionStack *stack) {
    int target, status, i;

    if (stack->top == -1) {
        printf("\nNo transactions to search.\n");
        return;
    }

    status = read_int("Enter transaction ID to search: ", &target);
    if (status == 0) exit(0);
    if (status < 0) return;

    for (i = 0; i <= stack->top; i++) {
        if (stack->items[i].id == target) {
            printf("\nTransaction found:\n");
            printf("ID             : %d\n", stack->items[i].id);
            printf("Type           : %s\n", stack->items[i].type);
            printf("Amount         : Rs. %.2f\n", stack->items[i].amount);
            printf("Balance after  : Rs. %.2f\n",
                   stack->items[i].balance_after);
            return;
        }
    }

    printf("Transaction ID %d was not found in recent history.\n", target);
}

int verify_pin(void) {
    int entered_pin, attempts, status;

    printf("====================================\n");
    printf("          WELCOME TO ATM\n");
    printf("====================================\n");

    for (attempts = 1; attempts <= MAX_PIN_ATTEMPTS; attempts++) {
        status = read_int("Enter your 4-digit PIN: ", &entered_pin);
        if (status == 0) return 0;
        if (status < 0) continue;

        if (entered_pin == PIN) {
            printf("PIN verified successfully.\n");
            return 1;
        }

        printf("Incorrect PIN. Attempts remaining: %d\n",
               MAX_PIN_ATTEMPTS - attempts);
    }

    printf("Maximum incorrect attempts reached. Access denied.\n");
    return 0;
}

int main(void) {
    TransactionStack history;
    int choice, status;

    initialize_stack(&history);

    if (!verify_pin()) {
        printf("ATM session ended.\n");
        return 0;
    }

    do {
        printf("\n====================================\n");
        printf("             ATM MENU\n");
        printf("====================================\n");
        printf("1. Check Account Balance\n");
        printf("2. Deposit Money\n");
        printf("3. Withdraw Money\n");
        printf("4. View Transaction History\n");
        printf("5. Search Transaction by ID\n");
        printf("6. Exit\n");

        status = read_int("Enter your choice: ", &choice);
        if (status == 0) break;
        if (status < 0) continue;

        switch (choice) {
            case 1:
                check_balance();
                break;
            case 2:
                deposit(&history);
                break;
            case 3:
                withdraw(&history);
                break;
            case 4:
                display_history(&history);
                break;
            case 5:
                search_transaction(&history);
                break;
            case 6:
                printf("Thank you for using the ATM. Goodbye!\n");
                break;
            default:
                printf("Invalid choice. Please select 1 to 6.\n");
        }
    } while (choice != 6);

    return 0;
}
