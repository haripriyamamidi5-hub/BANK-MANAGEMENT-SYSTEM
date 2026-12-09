# NOVA BANK — C Only Bank Management System

A console-based bank management system written in **standard C only**.

## Technology
- C language (standard library)
- File handling (`fopen`, `fread`, `fwrite`, `fseek`)
- No Python, GTK, SQLite, database server, or third-party C libraries

## Features
- Create customer account
- Customer login using account number and PIN
- Balance enquiry
- Deposit and withdrawal
- Transfer between accounts
- Mini statement
- Admin account directory and account search
- Persistent data stored in `data/accounts.dat` and `data/transactions.dat`

## Admin demo login
- Username: `admin`
- Password: `nova123`

## Compile and run on Windows (MinGW GCC)
Open PowerShell or CMD in this folder:

```bat
gcc -std=c11 -Wall -Wextra -pedantic src\main.c -o nova_bank.exe
nova_bank.exe
```

Or double-click `build_and_run.bat`.

## Compile and run on Linux / macOS
```sh
gcc -std=c11 -Wall -Wextra -pedantic src/main.c -o nova_bank
./nova_bank
```

## Important notes
- Run the program from the project folder so the `data` folder is created in the correct location.
- The account and transaction files are binary files created automatically.
- This is an educational hackathon project, not production banking software. PINs are stored as plain text in the local data file; do not use real banking credentials or real customer data.
- Back up the `data` folder before moving or deleting the project.
