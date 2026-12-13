# TRINITY MOBILE SHOP - Testing Report

## Test environment

| Item | Details |
|---|---|
| Linux compiler | GCC 13.3 (Ubuntu 24.04) with OpenSSL `libcrypto` |
| Windows compiler | MinGW-w64 GCC 13 cross-compiler (`x86_64-w64-mingw32-gcc`) with `bcrypt` |
| Memory checking | A separate build with AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) was used for **all** functional tests |
| Method | Each test typed a full session into the program from an input file (see `tests/`), saved the output and checked it. Each test started from an empty folder unless it tested saved data. |
| Date | 13 December 2026 |

## 1. Compilation

| Build | Command | Result |
|---|---|---|
| Linux | `gcc -std=c99 -Wall -Wextra -pedantic -O2 main.c -lcrypto` | **Pass** - 0 errors, 0 warnings |
| Windows | `x86_64-w64-mingw32-gcc -std=c99 -Wall -Wextra -pedantic -O2 main.c -lbcrypt` | **Pass** - 0 errors, 0 warnings |
| Sanitizer build | `gcc -std=c99 -Wall -Wextra -g -fsanitize=address,undefined main.c -lcrypto` | **Pass** - 0 memory or undefined-behaviour errors in any test run |

The first build of the new code produced 3 warnings (an unused helper and two `snprintf` size
warnings); these were fixed before testing.

## 2. Functional tests

**Result key:** Pass = the output was checked and matched the expected behaviour.

### Catalog, search and compare

| ID | Test | Input | Expected | Result |
|---|---|---|---|---|
| C1 | Browse catalog | Option 1 | Grouped table of 15 iPhones with ID, price, RAM, storage, stock | Pass |
| C2 | Product details | IDs 1 and 3 | Full card with all 18 fields | Pass |
| C3 | Invalid detail ID | `99`, `abc` | Error message, asks again | Pass |
| S1 | Search by Product ID | `5`, `id 3`, `1` | Exactly that iPhone (iPhone 17, Duo, 18 Pro) | Pass |
| S2 | Search by model number | `16` | 16e, 16, 16 Plus, 16 Pro, 16 Pro Max | Pass |
| S3 | Search by chipset | `A19`; `A18 Pro` | 5 A19/A19 Pro models; 16 Pro and 16 Pro Max | Pass |
| S4 | Search by model name | `Air`, `pro max`, `iphone16promax` | Air; three Pro Max models; 16 Pro Max | Pass |
| S5 | Number = ID and model | `15` | iPhone 15 and 15 Plus (Product ID 15 noted) | Pass |
| S6 | Other brands | Samsung Galaxy S24, Xiaomi Redmi, Vivo, OnePlus, Google Pixel, Walton | "Sorry! *Brand* phones are currently not available at TRINITY MOBILE SHOP. We exclusively offer Apple iPhones." | Pass |
| S7 | Non-iPhone Apple product | `iPad Pro` | "Sorry! iPads are currently not available..." | Pass |
| S8 | iPhone not sold | `iPhone 14`, `15 pro`, `iphone se` | "Sorry! iPhone 14 / 15 Pro / SE is currently not available..." | Pass (after fix, see section 3) |
| S9 | Unknown / empty search | `xyz`, empty line | "No match found" / "You did not type a search word" | Pass |
| P1 | Compare two iPhones | IDs 5 and 6; 1 and 3 | 15 aligned rows, green best values, summary | Pass |
| P2 | Compare same phone | 1 and 1 | "Please choose a different iPhone", asks again | Pass |
| P3 | Compare invalid / cancel | `99`, `abc`, `0` | Error and re-prompt; 0 cancels | Pass |

### Accounts

| ID | Test | Input | Expected | Result |
|---|---|---|---|---|
| A1 | Login with no accounts | Option 5 on empty folder | "No customer accounts" | Pass |
| A2 | Invalid name | `R2D2` | Rejected, asks again | Pass |
| A3 | Invalid mobile | `12345`, `01234567890` | Rejected, asks again | Pass |
| A4 | Invalid email | `rahim@`, `rahim@mail` | Rejected, asks again | Pass |
| A5 | Short password | `short` | "Must be 10-128 characters", asks again | Pass |
| A6 | Passwords do not match | two different passwords | "Do not match", asks again | Pass |
| A7 | Short address | `Dhaka` | Rejected, asks again | Pass |
| A8 | Successful registration | valid details | "Account created successfully" | Pass |
| A9 | Duplicate mobile | `+880 1712-345678` (same number, other format) | "Already registered", asks for another number | Pass |
| A10 | Duplicate email | `RAHIM@example.com` (different case) | "Already registered", asks again | Pass |
| A11 | Cancel registration | Empty line | "Registration cancelled" | Pass |
| A12 | Wrong then right password | | "Incorrect (Attempt 1 of 3)", then "Welcome, Rahim Uddin!" | Pass |
| A13 | Register while logged in | Option 4 | "Already signed in" | Pass |
| A14 | Account page and logout | Option 5, then 1 | Details shown, "You have been logged out" | Pass |
| A15 | 3 failed logins | Unknown number, 2 wrong passwords | "Login failed - too many incorrect attempts" | Pass |
| A16 | Password storage | Inspect `accounts.dat` | Plain password not present | Pass |
| A17 | Hidden password typing | Real terminal (pseudo-terminal test) | Password not shown on screen, login works | Pass |

