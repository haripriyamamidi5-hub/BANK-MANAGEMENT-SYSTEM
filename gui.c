
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Use existing banking backend */
#define main nova_console_main
#include "main.c"
#undef main

static GtkWidget *window;
static GtkWidget *content;
static Account logged_account;

static void clear_content(void)
{
    GList *children = gtk_container_get_children(
        GTK_CONTAINER(content));

    for (GList *item = children; item != NULL; item = item->next)
        gtk_widget_destroy(GTK_WIDGET(item));

    g_list_free(children);
}

static void show_message(const char *message)
{
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(window),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "%s",
        message);

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static GtkWidget *make_button(const char *text,
                              GCallback callback)
{
    GtkWidget *button = gtk_button_new_with_label(text);

    gtk_widget_set_size_request(button, 240, 42);

    g_signal_connect(button, "clicked", callback, NULL);

    return button;
}

static void show_dashboard(void);

static void balance_clicked(GtkWidget *widget, gpointer data)
{
    char message[200];

    if (!find_account(logged_account.account_no, &logged_account))
    {
        show_message("Account not found.");
        return;
    }

    snprintf(message, sizeof(message),
             "Account Number: %d\nName: %s\nAvailable Balance: Rs. %.2f",
             logged_account.account_no,
             logged_account.name,
             logged_account.balance);

    show_message(message);
}

static void transaction_dialog(const char *type)
{
    GtkWidget *dialog;
    GtkWidget *entry;
    GtkWidget *box;
    GtkWidget *label;

    dialog = gtk_dialog_new_with_buttons(
        type,
        GTK_WINDOW(window),
        GTK_DIALOG_MODAL,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Submit", GTK_RESPONSE_OK,
        NULL);

    box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

    label = gtk_label_new("Enter amount:");
    entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Amount");

    gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(box), entry, FALSE, FALSE, 8);

    gtk_widget_show_all(dialog);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK)
    {
        double amount = atof(
            gtk_entry_get_text(GTK_ENTRY(entry)));

        if (amount <= 0)
        {
            show_message("Enter a valid amount.");
        }
        else
        {
            Account current;

            if (!find_account(logged_account.account_no, &current))
            {
                show_message("Account not found.");
            }
            else if (strcmp(type, "Deposit") == 0)
            {
                current.balance += amount;

                if (update_account(&current))
                {
                    logged_account = current;
                    add_transaction(current.account_no,
                                    "Deposit", amount,
                                    "GUI deposit");
                    show_message("Deposit successful.");
                }
                else
                {
                    show_message("Deposit failed.");
                }
            }
            else if (strcmp(type, "Withdraw") == 0)
            {
                if (amount > current.balance)
                {
                    show_message("Insufficient balance.");
                }
                else
                {
                    current.balance -= amount;

                    if (update_account(&current))
                    {
                        logged_account = current;
                        add_transaction(current.account_no,
                                        "Withdraw", amount,
                                        "GUI withdrawal");
                        show_message("Withdrawal successful.");
                    }
                    else
                    {
                        show_message("Withdrawal failed.");
                    }
                }
            }
        }
    }

    gtk_widget_destroy(dialog);
}

static void deposit_clicked(GtkWidget *widget, gpointer data)
{
    transaction_dialog("Deposit");
}

static void withdraw_clicked(GtkWidget *widget, gpointer data)
{
    transaction_dialog("Withdraw");
}

static void transfer_clicked(GtkWidget *widget, gpointer data)
{
    GtkWidget *dialog;
    GtkWidget *box;
    GtkWidget *receiver_entry;
    GtkWidget *amount_entry;

    dialog = gtk_dialog_new_with_buttons(
        "Transfer Money",
        GTK_WINDOW(window),
        GTK_DIALOG_MODAL,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Transfer", GTK_RESPONSE_OK,
        NULL);

    box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

    receiver_entry = gtk_entry_new();
    amount_entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(receiver_entry), "Receiver Account Number");

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(amount_entry), "Amount");

    gtk_box_pack_start(GTK_BOX(box), receiver_entry, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(box), amount_entry, FALSE, FALSE, 8);

    gtk_widget_show_all(dialog);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK)
    {
        int receiver_no = atoi(
            gtk_entry_get_text(GTK_ENTRY(receiver_entry)));

        double amount = atof(
            gtk_entry_get_text(GTK_ENTRY(amount_entry)));

        Account sender;
        Account receiver;

        if (receiver_no <= 0 || amount <= 0)
        {
            show_message("Enter valid account number and amount.");
        }
        else if (receiver_no == logged_account.account_no)
        {
            show_message("Cannot transfer to the same account.");
        }
        else if (!find_account(logged_account.account_no, &sender) ||
                 !find_account(receiver_no, &receiver))
        {
            show_message("Account not found.");
        }
        else if (!sender.active || !receiver.active)
        {
            show_message("Account is inactive.");
        }
        else if (sender.balance < amount)
        {
            show_message("Insufficient balance.");
        }
        else
        {
            Account sender_before = sender;

            sender.balance -= amount;
            receiver.balance += amount;

            if (!update_account(&sender))
            {
                show_message("Transfer failed.");
            }
            else if (!update_account(&receiver))
            {
                update_account(&sender_before);
                show_message("Transfer failed. Sender balance restored.");
            }
            else
            {
                logged_account = sender;

                add_transaction(sender.account_no,
                                "Transfer", amount,
                                "Money transferred");

                add_transaction(receiver.account_no,
                                "Received", amount,
                                "Money received");

                show_message("Transfer successful.");
            }
        }
    }

    gtk_widget_destroy(dialog);
}

