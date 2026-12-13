# TRINITY MOBILE SHOP | Customer Care Bot

A university-level **C Programming Software Development Project**: a console application for an
Apple iPhone shop. It uses only standard C (structures, functions, arrays, loops, conditions,
pointers and file handling) and stores its records in local binary files. It does not connect to
the internet, a payment service, a database or any AI service.

## Shop information

| Item | Details |
|---|---|
| Shop name | TRINITY MOBILE SHOP |
| Address | Jamjam Tower, Uttara, Dhaka, Bangladesh |
| Contact number | 01712345678 |
| Opening hours | 9:00 AM - 12:00 AM (Midnight) |
| Weekly holiday | Wednesday |
| Owners / team members | Zihadul Islam Alif (01575078966), Aziz Azwad (01786-327547), Rony Sarkar (01889-895841) |

All contact numbers are fictional demonstration numbers for this academic project. They are written
with English digits because the program and the Mikey chatbot are English-only, and the default
Windows console font cannot display Bengali digits. Shop details are `#define` constants near the
top of `main.c` (`SHOP_NAME`, `SHOP_ADDRESS`, `SHOP_PHONE`, ...) and the owners are in the `OWNERS`
array.

## Build and run

Windows with GCC/MinGW (VS Code: *Terminal > Run Build Task* uses the same command):

```powershell
gcc -std=c99 -Wall -Wextra main.c -lbcrypt -o main.exe
.\main.exe
```

Linux/macOS (needs the OpenSSL development package, e.g. `libssl-dev`):

```sh
gcc -std=c99 -Wall -Wextra main.c -lcrypto -o main
./main
```

The program compiles with no warnings using `-std=c99 -Wall -Wextra -pedantic`.

## Home menu

