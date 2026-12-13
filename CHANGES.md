# TRINITY MOBILE SHOP - Change Summary

The original project (one `main.c`, 1,596 lines, 74 functions) was read in full and run before any
change. The updated project is still one C file (`main.c`, about 3,500 lines) with the same
structure: console menus, binary data files, salted password hashes, cards and notice boxes, and
the Mikey chatbot. No other language, database, API, payment gateway or AI service was added.

## 1. Bugs fixed

Each bug below was reproduced in the original program before it was fixed.

| # | Area | Problem in the original | Fix |
|---|---|---|---|
| 1 | Search | Searching a Product ID such as `1` returned **all 13 phones**, because the number was also matched as text inside every model name ("iPhone 1**6**", "1**7**"...). | Numbers now match a Product ID exactly, or a whole model number ("16" matches 16, 16 Plus, 16e but not 160). "iPhone 14" is treated as a model number, never as Product ID 14. |
| 2 | Search | Searching another brand (e.g. "samsung") showed **"OUT OF STOCK"**, which wrongly suggested the shop sells it. | Other brands and non-iPhone Apple products get "Sorry! Samsung phones are currently not available at TRINITY MOBILE SHOP. We exclusively offer Apple iPhones." Several brands in one query are all named. |
| 3 | Mikey | "hi" / "hello" were answered with **"You're welcome!"**. | Separate answers for greetings, thanks, "how are you", help and goodbye. |
| 4 | Mikey | Any question naming a model returned its specs, so "iPhone 16 battery problem" showed the spec sheet instead of help. | Problem questions are detected first and get troubleshooting steps. |
| 5 | Mikey | Keywords were matched inside other words: "border" got the "how to order" answer. | Questions are normalized and keywords are matched as whole words. |
| 6 | Mikey | Address, owner and service questions only said "see menu option 9/10/11". | Mikey now answers them directly with the shop details. |
| 7 | Mikey | Budgets with decimals were misread: "under 1.5 lakh" became a budget of **Tk 1**. Budget suggestions could also include out-of-stock phones. | Decimal amounts, "k", "thousand" and "lakh/lac" are read correctly; only in-stock phones are suggested (up to 3). |
| 8 | Catalog | Wrong launch prices: iPhone 17 was USD 899 (actual 799), iPhone Air USD 1,099 (actual 999), iPhone 17e USD 699 (actual 599). | Corrected from Apple and launch coverage. |
| 9 | Catalog | Some figures were for US eSIM-only models, not the international models a Bangladeshi shop sells: 17 Pro 206 g / 33 h, 17 Pro Max 233 g / 39 h, 18 Pro 36 h, 18 Pro Max 45 h. iPhone 17e weight was 170 g (actual 169 g). | Corrected to Apple's international (nano-SIM + eSIM) figures: 204 g / 31 h, 231 g / 37 h, 34 h, 43 h, 169 g. |
| 10 | Catalog | The price note said "US models are eSIM-only", which does not apply to this shop. | Removed; the note now explains how shop prices are estimated. |
| 11 | Orders | There was **no stock**: any quantity of any phone could be ordered. | Every product has a stock level. Out-of-stock models are refused, quantity is limited to the stock, and stock is reduced and saved after each order. |
| 12 | Orders | The customer had to **type the IMEI** of each phone while ordering, which a customer cannot know before buying. | An IMEI is assigned to each phone automatically (test IMEI with a valid check digit) and recorded on its warranty. |
| 13 | Receipts | Old receipts named the phone by comparing the order's price with the *current* catalog price. Any price change made them show "catalog has changed". | The product name, storage and color are saved in the order record. |
| 14 | Receipts | The receipt showed only the mobile number, not the customer's name. | Customer name and mobile are both saved and shown. |
| 15 | Registration | A duplicate mobile number was only detected after the password was typed, with the vague message "The phone may already be registered". | The number is checked immediately with a clear message, and the customer can enter another number. |
| 16 | Registration | A short or mismatched password **cancelled the whole registration**. | The customer is asked for the password again. |
| 17 | Registration | Name validation accepted anything containing one letter ("R2D2", "a1!!"). | Names must use letters, spaces, `.`, `-` or `'`, with at least two letters. |
| 18 | Input | When input was too long, prompts that treat an empty line as "cancel" cancelled the action. | `read_line` and `read_secret_line` now report "too long", and the prompt asks again. |
| 19 | Files | Account and catalog files were overwritten in place, so a failed write could leave a damaged file. Order and warranty files had no version tag, so a structure change would be misread. | All four files are written to a temporary file and then replaced, and every file starts with a version tag. Old-format files are converted (accounts) or backed up (orders, warranties) instead of being misread. |
| 20 | Files | Invalid order records were still counted and could appear in the history as "ORD-000000". | Files are validated by their tag and record count when loaded. |
| 21 | Compare | An invalid Product ID sent the customer back to the home menu. | The customer is asked again (0 cancels). |
| 22 | Menu | Option 13 "Back to home menu" did nothing, because the customer was already in the home menu. | Replaced with "Warranty information & status check". |

