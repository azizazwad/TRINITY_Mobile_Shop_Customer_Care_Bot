# Test input scripts

Each file is a complete program session: the lines are typed into the program one after another,
and every script ends by choosing `0. Exit`. Run each script in an **empty folder** so it starts
with the built-in catalog and no customers or orders.

| Script | What it tests |
|---|---|
| `01_search_input.txt` | Search by Product ID, model name, model number and chipset; other brands; unsold iPhone models; empty and unknown searches |
| `02_catalog_compare_pages_input.txt` | Catalog and detail view, comparison (valid, same phone, invalid and cancelled IDs), invalid menu input, information pages |
| `03_accounts_orders_input.txt` | Registration validation and duplicates, login and logout, orders (stock, quantity, delivery, pickup, cancel), order history, warranty check, failed login |
| `04_mikey_input.txt` | 118 questions to the Mikey chatbot covering every topic, including Bengali text and nonsense input |

## Windows (Command Prompt)

```bat
mkdir testrun
cd testrun
..\main.exe < ..\tests\03_accounts_orders_input.txt > result_03.txt
```

## Linux / macOS

```sh
mkdir testrun && cd testrun
../main < ../tests/03_accounts_orders_input.txt > result_03.txt
```

When input comes from a file, passwords are read as normal lines (they are hidden only when typed
at the keyboard). Open the result file to check the output. Script 03 expects an empty folder,
because it registers the mobile number 01712345678 and creates orders ORD-000001 to ORD-000003.