| Option | Feature |
|---|---|
| 1 | Browse all iPhones & prices (grouped catalog table, then full specifications by Product ID) |
| 2 | Search for an iPhone by Product ID, model name, model number or chipset |
| 3 | Compare two iPhones side by side |
| 4 | Register customer account |
| 5 | Customer login / logout (shows the account details when signed in) |
| 6 | Place an order (login required) |
| 7 | All order history (login required) |
| 8 | Chat with Mikey, the customer care chatbot |
| 9 | Shop information & location (includes an open/closed status from the computer's clock) |
| 10 | Owner information |
| 11 | Our services |
| 12 | Return & refund policy |
| 13 | Warranty information & warranty status check (by IMEI or Warranty ID) |
| 0 | Exit |

## Features

### iPhone catalog (15 models)

| Family | Models (Product ID) |
|---|---|
| iPhone 18 Pro & iPhone Duo (2026) | 18 Pro (1), 18 Pro Max (2), Duo (3) |
| iPhone 17 & iPhone Air (2025-2026) | 17e (4), 17 (5), Air (6), 17 Pro (7), 17 Pro Max (8) |
| iPhone 16 (2024-2025) | 16e (9), 16 (10), 16 Plus (11), 16 Pro (12), 16 Pro Max (13) |
| iPhone 15 (2023) | 15 (14), 15 Plus (15) |

Each product has: Product ID, model, price (BDT), RAM, storage, colors, display size, display type,
processor, rear camera, front camera, battery, charging, OS, network, weight, warranty and stock.

- **Specifications** are taken from Apple's official technical specifications for the international
  (nano-SIM + eSIM) models, which differ slightly from US eSIM-only models in weight and battery.
- **RAM** is not published by Apple. The values shown are the figures reported from Apple's Xcode
  developer tools; the iPhone Duo's RAM has not been confirmed, so it is shown as "not disclosed".
- **Prices are TRINITY shop estimates, not official Apple prices.** Each price is Apple's US launch
  price for the base storage model multiplied by **124.61 BDT per USD** (Bangladesh Bank weighted
  average rate, 9 December 2026), rounded to the nearest Tk 100. To change all prices, edit
  `USD_TO_BDT` in `main.c` and delete `products.dat`.
- Stock levels are demonstration values. iPhone 15 Plus starts at 0 to demonstrate the
  "out of stock" handling.

### Search

Type a Product ID (`5`, `id 5`), a model name (`Air`, `16 Pro Max`, `iphone16promax`), a model
number (`17` finds every iPhone 17 model) or a chipset (`A19`, `A18 Pro`). If the customer searches
for another brand (Samsung, Xiaomi, Vivo, Oppo, OnePlus, Realme, Google Pixel, Walton and others) or
a non-iPhone Apple product (iPad, MacBook, AirPods...), the program explains that the shop
exclusively sells Apple iPhones, for example:

> Sorry! Samsung phones are currently not available at TRINITY MOBILE SHOP. We exclusively offer Apple iPhones.

iPhone models the shop does not sell (for example "iPhone 14" or "iPhone 15 Pro") get a
"not available" message instead of an empty result.

### Customer accounts

- Registration asks for full name, Bangladeshi mobile number, email address, password, confirm
  password and delivery address. Every field is validated, and each mobile number and email address
  can be registered only once.
- Passwords (10-128 characters) are hidden while typing and stored only as salted PBKDF2-HMAC-SHA256
  hashes (250,000 iterations): Windows uses the system BCrypt library and Linux/macOS use OpenSSL.
- Login allows 3 attempts. A login lasts until logout (option 5) or until the program closes.

### Orders

1. Log in. 2. Choose an iPhone by Product ID (out-of-stock models are refused). 3. Choose a color and
quantity (1-5, never more than the stock). 4. Choose home delivery (Tk 100) or free shop pickup.
5. Use the saved address or enter another one. 6. Check the order summary and total. 7. Confirm.

The receipt shows the Order ID, customer name and mobile, product, storage, color, quantity, unit
price, subtotal, delivery information, total, order date, the warranty period and valid-until date,
the Warranty ID and IMEI of every phone, and where to get the warranty card. Stock is reduced and
saved after each successful order. If any file cannot be saved, the earlier changes are restored so
stock, orders and warranties always stay consistent.

IMEI numbers are system-generated **test IMEIs** (they start with "00", the code reserved for test
IMEIs, and have a valid check digit). In a real shop the IMEI would be read from the phone box.

### Warranty and returns

- One-year warranty on every phone, with a physical warranty card showing the product details,
  IMEI/serial number, purchase date and warranty validity. Shop pickup: collect the card from the
  shop. Home delivery: receive it from the delivery person.
- Return period: 7 days from purchase or delivery. Physically damaged products are not eligible for
  return. The original receipt and warranty card are required for warranty support.

### Mikey, the customer care chatbot

Mikey is a **rule-based (keyword) chatbot, not an AI**. It understands and replies in English only.
Questions in other scripts (such as Bengali) get a polite English-only message. It answers:

- Shop information: name, address, contact numbers, opening hours, weekly holiday, owners, "is the
  shop open now?" and "are you open on Friday?"
- Products: models, prices, specifications, RAM, storage, camera, battery, charging, colors, stock,
  budget suggestions ("best iPhone under 100k", "within 1.5 lakh") and quick comparisons
  ("iPhone 16 vs 17")
- Customer help: how to register, log in, log out, place an order, check order history, compare
  and search
- Delivery and shop pickup, warranty, warranty card and claims, return and refund policy
- Basic troubleshooting: battery, charging, overheating, mobile network, Wi-Fi, display, camera,
  speaker and software problems
- Greetings, thanks, help and goodbye. Other brands get the "not available" message. Anything it
  cannot understand gets: *"I'm sorry, I couldn't understand your question. Please try asking in a
  different way or contact our customer support team."*

Type `back`, `menu`, `exit`, `bye` or `0` to leave the chat.

## Data files

The program creates these files in the folder it is run from:

| File | Contents |
|---|---|
| `products.dat` | Catalog with the current stock levels |
| `accounts.dat` | Customer accounts (password hashes only, never plain passwords) |
| `orders.dat` | Orders |
| `warranties.dat` | One warranty record (with IMEI) per phone sold |

Every file starts with a version tag. Files from the previous version are handled safely:
`accounts.dat` is converted automatically (old passwords keep working; the original is kept as
`accounts.dat.v1.bak`), while old `orders.dat` and `warranties.dat` files are kept as `.bak` copies
and new files are started. Delete the `.dat` files to reset the shop to its starting stock.

Names, phone numbers, email and delivery addresses are not encrypted. Use sample data only. This
local demo is not suitable for real customer or payment data.

## Project files

| File | Purpose |
|---|---|
| `main.c` | Complete source code, divided into commented sections |
| `main.exe` | Windows build of the current source |
| `CHANGES.md` | Change summary: bugs fixed, improvements, added information, limitations |
| `TESTING.md` | Testing report |
| `tests/` | Input scripts used for the tests (see `tests/README.md`) |
| `.vscode/` | VS Code build and run tasks |

Source sections in `main.c`: shop configuration, data structures, input helpers, text helpers,
formatting and drawing, file helpers, shop information pages, product catalog, brand restriction,
search, comparison, customers, orders and warranties, the Mikey chatbot, and the main menu.

## Sources

[Apple iPhone 18 Pro specs](https://www.apple.com/me/iphone-18-pro/specs/),
[iPhone Duo specs](https://www.apple.com/me/iphone-duo/specs/),
[iPhone 17 specs](https://www.apple.com/me/iphone-17/specs/),
[iPhone 17 Pro specs](https://www.apple.com/kz/iphone-17-pro/specs/),
[iPhone Air specs](https://www.apple.com/kg/iphone-air/specs/),
[iPhone 17e specs](https://support.apple.com/en-my/126470),
[iPhone 16 specs](https://www.apple.com/am/iphone-16/),
[iPhone 16 Pro specs](https://www.apple.com/mt/iphone-16-pro/specs),
[iPhone 16e specs](https://www.apple.com/za/iphone-16e/specs),
[iPhone 15 specs](https://www.apple.com/kw/iphone-15/specs),
[iPhone 17 family US prices](https://www.macrumors.com/2025/09/12/how-much-does-each-iphone-17-model-cost/),
[iPhone 17e announcement](https://www.apple.com/newsroom/2026/03/apple-introduces-iphone-17e/),
[iPhone 18 Pro RAM (Xcode)](https://macrumors.com/2026/09/09/iphone-18-pro-and-pro-max-ram/),
[Bangladesh Bank exchange rate, 9 Dec 2026](https://www.bb.org.bd/econdata/exchange_rate/exchange_rate_09_12_2026.pdf).