## 2. Improved existing features

- **Catalog** - a grouped table (by iPhone family) with ID, price, RAM, base storage and stock, then
  full specifications for any Product ID. 18 fields per product.
- **Search** - Product ID, model name, model number and chipset; handles joined words such as
  `iphone16promax`; explains unavailable brands and unsold iPhone models.
- **Compare** - 15 aligned rows (model, price, RAM, storage, display, processor, both cameras,
  battery, charging, OS, network, weight, warranty, stock), with better values in green and a
  summary (cheaper, more RAM, longer battery, lighter).
- **Registration** - adds email (validated, unique), confirm password re-prompt, and a delivery
  address. Shown as 5 clear steps.
- **Login / logout** - welcome message with the customer's name, attempt counter, and an account
  page showing the customer's details before logout.
- **Orders** - color choice, stock check, saved or new delivery address, order summary before
  confirmation, and a receipt with full warranty card information.
- **Order history** - a table of all the customer's orders with totals (orders, phones, money
  spent), then any receipt by Order ID ("ORD-000001" or "1").
- **Mikey** - rewritten keyword engine covering all requested topics (A-H), whole-word matching,
  multiple questions in one sentence (e.g. "price and RAM of iPhone Air"), quick comparisons,
  budget suggestions, "is the shop open now / on Friday", English-only replies, and the required
  message for questions it cannot understand.
- **Information pages** - dedicated pages for shop information & location, owners, services,
  return & refund policy, and warranty information.

## 3. Added information

- Shop: TRINITY MOBILE SHOP, Jamjam Tower, Uttara, Dhaka, Bangladesh; 01712345678;
  9:00 AM - 12:00 AM (Midnight); weekly holiday Wednesday.
- Owners: Zihadul Islam Alif (01812345678), Aziz Azwad (01912345678), Rony Sarkar (01612345678).
  No separate manager position.
- Catalog: the 13 existing models were kept, and iPhone 15 and iPhone 15 Plus were added (15
  models). New fields: RAM, colors, display type, charging, OS, network, warranty and stock.
- Prices: re-calculated with the Bangladesh Bank rate of 9 Dec 2026 (124.61 BDT/USD) and rounded to
  the nearest Tk 100, clearly labelled as TRINITY estimates.
- 10 services with short descriptions; the warranty policy and claim steps; the 7-day return
  policy exactly as specified.

The contact numbers were given in Bengali digits (e.g. ০১৭১২৩৪৫৬৭৮). They are shown with English
digits (01712345678) because Mikey is English-only and the default Windows console font cannot
display Bengali digits.

## 4. Functions

**Kept and changed:** `read_line`, `read_secret_line` (return a success/too-long status),
`read_int`, `load_builtin_catalog`, `load_products`, `save_products`, `print_product_card`,
`list_products_compact`, `search_products`, `print_comparison`, `compare_products`,
`load_customer_accounts`, `register_customer`, `customer_login`, `ask_name`, `ask_phone`,
`load_orders`, `load_warranties`, `save_warranties`, `place_order`, `show_all_order_history`,
`extract_budget`, `print_banner`, `print_menu`, `main`.