static void logout_clicked(GtkWidget *widget, gpointer data);

static void show_dashboard(void)
{
    GtkWidget *title;
    GtkWidget *label;

    clear_content();

    title = gtk_label_new("NOVA BANK - CUSTOMER DASHBOARD");
    gtk_box_pack_start(GTK_BOX(content), title, FALSE, FALSE, 15);

    char welcome[150];

    snprintf(welcome, sizeof(welcome),
             "Welcome, %s", logged_account.name);

    label = gtk_label_new(welcome);
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 10);

    gtk_box_pack_start(GTK_BOX(content),
        make_button("Balance Enquiry",
                    G_CALLBACK(balance_clicked)),
        FALSE, FALSE, 6);

    gtk_box_pack_start(GTK_BOX(content),
        make_button("Deposit Money",
                    G_CALLBACK(deposit_clicked)),
        FALSE, FALSE, 6);

    gtk_box_pack_start(GTK_BOX(content),
        make_button("Withdraw Money",
                    G_CALLBACK(withdraw_clicked)),
        FALSE, FALSE, 6);

    gtk_box_pack_start(GTK_BOX(content),
        make_button("Transfer Money",
                    G_CALLBACK(transfer_clicked)),
        FALSE, FALSE, 6);

    gtk_box_pack_start(GTK_BOX(content),
        make_button("Logout",
                    G_CALLBACK(logout_clicked)),
        FALSE, FALSE, 6);

    gtk_widget_show_all(content);
}

static void login_clicked(GtkWidget *widget, gpointer data)
{
    GtkWidget **entries = data;

    const char *account_text =
        gtk_entry_get_text(GTK_ENTRY(entries[0]));

    const char *pin_text =
        gtk_entry_get_text(GTK_ENTRY(entries[1]));

    int account_no = atoi(account_text);

    if (account_no <= 0 || strlen(pin_text) == 0)
    {
        show_message("Enter account number and PIN.");
        return;
    }

    if (!find_account(account_no, &logged_account))
    {
        show_message("Account not found.");
        return;
    }

    if (!logged_account.active ||
        strcmp(logged_account.pin, pin_text) != 0)
    {
        show_message("Invalid PIN or inactive account.");
        return;
    }

    show_dashboard();
}

static void register_clicked(GtkWidget *widget, gpointer data)
{
    GtkWidget *dialog;
    GtkWidget *box;
    GtkWidget *name_entry;
    GtkWidget *phone_entry;
    GtkWidget *pin_entry;

    dialog = gtk_dialog_new_with_buttons(
        "Create Account",
        GTK_WINDOW(window),
        GTK_DIALOG_MODAL,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Register", GTK_RESPONSE_OK,
        NULL);

    box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

    name_entry = gtk_entry_new();
    phone_entry = gtk_entry_new();
    pin_entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(GTK_ENTRY(name_entry), "Full Name");
    gtk_entry_set_placeholder_text(GTK_ENTRY(phone_entry), "Phone Number");
    gtk_entry_set_placeholder_text(GTK_ENTRY(pin_entry), "Create PIN");

    gtk_entry_set_visibility(GTK_ENTRY(pin_entry), FALSE);

    gtk_box_pack_start(GTK_BOX(box), name_entry, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(box), phone_entry, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(box), pin_entry, FALSE, FALSE, 8);

    gtk_widget_show_all(dialog);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK)
    {
        const char *name = gtk_entry_get_text(GTK_ENTRY(name_entry));
        const char *phone = gtk_entry_get_text(GTK_ENTRY(phone_entry));
        const char *pin = gtk_entry_get_text(GTK_ENTRY(pin_entry));

        if (strlen(name) == 0 ||
            strlen(phone) == 0 ||
            strlen(pin) == 0)
        {
            show_message("All fields are required.");
        }
        else if (phone_exists(phone))
        {
            show_message("Phone number already registered.");
        }
        else
        {
            Account account = {0};

            account.account_no = next_account_number();

            if (account.account_no <= 0)
            {
                show_message("Could not generate account number.");
            }
            else
            {
                g_strlcpy(account.name, name, sizeof(account.name));
                g_strlcpy(account.phone, phone, sizeof(account.phone));
                g_strlcpy(account.pin, pin, sizeof(account.pin));

                account.balance = 0;
                account.active = 1;

                if (save_new_account(&account))
                {
                    char message[150];

                    snprintf(message, sizeof(message),
                             "Registration successful!\nYour account number: %d",
                             account.account_no);

                    show_message(message);
                }
                else
                {
                    show_message("Registration failed.");
                }
            }
        }
    }

    gtk_widget_destroy(dialog);
}