### Orders, stock, history and warranty

| ID | Test | Input | Expected | Result |
|---|---|---|---|---|
| O1 | Order without login | Option 6 | "Login required" | Pass |
| O2 | Out-of-stock model | Product 15 (stock 0) | "Out of stock", asks for another ID | Pass |
| O3 | Quantity above limit | `6` | Rejected (1-5 allowed) | Pass |
| O4 | Quantity limited by stock | iPhone Duo (stock 3) | Prompt allows 1-3 only | Pass |
| O5 | Home delivery, saved address | iPhone 17 x 2 | Total Tk 199,300 (2 x 99,600 + 100) | Pass |
| O6 | Shop pickup | iPhone Duo x 3 | Total Tk 747,300, no fee | Pass |
| O7 | Different address | Invalid then valid address | Rejected, then saved on receipt | Pass |
| O8 | Cancel at confirmation | `0` | "Order cancelled. Nothing was charged or saved." | Pass |
| O9 | Receipt contents | | Order ID, name, mobile, product, storage, color, quantity, unit price, subtotal, delivery, total, date, warranty period, valid-until, Warranty ID + IMEI per phone, warranty card instructions | Pass |
| O10 | Stock after orders | Restart program, option 1 | iPhone 17: 10 to 8; Duo: 3 to "Out of stock" | Pass |
| O11 | Receipt arithmetic | All 7 receipts from the tests | Subtotal = unit x quantity; total = subtotal + fee | Pass (checked by a separate script) |
| O12 | IMEI check digits | All generated IMEIs | Valid Luhn check digit | Pass (checked by a separate script) |
| O13 | Maximum quantity | iPhone 17 Pro x 5 | Order placed; stock 8 to 3 | Pass |
| H1 | History without login | Option 7 | "Login required" | Pass |
| H2 | History table | Logged in, 3 orders | Table, "Orders: 3, Phones: 6, Total spent: Tk 1,096,100" | Pass |
| H3 | View receipt | `ORD-000001`, `2` | Correct receipts | Pass |
| H4 | Unknown order | `99`, `abc` | "No order with that ID" | Pass |
| H5 | Privacy | Second customer opens history | "No products purchased" (cannot see other customer's orders) | Pass |
| W1 | Warranty by ID | `WAR-000002-3` | Product, IMEI, dates, "ACTIVE (365 days left)" | Pass |
| W2 | Warranty by IMEI | `0026 0000 0100 029` (with spaces) | Matching warranty | Pass |
| W3 | Invalid IMEI | Wrong check digit | "Invalid IMEI" | Pass |
| W4 | Unknown warranty | `WAR-999999` | "Warranty not found" | Pass |

### Information pages and input handling

| ID | Test | Expected | Result |
|---|---|---|---|
| I1 | Shop information (9) | Name, address, contact, hours, holiday, open/closed status, location | Pass |
| I2 | Owner information (10) | 3 owners with contact numbers | Pass |
| I3 | Services (11) | 10 services with descriptions | Pass |
| I4 | Return & refund (12) | 7-day period and the 5 rules | Pass |
| I5 | Warranty information (13) | 1-year policy, card rules, claim steps | Pass |
| E1 | Invalid menu input | `abc`, `99`, `-1`, empty, `1.5` give "Please enter a number from 0 to 13" | Pass |
| E2 | Over-long input (300 characters) | Discarded with a message at the menu and in chat; no crash | Pass |
| E3 | Input ends during a prompt | Program says "Input closed" and exits cleanly | Pass |

### Saved data from the previous version

| ID | Test | Expected | Result |
|---|---|---|---|
| M1 | Old account file (made with the original program) | Converted automatically; old password still works; backup kept as `accounts.dat.v1.bak` | Pass |
| M2 | Old order and warranty files | Moved to `.bak` files with a notice; new files started; nothing misread | Pass |
| M3 | Old catalog file | Replaced with the new 15-model catalog | Pass |
| M4 | Converted customer orders home delivery | No saved address, so the address is asked for | Pass |

### Mikey chatbot

118 questions were asked (`tests/04_mikey_input.txt`). Every question got an answer, and every
answer was read and checked.

| Category | Example questions | Result |
|---|---|---|
| A. Shop information | shop name, address, contact number, opening hours, "what time do you close", weekly holiday, "are you open on Wednesday/Friday", "is the shop open now", owners, "is there a manager" | Pass |
| B. Product information | models, price list, "how much is the iPhone 17?", "iphone16promax price", RAM, storage, camera, battery, MagSafe, stock (in stock / out of stock), colors, specs, best battery, best camera, cheapest, "best iPhone under 100k", "within 1.5 lakh", "iPhone 16 vs 17" | Pass |
| C. Customer assistance | how to order, buy, register, sign up, log in, log out, forgot password, order history, compare, search | Pass |
| D. Delivery | deliver, delivery charge, delivery time, shop pickup | Pass |
| E. Warranty | warranty, warranty on a model, warranty card, home-delivery warranty card, claim process | Pass |
| F. Return & refund | return policy, refund, returning a damaged phone | Pass |
| G. Technical support | battery drain, charging, overheating, no signal, Wi-Fi, slow internet, screen flicker, touch screen, blurry camera, low speaker sound, slow/freezing phone, apps crashing, "my phone has a problem" | Pass |
| H. General conversation | hi, hello, good morning, how are you, who are you, thanks, ok, help, bye | Pass |
| Brand restriction | Samsung, Xiaomi, "OnePlus or Vivo", "Samsung and iPad", AirPods | Pass |
| Unsold iPhone models | "do you sell iPhone 14", "iPhone 15 Pro price" | Pass |
| Unknown questions | "asdfgh qwerty", "what is the meaning of life" | Pass - required "I'm sorry, I couldn't understand your question..." message |
| Bengali input | "আমি একটি আইফোন কিনতে চাই" | Pass - English-only message; no attempt to understand Bengali |

## 3. Problems found during testing (all fixed and re-tested)

| # | Problem | Fix | Re-test |
|---|---|---|---|
| 1 | Search "iPhone 14" showed Product ID 14 (iPhone 15) instead of "not available". | When "iPhone" is typed, the number is treated as a model number, not a Product ID. | Pass |
| 2 | Search "iphone se" showed the general "no match" box. | Any unmatched query containing "iPhone" gets the "not available" message. | Pass |
| 3 | Mikey: "are you open on Wednesday" was answered with the current open/closed status. | Questions naming a weekday get a yes/no answer for that day. | Pass |
| 4 | Mikey: the open-status sentence repeated "now". | Wording fixed. | Pass |
| 5 | Mikey: "how much RAM does iPhone Duo have" also printed price and stock. | "how much" and "have" only mean price/stock when no other detail is asked. | Pass |
| 6 | Mikey: "my phone has a problem" listed the models. | Asks which kind of problem. | Pass |
| 7 | Mikey: "any OnePlus or Vivo phones?" only named Vivo. | All mentioned brands are named. | Pass |
| 8 | Prices showed "USD 1199" without a comma. | Thousands separator added. | Pass |
| 9 | Mikey: "home delivery charge?" was answered with "type 'back' to return to the menu" (the word "home"). | Only phrases such as "go back" or "go home" give that hint. | Pass |
| 10 | Mikey: "help me with wifi" showed the general help list instead of Wi-Fi tips. | The help list appears only for "help", "help me", "i need help" or "what can you do". | Pass |

After these fixes, all four test scripts were run again on the final build: only the intended
answers changed, with no regressions and no sanitizer errors.

## 4. Not tested

- **Running `main.exe` on Windows.** The Windows build was compiled with zero warnings and uses only
  standard Windows DLLs (`bcrypt.dll`, `KERNEL32.dll`, `msvcrt.dll`), but it could not be run in
  the test environment (the Wine emulator crashed before starting the program). Its Windows-only
  parts (password hashing with BCrypt, hidden password input, console colors) are unchanged from
  the original project. Please run it once on Windows; `tests/README.md` shows how.
- **Colors on screen.** Tests saved the output as text, so colors were not checked visually.
- **Very large data files.** The record limits (1,000 customers, 5,000 orders and warranties) were
  not filled during testing.