**Kept (unchanged, or only buffer sizes/wording adjusted):** `setup_console`, `copy_text`, `trim`, `parse_int`, `equals_ignore_case`,
`repeat_char`, `format_number`, `format_tk`, `format_weight`, `wrap_take`, `card_rule`,
`card_title`, `card_field`, `notice_rule`, `notice_line`, `print_notice`, `print_not_found`,
`print_section`, `cmp_rule`, `cmp_row`, `lower_wins`, `higher_wins`, `find_product`,
`create_password_hash`, `generate_password_salt`, `constant_time_equal`, `clear_secret`,
`normalize_bd_phone`, `luhn_valid`.

**Renamed or replaced:**

| Original | New | Reason |
|---|---|---|
| `list_products` | `browse_catalog` + `product_details_loop` | table first, details on request |
| `show_order_receipt` | `print_order_receipt` | uses saved order data and warranty records |
| `faq_chat` | `chat_with_mikey` + `mikey_reply` | rule-based engine split into small functions |
| `show_information_page` | `show_shop_information`, `show_owner_information`, `show_services`, `show_return_policy`, `show_warranty_menu` | each page needed more than two lines |
| `valid_name` | `valid_full_name` | stricter rules |
| `terminate_strings` | `terminate_product_strings` | more product fields |
| `save_customer_account` | `save_customers` | duplicate checks moved into registration |
| `save_order`, `truncate_data_file` | `save_orders`, `write_data_file`, `read_data_file` | safe whole-file writes with version tags |
| `imei_registered`, `normalize_imei`, `warranty_belongs_to` | `generate_demo_imei`, `imei_in_use`, `compact_upper` | IMEIs are assigned; warranties store their Order ID |
| `contains_ignore_case`, `starts_with_ignore_case`, `is_exit_word` | `normalize_text`, `has_word`, `has_any`, keyword lists | whole-word keyword matching |
| `short_model`, `find_mentioned_product` | `product_key`, `find_mentioned_products` | finds up to two models; detects unsold models |
| `format_usd`, `format_battery`, `print_price_note` | `format_number`, battery text field, `print_catalog_note` | new product fields |

**New:** input/text helpers (`pause_for_menu`, `is_all_digits`, `has_non_ascii`, `split_joined_words`,
`find_phrase`, `word_count`, `copy_word`, `model_word_display`), formatting (`format_ram`,
`format_stock`, `format_date`, `base_storage`, `card_item`, `card_text`), files
(`backup_incompatible_file`, `check_data_files`, `migrate_v1_accounts`), shop pages
(`shop_is_open_now`, `shop_status_text`, `print_return_policy_card`, `print_warranty_policy_card`),
catalog/search (`estimate_shop_price`, `token_matches_product`, `unavailable_brand_message`,
`ask_product_index`), customers (`find_customer_by_phone`, `find_customer_by_email`, `valid_email`,
`valid_address`, `ask_email`, `ask_address`, `ask_new_password`, `show_account_and_logout`), orders
(`choose_color`, `one_year_later`, `parse_order_number`, `check_warranty_status`), and the Mikey
functions (`mikey_*`, `bot_*`, `detect_attributes`, `detect_tech_topic`).

## 5. Remaining limitations

- **Prices are estimates**, calculated from Apple's US launch prices. Real Bangladeshi retail prices
  include import duties and are usually higher. Each listed price is for the smallest storage option;
  customers cannot choose a larger storage size in the order.
- **IMEIs are test values** generated by the system, not read from real phones.
- **Payment is not handled.** Mikey tells customers to call the shop for payment details.
- **No staff/admin menu** (it was already removed in the original). Stock can only be reset by
  deleting `products.dat`, and order status (e.g. delivered) is not tracked.
- **No password reset.** Mikey directs customers to call the shop.
- **Old order history is not converted.** Orders and warranties saved by the previous version are
  kept as `.bak` files, but they are not shown in the new history.
- **Mikey is keyword-based**, not an AI. It handles common English phrasings but can misread
  unusual sentences. Questions it does not recognise get the polite "couldn't understand" message.
- **"Open now" uses the computer's clock** and assumes the computer is set to Bangladesh time.
- **Data is not encrypted** (except password hashes). Use sample data only.
- The Windows `main.exe` was cross-compiled with MinGW-w64 and checked to need only standard Windows
  DLLs, but it was **not run on Windows** during testing (see `TESTING.md`).