static void logout_clicked(GtkWidget *widget, gpointer data)
{
    clear_content();

    show_message("Logged out successfully.");

    gtk_widget_show_all(content);
}

static void admin_clicked(GtkWidget *widget, gpointer data)
{
    GtkWidget *dialog;
    GtkWidget *box;
    GtkWidget *user_entry;
    GtkWidget *pass_entry;

    dialog = gtk_dialog_new_with_buttons(
        "Admin Login",
        GTK_WINDOW(window),
        GTK_DIALOG_MODAL,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Login", GTK_RESPONSE_OK,
        NULL);

    box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

    user_entry = gtk_entry_new();
    pass_entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(GTK_ENTRY(user_entry), "Username");
    gtk_entry_set_placeholder_text(GTK_ENTRY(pass_entry), "Password");

    gtk_entry_set_visibility(GTK_ENTRY(pass_entry), FALSE);

    gtk_box_pack_start(GTK_BOX(box), user_entry, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(box), pass_entry, FALSE, FALSE, 8);

    gtk_widget_show_all(dialog);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK)
    {
        const char *username =
            gtk_entry_get_text(GTK_ENTRY(user_entry));

        const char *password =
            gtk_entry_get_text(GTK_ENTRY(pass_entry));

        if (strcmp(username, "admin") == 0 &&
            strcmp(password, "nova123") == 0)
        {
            show_message("Admin login successful.");
        }
        else
        {
            show_message("Invalid admin credentials.");
        }
    }

    gtk_widget_destroy(dialog);
}

static void show_login(void)
{
    GtkWidget *title;
    GtkWidget *account_entry;
    GtkWidget *pin_entry;
    GtkWidget *login_button;
    GtkWidget *register_button;
    GtkWidget *admin_button;

    clear_content();

    title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title),
        "<span size='xx-large' weight='bold' foreground='#15345B'>NOVA BANK</span>");

    gtk_box_pack_start(GTK_BOX(content), title, FALSE, FALSE, 25);

    account_entry = gtk_entry_new();
    pin_entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(account_entry), "Account Number");

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(pin_entry), "PIN");

    gtk_entry_set_visibility(GTK_ENTRY(pin_entry), FALSE);

    gtk_box_pack_start(GTK_BOX(content), account_entry,
                       FALSE, FALSE, 8);

    gtk_box_pack_start(GTK_BOX(content), pin_entry,
                       FALSE, FALSE, 8);

    GtkWidget **entries = g_new(GtkWidget *, 2);
    entries[0] = account_entry;
    entries[1] = pin_entry;

    login_button = gtk_button_new_with_label("CUSTOMER LOGIN");

    gtk_widget_set_size_request(login_button, 240, 42);

    g_signal_connect(login_button, "clicked",
                   G_CALLBACK(login_clicked), entries);

    gtk_box_pack_start(GTK_BOX(content), login_button,
                       FALSE, FALSE, 8);

    register_button = make_button("CREATE ACCOUNT",
                                  G_CALLBACK(register_clicked));

    gtk_box_pack_start(GTK_BOX(content), register_button,
                       FALSE, FALSE, 8);

    admin_button = make_button("ADMIN LOGIN",
                               G_CALLBACK(admin_clicked));

    gtk_box_pack_start(GTK_BOX(content), admin_button,
                       FALSE, FALSE, 8);

    gtk_widget_show_all(content);
}

int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);

    ensure_data_folder();

    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    gtk_window_set_title(GTK_WINDOW(window), "NOVA BANK");
    gtk_window_set_default_size(GTK_WINDOW(window), 650, 600);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);

    g_signal_connect(window, "destroy",
                     G_CALLBACK(gtk_main_quit), NULL);

    content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);

    gtk_container_set_border_width(GTK_CONTAINER(content), 30);

    gtk_container_add(GTK_CONTAINER(window), content);

    show_login();

    gtk_widget_show_all(window);

    gtk_main();

    return 0;
}
