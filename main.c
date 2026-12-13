#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <conio.h>
#include <bcrypt.h>
#else
#include <unistd.h>
#include <termios.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif

/* =====================================================================
 *  TRINITY MOBILE SHOP - Customer Care Bot
 *  University-level C Programming Software Development Project
 *
 *  A console application for a shop that sells Apple iPhones only:
 *    - iPhone catalog, search and side-by-side comparison
 *    - customer registration, login and logout
 *    - order placement with stock control, receipts and warranty records
 *    - order history and warranty status check
 *    - shop, owner, service, warranty and return-policy pages
 *    - "Mikey", a rule-based (keyword) customer care chatbot
 *
 *  All records are stored in local binary files using C file handling.
 *
 *  Build (Windows, MinGW): gcc -std=c99 -Wall -Wextra main.c -lbcrypt -o main.exe
 *  Build (Linux/macOS):    gcc -std=c99 -Wall -Wextra main.c -lcrypto -o main
 * ===================================================================== */

/* ---------- Shop information (change shop details here) ---------- */
#define SHOP_NAME         "TRINITY MOBILE SHOP"
#define APP_SUBTITLE      "Customer Care Bot"
#define APP_TITLE         "TRINITY MOBILE SHOP - Customer Care Bot"
#define BOT_NAME          "Mikey"
#define SHOP_ADDRESS      "Jamjam Tower, Uttara, Dhaka, Bangladesh"
#define SHOP_PHONE        "01712345678"
#define SHOP_HOURS        "9:00 AM - 12:00 AM (Midnight)"
#define SHOP_HOLIDAY      "Wednesday"
#define SHOP_OPEN_HOUR    9     /* opens at 9:00 AM                         */
#define SHOP_CLOSE_HOUR   24    /* closes at 12:00 AM (midnight)            */
#define SHOP_HOLIDAY_WDAY 3     /* struct tm weekday: 0 = Sunday, 3 = Wed.  */

/* ---------- Files ---------- */
#define PRODUCT_FILE     "products.dat"
#define ACCOUNT_FILE     "accounts.dat"
#define ORDER_FILE       "orders.dat"
#define WARRANTY_FILE    "warranties.dat"
/* Every data file starts with an 8-byte "magic" version tag. If the layout
 * of a structure changes, change its tag so old files are detected. */
#define CATALOG_MAGIC    "TRNCAT05"
#define ACCOUNT_MAGIC    "TRNACCT2"
#define ACCOUNT_MAGIC_V1 "TRNACCT1"
#define ORDER_MAGIC      "TRNORD02"
#define WARRANTY_MAGIC   "TRNWAR02"

/* ---------- Limits ---------- */
#define MAX_PRODUCTS        100
#define MAX_CUSTOMERS       1000
#define MAX_ORDERS          5000
#define MAX_WARRANTIES      5000
#define PASSWORD_SALT_BYTES 16
#define PASSWORD_HASH_BYTES 32
#define PASSWORD_ITERATIONS 250000
#define PASSWORD_MIN        10
#define PASSWORD_MAX        128

/* ---------- Shop rules ---------- */
#define DELIVERY_FEE   100.0
#define MAX_QUANTITY   5
#define RETURN_DAYS    7
#define USD_TO_BDT     124.61       /* Bangladesh Bank weighted-average rate */
#define RATE_DATE      "9 Dec 2026"

/* ---------- Colors ---------- */
#define COLOR_RESET   "\x1b[0m"
#define COLOR_BOLD    "\x1b[1m"
#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_MAGENTA "\x1b[35m"
#define COLOR_CYAN    "\x1b[36m"
#define COLOR_BLUE    "\x1b[94m"

/* ---------- Layout widths ---------- */
#define CARD_LABEL_W 13
#define CARD_VALUE_W 46
#define CARD_INNER   (CARD_LABEL_W + 3 + CARD_VALUE_W)
#define CMP_LABEL_W  13
#define CMP_COL_W    27
#define NOTICE_INNER 60
#define BOT_TEXT_W   66

/* =====================================================================
 *  Data structures
 * ===================================================================== */

typedef struct {
    int id;                 /* Product ID shown to customers              */
    char model[32];         /* e.g. "iPhone 17 Pro"                       */
    char family[40];        /* group heading used in the catalog          */
    int usdPrice;           /* Apple US launch price (price reference)    */
    double price;           /* TRINITY estimated shop price in BDT        */
    int ramGB;              /* RAM in GB; 0 = not disclosed               */
    char storage[40];       /* storage options; price is for the first    */
    char colors[72];
    char displaySize[32];
    char displayType[64];
    char chip[16];
    char rearCamera[64];
    char frontCamera[64];
    char battery[56];
    int batteryHours;       /* video playback hours (used to compare)     */
    char charging[80];
    char os[32];
    char network[32];
    int weightGrams;
    int stock;              /* units available in the shop                */
} Product;

typedef struct {
    char name[60];
    char phone[24];         /* normalized 11-digit mobile number          */
    char email[64];
    char address[140];      /* default delivery address                   */
    unsigned char passwordSalt[PASSWORD_SALT_BYTES];
    unsigned char passwordHash[PASSWORD_HASH_BYTES];
    time_t registeredAt;
} Customer;

/* Account layout used by the previous version (file tag TRNACCT1). It is
 * only used to convert old account files to the new layout. */
typedef struct {
    char name[60];
    char phone[24];
    unsigned char passwordSalt[PASSWORD_SALT_BYTES];
    unsigned char passwordHash[PASSWORD_HASH_BYTES];
} CustomerV1;

typedef struct {
    int id;                 /* shown as ORD-000001                        */
    char customerName[60];
    char customerPhone[24];
    int productId;
    char productName[32];   /* saved so old receipts never change         */
    char storage[16];
    char color[32];
    int quantity;
    double unitPrice;
    double deliveryFee;
    double total;
    int deliverySelected;   /* 1 = home delivery, 0 = shop pickup         */
    char address[140];
    char warrantyId[24];    /* warranty ID of the first phone             */
    time_t placedAt;
} Order;

typedef struct {
    char id[24];            /* WAR-000001 or WAR-000001-2                 */
    int orderId;
    int unitNumber;
    char imei[20];
    char customerPhone[24];
    int productId;
    char productName[32];
    time_t purchasedAt;
    time_t expiresAt;       /* one year after purchase                    */
} Warranty;

typedef struct {
    const char *name;
    const char *phone;
} Owner;

typedef struct {
    const char *keyword;    /* lower-case word or phrase to look for      */
    const char *name;       /* brand or product name used in messages     */
    int phoneBrand;         /* 1 = phone brand ("Samsung phones"), 0 = an
                               Apple product that is not an iPhone        */
} BrandInfo;

static const Owner OWNERS[] = {
    {"Zihadul Islam Alif", "01812345678"},
    {"Aziz Azwad",         "01912345678"},
    {"Rony Sarkar",        "01612345678"}
};
#define OWNER_COUNT ((int)(sizeof(OWNERS) / sizeof(OWNERS[0])))

/* Shared record buffers (large arrays are kept static, not on the stack). */
static Customer g_customers[MAX_CUSTOMERS];
static Order g_orders[MAX_ORDERS];
static Warranty g_warranties[MAX_WARRANTIES];
static Customer g_logged_in_customer;
static int g_customer_logged_in = 0;

/* =====================================================================
 *  Console setup and input helpers
 * ===================================================================== */

static void setup_console(void) {
#ifdef _WIN32
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    SetConsoleTitleA(APP_TITLE);
#else
    printf("\x1b]0;%s\x07", APP_TITLE);
#endif
}

/* Safe string copy: always terminates and never writes past `size`. */
static void copy_text(char *dest, size_t size, const char *src) {
    size_t length = strlen(src);
    if (size == 0) return;
    if (length >= size) length = size - 1;
    memcpy(dest, src, length);
    dest[length] = '\0';
}

static void trim(char *text) {
    size_t start = 0, length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) text[--length] = '\0';
    while (text[start] != '\0' && isspace((unsigned char)text[start])) start++;
    if (start > 0) memmove(text, text + start, length - start + 1);
}

/* Reads one line. Returns 1 on success or 0 if the line was too long (the
 * buffer is then empty). If input ends (Ctrl+Z / Ctrl+D or a closed pipe)
 * the program exits cleanly instead of looping forever. */
static int read_line(const char *prompt, char *buffer, size_t size) {
    size_t length;
    int ch, tooLong = 0;
    if (size == 0) return 0;
    if (prompt != NULL) printf(COLOR_YELLOW "%s" COLOR_RESET, prompt);
    fflush(stdout);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        printf("\n\nInput closed. Thank you for visiting " SHOP_NAME ". Goodbye!\n");
        exit(0);
    }
    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[--length] = '\0';
    } else {
        ch = getchar();
        while (ch != '\n' && ch != EOF) { tooLong = 1; ch = getchar(); }
    }
    if (length > 0 && buffer[length - 1] == '\r') buffer[--length] = '\0';
    trim(buffer);
    if (tooLong) {
        printf(COLOR_RED "Input was too long and has been discarded. Please try again." COLOR_RESET "\n");
        buffer[0] = '\0';
        return 0;
    }
    return 1;
}

/* Reads a password without showing it on screen. Returns 1 on success or
 * 0 if the input was too long. */
static int read_secret_line(const char *prompt, char *buffer, size_t size) {
#ifdef _WIN32
    size_t length = 0;
    int ch, tooLong = 0;
    if (!_isatty(_fileno(stdin))) return read_line(prompt, buffer, size);
    if (prompt != NULL) printf(COLOR_YELLOW "%s" COLOR_RESET, prompt);
    fflush(stdout);
    for (;;) {
        ch = _getch();
        if (ch == '\r' || ch == '\n') break;
        if (ch == '\b') {
            if (length > 0) {
                length--;
                printf("\b \b");
                fflush(stdout);
            }
            continue;
        }
        if (ch == 3) { buffer[0] = '\0'; printf("\n"); return 1; }
        if (ch == 0 || ch == 224) { (void)_getch(); continue; }
        if (length + 1 < size) {
            buffer[length++] = (char)ch;
            putchar('*');
            fflush(stdout);
        } else tooLong = 1;
    }
    buffer[length] = '\0';
    printf("\n");
    trim(buffer);
    if (tooLong) {
        buffer[0] = '\0';
        printf(COLOR_RED "Input was too long." COLOR_RESET "\n");
        return 0;
    }
    return 1;
#else
    struct termios oldMode, hiddenMode;
    size_t length;
    int ch, tooLong = 0;
    if (!isatty(STDIN_FILENO) || tcgetattr(STDIN_FILENO, &oldMode) != 0) return read_line(prompt, buffer, size);
    hiddenMode = oldMode;
    hiddenMode.c_lflag &= (tcflag_t)~ECHO;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &hiddenMode) != 0) return read_line(prompt, buffer, size);
    if (prompt != NULL) printf(COLOR_YELLOW "%s" COLOR_RESET, prompt);
    fflush(stdout);
    if (fgets(buffer, (int)size, stdin) == NULL) buffer[0] = '\0';
    else {
        length = strlen(buffer);
        if (length > 0 && buffer[length - 1] == '\n') buffer[--length] = '\0';
        else {
            ch = getchar();
            while (ch != '\n' && ch != EOF) { tooLong = 1; ch = getchar(); }
        }
        if (length > 0 && buffer[length - 1] == '\r') buffer[--length] = '\0';
        trim(buffer);
    }
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldMode);
    printf("\n");
    if (tooLong) {
        buffer[0] = '\0';
        printf(COLOR_RED "Input was too long." COLOR_RESET "\n");
        return 0;
    }
    return 1;
#endif
}

static int parse_int(const char *line, long *value) {
    char *end;
    if (line[0] == '\0') return 0;
    *value = strtol(line, &end, 10);
    return *end == '\0';
}

/* Keeps asking until the user types a whole number inside [minimum, maximum]. */
static int read_int(const char *prompt, int minimum, int maximum) {
    char line[80];
    long value;
    for (;;) {
        read_line(prompt, line, sizeof(line));
        if (parse_int(line, &value) && value >= minimum && value <= maximum) return (int)value;
        if (minimum == maximum) printf(COLOR_RED "Please type %d." COLOR_RESET "\n", minimum);
        else printf(COLOR_RED "Please enter a number from %d to %d." COLOR_RESET "\n", minimum, maximum);
    }
}

static void pause_for_menu(void) {
    (void)read_int("\n  0. Back to home menu: ", 0, 0);
}

static int equals_ignore_case(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* =====================================================================
 *  Text helpers used by search and by the Mikey chatbot
 *  Questions are "normalized" first: lower case, punctuation -> spaces,
 *  one space between words. Keywords are then matched as whole words.
 * ===================================================================== */

static int is_all_digits(const char *text) {
    if (*text == '\0') return 0;
    for (; *text != '\0'; text++) if (!isdigit((unsigned char)*text)) return 0;
    return 1;
}

static int has_non_ascii(const char *text) {
    for (; *text != '\0'; text++) if ((unsigned char)*text > 127) return 1;
    return 0;
}

static void append_word(char *out, size_t size, size_t *pos, const char *word, size_t length) {
    if (length == 0 || size == 0) return;
    if (*pos > 0 && *pos + 1 < size) out[(*pos)++] = ' ';
    while (length-- > 0 && *pos + 1 < size) out[(*pos)++] = *word++;
    out[*pos] = '\0';
}

/* Splits joined words so that "iphone16promax" becomes "iphone 16 pro max". */
static void split_joined_words(const char *in, char *out, size_t size) {
    size_t pos = 0;
    const char *p = in;
    if (size == 0) return;
    out[0] = '\0';
    while (*p != '\0') {
        const char *start;
        size_t length, digits = 0;
        while (*p == ' ') p++;
        if (*p == '\0') break;
        start = p;
        while (*p != '\0' && *p != ' ') p++;
        length = (size_t)(p - start);
        if (length > 6 && strncmp(start, "iphone", 6) == 0) {
            append_word(out, size, &pos, "iphone", 6);
            start += 6;
            length -= 6;
        }
        while (digits < length && isdigit((unsigned char)start[digits])) digits++;
        if (digits > 0 && digits < length) {
            const char *suffix = start + digits;
            size_t suffixLength = length - digits;
            if ((suffixLength == 3 && strncmp(suffix, "pro", 3) == 0) ||
                (suffixLength == 4 && strncmp(suffix, "plus", 4) == 0) ||
                (suffixLength == 3 && strncmp(suffix, "max", 3) == 0) ||
                (suffixLength == 6 && strncmp(suffix, "promax", 6) == 0)) {
                append_word(out, size, &pos, start, digits);
                start = suffix;
                length = suffixLength;
            }
        }
        if (length == 6 && strncmp(start, "promax", 6) == 0) {
            append_word(out, size, &pos, "pro", 3);
            append_word(out, size, &pos, "max", 3);
        } else {
            append_word(out, size, &pos, start, length);
        }
    }
}

/* "Hi!! What's the PRICE of iPhone16?" -> "hi whats the price of iphone 16" */
static void normalize_text(const char *in, char *out, size_t size) {
    char temp[512];
    size_t n = 0;
    int lastWasSpace = 1;
    for (; *in != '\0' && n + 1 < sizeof(temp); in++) {
        unsigned char c = (unsigned char)*in;
        if (c == '\'') continue;
        if (c < 128 && isalnum(c)) {
            temp[n++] = (char)tolower(c);
            lastWasSpace = 0;
        } else if (!lastWasSpace) {
            temp[n++] = ' ';
            lastWasSpace = 1;
        }
    }
    while (n > 0 && temp[n - 1] == ' ') n--;
    temp[n] = '\0';
    split_joined_words(temp, out, size);
}

/* Returns 1 if `word` (may contain spaces) appears in the normalized text as
 * whole word(s). A word ending in '*' matches any word starting with it. */
static int has_word(const char *text, const char *word) {
    size_t length = strlen(word);
    int prefix = 0;
    const char *p;
    if (length > 0 && word[length - 1] == '*') { prefix = 1; length--; }
    if (length == 0) return 0;
    for (p = text; *p != '\0'; p++) {
        if (p != text && p[-1] != ' ') continue;
        if (strncmp(p, word, length) == 0 && (prefix || p[length] == '\0' || p[length] == ' ')) return 1;
    }
    return 0;
}

/* `words` is a NULL-terminated list. */
static int has_any(const char *text, const char *const words[]) {
    int i;
    for (i = 0; words[i] != NULL; i++) if (has_word(text, words[i])) return 1;
    return 0;
}

/* Position of a whole-word phrase in the text, or -1. */
static int find_phrase(const char *text, const char *phrase) {
    size_t length = strlen(phrase);
    const char *p;
    if (length == 0) return -1;
    for (p = text; *p != '\0'; p++) {
        if (p != text && p[-1] != ' ') continue;
        if (strncmp(p, phrase, length) == 0 && (p[length] == '\0' || p[length] == ' ')) return (int)(p - text);
    }
    return -1;
}

static int word_count(const char *text) {
    int count = 0, inWord = 0;
    for (; *text != '\0'; text++) {
        if (*text == ' ') inWord = 0;
        else if (!inWord) { inWord = 1; count++; }
    }
    return count;
}

/* Copies the word that starts at `text` (up to the next space). */
static void copy_word(const char *text, char *out, size_t size) {
    size_t n = 0;
    while (text[n] != '\0' && text[n] != ' ') n++;
    if (n >= size) n = size - 1;
    memcpy(out, text, n);
    out[n] = '\0';
}

/* "se" -> "SE", "pro" -> "Pro", "16e" -> "16e" (used to print model names). */
static void model_word_display(const char *word, char *out, size_t size) {
    if (equals_ignore_case(word, "se") || equals_ignore_case(word, "x") ||
        equals_ignore_case(word, "xr") || equals_ignore_case(word, "xs")) {
        size_t i;
        copy_text(out, size, word);
        for (i = 0; out[i] != '\0'; i++) out[i] = (char)toupper((unsigned char)out[i]);
        return;
    }
    copy_text(out, size, word);
    if (out[0] != '\0' && isalpha((unsigned char)out[0])) out[0] = (char)toupper((unsigned char)out[0]);
}

static int is_model_variant_word(const char *word) {
    return strcmp(word, "pro") == 0 || strcmp(word, "max") == 0 || strcmp(word, "plus") == 0 ||
           strcmp(word, "mini") == 0 || strcmp(word, "ultra") == 0 || strcmp(word, "fold") == 0;
}

/* =====================================================================
 *  Formatting and drawing helpers
 * ===================================================================== */

static void repeat_char(char ch, int count) {
    int i;
    for (i = 0; i < count; i++) putchar(ch);
}

/* 249375 -> "249,375" */
static void format_number(long long value, char *out, size_t size) {
    char digits[32], grouped[48];
    int length, i, j = 0;
    snprintf(digits, sizeof(digits), "%lld", value < 0 ? -value : value);
    length = (int)strlen(digits);
    if (value < 0) grouped[j++] = '-';
    for (i = 0; i < length; i++) {
        grouped[j++] = digits[i];
        if ((length - i - 1) > 0 && (length - i - 1) % 3 == 0) grouped[j++] = ',';
    }
    grouped[j] = '\0';
    copy_text(out, size, grouped);
}

static void format_tk(double amount, char *out, size_t size) {
    char number[48];
    format_number((long long)(amount + (amount >= 0 ? 0.5 : -0.5)), number, sizeof(number));
    snprintf(out, size, "Tk %s", number);
}

static void format_weight(int grams, char *out, size_t size) {
    if (grams <= 0) snprintf(out, size, "-");
    else snprintf(out, size, "%d g", grams);
}

static void format_ram(const Product *p, char *out, size_t size, int longForm) {
    if (p->ramGB <= 0) snprintf(out, size, longForm ? "Not disclosed by Apple" : "N/D");
    else if (longForm) snprintf(out, size, "%d GB (reported; Apple does not publish RAM)", p->ramGB);
    else snprintf(out, size, "%d GB", p->ramGB);
}

static void format_stock(int stock, char *out, size_t size) {
    if (stock <= 0) snprintf(out, size, "Out of stock");
    else if (stock <= 3) snprintf(out, size, "Only %d left", stock);
    else snprintf(out, size, "%d in stock", stock);
}

static void format_date(time_t when, char *out, size_t size, int withTime) {
    struct tm *info = localtime(&when);
    if (info == NULL || when <= 0) { copy_text(out, size, "Unknown"); return; }
    strftime(out, size, withTime ? "%Y-%m-%d %I:%M %p" : "%Y-%m-%d", info);
}

/* The listed price is for the first (smallest) storage option. */
static void base_storage(const Product *p, char *out, size_t size) {
    size_t n = 0;
    while (p->storage[n] != '\0' && p->storage[n] != ' ' && p->storage[n] != '/') n++;
    if (n >= size) n = size - 1;
    memcpy(out, p->storage, n);
    out[n] = '\0';
}

/* Takes the next chunk of at most `width` characters from *cursor,
 * breaking at a space where possible. Returns 0 when nothing is left. */
static int wrap_take(const char **cursor, int width, char *out, size_t outSize) {
    const char *text = *cursor;
    size_t length, cut;
    while (*text == ' ') text++;
    if (*text == '\0') {
        out[0] = '\0';
        *cursor = text;
        return 0;
    }
    length = strlen(text);
    if (length <= (size_t)width) {
        cut = length;
    } else {
        cut = (size_t)width;
        while (cut > 0 && text[cut] != ' ') cut--;
        if (cut == 0) cut = (size_t)width;
    }
    if (cut >= outSize) cut = outSize - 1;
    memcpy(out, text, cut);
    out[cut] = '\0';
    *cursor = text + cut;
    while (cut > 0 && out[cut - 1] == ' ') out[--cut] = '\0';
    return 1;
}

/* ---- Cards (boxes with "Label : value" lines) ---- */

static void card_rule(void) {
    putchar('+');
    repeat_char('-', CARD_INNER + 2);
    printf("+\n");
}

static void card_title(const char *text, const char *color) {
    printf("| %s" COLOR_BOLD "%-*.*s" COLOR_RESET " |\n", color, CARD_INNER, CARD_INNER, text);
}

static void card_field(const char *label, const char *value, const char *color) {
    const char *cursor = (value != NULL && value[0] != '\0') ? value : "-";
    char chunk[160];
    int first = 1;
    while (wrap_take(&cursor, CARD_VALUE_W, chunk, sizeof(chunk))) {
        printf("| %-*s %s %s%-*s" COLOR_RESET " |\n", CARD_LABEL_W, first ? label : "",
               (first && label[0] != '\0') ? ":" : " ", color, CARD_VALUE_W, chunk);
        first = 0;
    }
}

/* Free text inside a card. `bullet` (e.g. "1. ") is printed on the first
 * line only; following lines are indented to line up with the text. */
static void card_item(const char *bullet, const char *text) {
    const char *cursor = text;
    char chunk[160];
    int indent = (int)strlen(bullet), width = CARD_INNER - indent, first = 1;
    while (wrap_take(&cursor, width, chunk, sizeof(chunk))) {
        printf("| %-*s%-*s |\n", indent, first ? bullet : "", width, chunk);
        first = 0;
    }
}

static void card_text(const char *text) {
    card_item("", text);
}

/* ---- Notice box (used for errors, warnings and confirmations) ---- */

static void notice_rule(const char *color) {
    printf("%s+", color);
    repeat_char('-', NOTICE_INNER + 2);
    printf("+" COLOR_RESET "\n");
}

static void notice_line(const char *color, const char *text, int centered) {
    const char *cursor = text;
    char chunk[160];
    while (wrap_take(&cursor, NOTICE_INNER, chunk, sizeof(chunk))) {
        int length = (int)strlen(chunk);
        int left = centered ? (NOTICE_INNER - length) / 2 : 0;
        printf("%s|" COLOR_RESET " ", color);
        repeat_char(' ', left);
        printf("%s", chunk);
        repeat_char(' ', NOTICE_INNER - length - left);
        printf(" %s|" COLOR_RESET "\n", color);
    }
}

static void print_notice(const char *color, const char *title, const char *line1, const char *line2) {
    char heading[80];
    int length, left;
    copy_text(heading, sizeof(heading), title);
    length = (int)strlen(heading);
    left = (NOTICE_INNER - length) / 2;
    printf("\n");
    notice_rule(color);
    printf("%s|" COLOR_RESET " ", color);
    repeat_char(' ', left);
    printf("%s" COLOR_BOLD "%s" COLOR_RESET, color, heading);
    repeat_char(' ', NOTICE_INNER - length - left);
    printf(" %s|" COLOR_RESET "\n", color);
    notice_rule(color);
    if (line1 != NULL && line1[0] != '\0') notice_line(color, line1, 1);
    if (line2 != NULL && line2[0] != '\0') notice_line(color, line2, 1);
    if ((line1 != NULL && line1[0] != '\0') || (line2 != NULL && line2[0] != '\0')) notice_rule(color);
}

static void print_not_found(const char *title, const char *line1, const char *line2) {
    print_notice(COLOR_RED, title, line1, line2);
}

static void print_section(const char *title) {
    printf("\n" COLOR_CYAN COLOR_BOLD "=== %s ===" COLOR_RESET "\n", title);
}

/* =====================================================================
 *  File helpers
 *  Data file layout: 8-byte version tag, record count (int), records.
 * ===================================================================== */

/* Writes the whole file to "<path>.tmp" first and then replaces the old
 * file, so a failed write never leaves a half-written data file. */
static int write_data_file(const char *path, const char *magic, const void *records,
                           size_t recordSize, int count) {
    char tempPath[96];
    FILE *file;
    int ok;
    snprintf(tempPath, sizeof(tempPath), "%s.tmp", path);
    file = fopen(tempPath, "wb");
    if (file == NULL) return 0;
    ok = fwrite(magic, 1, 8, file) == 8 &&
         fwrite(&count, sizeof(count), 1, file) == 1 &&
         (count == 0 || fwrite(records, recordSize, (size_t)count, file) == (size_t)count);
    if (fclose(file) != 0) ok = 0;
    if (!ok) {
        remove(tempPath);
        return 0;
    }
    remove(path);   /* rename() cannot replace an existing file on Windows */
    if (rename(tempPath, path) != 0) return 0;
    return 1;
}

/* Returns the number of records read, 0 if the file does not exist, or
 * -1 if the file is damaged or was written by an older program version. */
static int read_data_file(const char *path, const char *magic, void *records,
                          size_t recordSize, int maxCount) {
    FILE *file = fopen(path, "rb");
    char tag[8];
    int count = 0;
    if (file == NULL) return 0;
    if (fread(tag, 1, 8, file) != 8 || memcmp(tag, magic, 8) != 0 ||
        fread(&count, sizeof(count), 1, file) != 1 || count < 0 || count > maxCount ||
        (count > 0 && fread(records, recordSize, (size_t)count, file) != (size_t)count)) {
        fclose(file);
        return -1;
    }
    fclose(file);
    return count;
}

/* Moves an incompatible data file aside (it is kept, not deleted). */
static void backup_incompatible_file(const char *path) {
    char backupPath[128], stamp[32] = "old";
    time_t now = time(NULL);
    struct tm *info = localtime(&now);
    if (info != NULL) strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", info);
    snprintf(backupPath, sizeof(backupPath), "%s.%s.bak", path, stamp);
    if (rename(path, backupPath) == 0) {
        printf(COLOR_YELLOW "Note: %s was created by an older version of this program.\n"
               "      It was saved as %s and a new file will be started." COLOR_RESET "\n", path, backupPath);
    } else {
        printf(COLOR_RED "Warning: %s could not be read. Please check the file." COLOR_RESET "\n", path);
    }
}

/* =====================================================================
 *  Shop information pages
 * ===================================================================== */

/* Returns 1 if the shop is open now, 0 if closed, using this computer's clock. */
static int shop_is_open_now(int *isHoliday) {
    time_t now = time(NULL);
    struct tm *info = localtime(&now);
    *isHoliday = 0;
    if (info == NULL) return 0;
    if (info->tm_wday == SHOP_HOLIDAY_WDAY) {
        *isHoliday = 1;
        return 0;
    }
    return info->tm_hour >= SHOP_OPEN_HOUR && info->tm_hour < SHOP_CLOSE_HOUR;
}

static void shop_status_text(char *out, size_t size) {
    int holiday;
    if (shop_is_open_now(&holiday)) snprintf(out, size, "OPEN (closes at 12:00 AM midnight)");
    else if (holiday) snprintf(out, size, "CLOSED today (%s is our weekly holiday)", SHOP_HOLIDAY);
    else snprintf(out, size, "CLOSED (opens at 9:00 AM)");
}

static void show_shop_information(void) {
    char status[80];
    print_section("Shop Information & Location");
    printf("\n");
    card_rule();
    card_title(SHOP_NAME " - Apple iPhone Specialist", COLOR_CYAN);
    card_rule();
    card_field("Shop name", SHOP_NAME, COLOR_BOLD);
    card_field("We sell", "Apple iPhones only", "");
    card_field("Address", SHOP_ADDRESS, "");
    card_field("Contact", SHOP_PHONE, COLOR_GREEN);
    card_field("Open hours", SHOP_HOURS, "");
    card_field("Holiday", SHOP_HOLIDAY " (weekly, closed all day)", "");
    shop_status_text(status, sizeof(status));
    card_field("Status", status, COLOR_YELLOW);
    card_rule();
    card_title("SHOP LOCATION", COLOR_CYAN);
    card_rule();
    card_field("Building", "Jamjam Tower", "");
    card_field("Area", "Uttara", "");
    card_field("City", "Dhaka", "");
    card_field("Country", "Bangladesh", "");
    card_field("Pickup", "Shop pickup orders are collected here during opening hours.", "");
    card_rule();
    printf("Status is based on this computer's clock.\n");
    pause_for_menu();
}

static void show_owner_information(void) {
    char label[16];
    int i;
    print_section("Owner Information");
    printf("\n");
    card_rule();
    card_title(SHOP_NAME " - OWNERS / TEAM MEMBERS", COLOR_CYAN);
    card_rule();
    card_text("The shop is owned and run by three team members:");
    card_rule();
    for (i = 0; i < OWNER_COUNT; i++) {
        snprintf(label, sizeof(label), "Owner %d", i + 1);
        card_field(label, OWNERS[i].name, COLOR_BOLD);
        card_field("Contact", OWNERS[i].phone, COLOR_GREEN);
        if (i + 1 < OWNER_COUNT) card_text("");
    }
    card_rule();
    card_field("Shop contact", SHOP_PHONE, COLOR_GREEN);
    card_rule();
    printf("Note: contact numbers in this academic project are fictional demonstration numbers.\n");
    pause_for_menu();
}

static void show_services(void) {
    static const char *const services[][2] = {
        {"Premium Apple iPhone Collection",
         "A focused range of Apple iPhones, from value models to the latest Pro models and the foldable iPhone Duo."},
        {"Genuine Product Assurance",
         "We sell genuine Apple iPhones only. Every phone is recorded with its IMEI/serial number on the warranty card."},
        {"Competitive Pricing",
         "Clear prices in Bangladeshi Taka, with the full order total shown before you confirm."},
        {"Home Delivery Service",
         "Get your iPhone delivered to your address for a delivery charge of Tk 100."},
        {"Easy Shop Pickup",
         "Order through this system and collect your phone from our shop at Jamjam Tower, Uttara, at no extra cost."},
        {"One-Year Warranty Support",
         "Every phone comes with a one-year warranty and a physical warranty card."},
        {"Professional Customer Assistance",
         "Friendly help at the shop, over the phone and through Mikey, our customer care chatbot."},
        {"Expert Product Consultation",
         "Help comparing models, storage options and budgets so you can choose the right iPhone."},
        {"After-Sales Support",
         "Basic troubleshooting guidance and warranty claim support after your purchase."},
        {"Customer Satisfaction Priority",
         "A clear 7-day return policy and honest answers to your questions."}
    };
    char bullet[8];
    int i, count = (int)(sizeof(services) / sizeof(services[0]));
    print_section("Our Services");
    printf("\n");
    card_rule();
    card_title(SHOP_NAME " - OUR SERVICES", COLOR_CYAN);
    card_rule();
    for (i = 0; i < count; i++) {
        snprintf(bullet, sizeof(bullet), "%2d. ", i + 1);
        printf("| " COLOR_GREEN COLOR_BOLD "%s%-*s" COLOR_RESET " |\n", bullet, CARD_INNER - (int)strlen(bullet), services[i][0]);
        card_item("    ", services[i][1]);
        if (i + 1 < count) card_text("");
    }
    card_rule();
    pause_for_menu();
}

static void print_return_policy_card(void) {
    card_rule();
    card_title("RETURN & REFUND POLICY", COLOR_YELLOW);
    card_rule();
    card_field("Return period", "7 days", COLOR_BOLD);
    card_rule();
    card_item("1. ", "Customers may request a return within seven days of purchase or delivery.");
    card_item("2. ", "Physically damaged products are NOT eligible for return.");
    card_item("3. ", "Products with physical damage caused by customers will not be accepted for return.");
    card_item("4. ", "Warranty claims will be handled according to the one-year warranty policy.");
    card_item("5. ", "Customers must provide the original purchase receipt and warranty card when requesting warranty support.");
    card_rule();
    card_field("Contact", SHOP_PHONE " or visit the shop", "");
    card_rule();
}

static void show_return_policy(void) {
    print_section("Return & Refund Policy");
    printf("\n");
    print_return_policy_card();
    pause_for_menu();
}

static void print_warranty_policy_card(void) {
    card_rule();
    card_title("WARRANTY INFORMATION", COLOR_CYAN);
    card_rule();
    card_field("Warranty", "1 year (one-year warranty on every phone)", COLOR_BOLD);
    card_field("Starts on", "The purchase (order) date", "");
    card_rule();
    card_item("- ", "Every purchased phone comes with a one-year warranty.");
    card_item("- ", "A physical warranty card is provided with every purchased phone.");
    card_item("- ", "Shop purchase / shop pickup: collect the warranty card from the shop.");
    card_item("- ", "Online order with home delivery: receive the warranty card from the delivery person when you receive the product.");
    card_item("- ", "The warranty card shows the product details, IMEI/serial number, purchase date and warranty validity.");
    card_rule();
    card_title("HOW TO CLAIM WARRANTY", COLOR_CYAN);
    card_rule();
    card_item("1. ", "Bring the phone to " SHOP_NAME ", " SHOP_ADDRESS ".");
    card_item("2. ", "Bring the original purchase receipt and the warranty card.");
    card_item("3. ", "The claim is handled according to the one-year warranty policy.");
    card_item("   ", "Questions? Call " SHOP_PHONE ".");
    card_rule();
}

/* =====================================================================
 *  Product catalog
 *  Specifications: Apple's official technical specifications for the
 *  international (nano-SIM + eSIM) models. RAM is not published by Apple;
 *  the values below are the figures reported from Apple's Xcode tools.
 *  Prices: TRINITY estimate = Apple US launch price x USD_TO_BDT, rounded
 *  to the nearest Tk 100. They are not official Apple prices.
 * ===================================================================== */

#define FAM_2026 "iPhone 18 Pro & iPhone Duo (2026)"
#define FAM_17   "iPhone 17 & iPhone Air (2025-2026)"
#define FAM_16   "iPhone 16 (2024-2025)"
#define FAM_15   "iPhone 15 (2023)"
#define DISP_PRO "Super Retina XDR OLED, ProMotion 120Hz, Always-On"
#define DISP_DI  "Super Retina XDR OLED, 60Hz, Dynamic Island"
#define DISP_60  "Super Retina XDR OLED, 60Hz"
#define CAM_PRO3 "48MP Fusion Main + 48MP Ultra Wide + 48MP 4x Telephoto"
#define CAM_16P  "48MP Fusion + 48MP Ultra Wide + 12MP 5x Telephoto"
#define CHG_18P  "USB-C: 50% in ~15 min (60W adapter); MagSafe/Qi2 up to 25W"
#define CHG_17   "USB-C: 50% in 20 min (40W adapter); MagSafe/Qi2 up to 25W"
#define CHG_16   "USB-C: 50% in ~30 min (20W adapter); MagSafe up to 25W"
#define CHG_15   "USB-C: 50% in ~30 min (20W adapter); MagSafe/Qi2 up to 15W"
#define NET_5G   "5G / 4G LTE"

/* Rounds an Apple US launch price converted to BDT to the nearest Tk 100. */
static double estimate_shop_price(int usdPrice) {
    double bdt = usdPrice * USD_TO_BDT;
    return (double)((long)((bdt + 50.0) / 100.0) * 100L);
}

static int load_builtin_catalog(Product products[]) {
    static const Product builtin[] = {
        /* id, model, family, USD, price, RAM, storage, colors,
           display size, display type, chip, rear camera, front camera,
           battery, hours, charging, OS, network, weight, stock */
        {1, "iPhone 18 Pro", FAM_2026, 1199, 0, 12, "256GB / 512GB / 1TB / 2TB",
         "Black, Silver, Glacier, Burgundy", "6.3 inches", DISP_PRO, "A20 Pro", CAM_PRO3,
         "18MP Center Stage", "Up to 34 hrs video playback", 34, CHG_18P,
         "iOS 27 at launch", NET_5G, 211, 8},
        {2, "iPhone 18 Pro Max", FAM_2026, 1299, 0, 12, "256GB / 512GB / 1TB / 2TB",
         "Black, Silver, Glacier, Burgundy", "6.9 inches", DISP_PRO, "A20 Pro", CAM_PRO3,
         "18MP Center Stage", "Up to 43 hrs video playback", 43, CHG_18P,
         "iOS 27 at launch", NET_5G, 249, 6},
        {3, "iPhone Duo", FAM_2026, 1999, 0, 0, "256GB / 512GB / 1TB / 2TB",
         "Night Sky, Star White", "7.6\" inner + 5.4\" outer",
         "Super Retina XDR OLED (folding inner), ProMotion 120Hz", "A20 Pro",
         "48MP Fusion Main + 48MP Ultra Wide",
         "12MP Center Stage (outer) + under-display camera (inner)",
         "Up to 44 hrs video (outer), 31 hrs (inner)", 44,
         "USB-C: 50% in ~20 min (60W adapter); MagSafe/Qi2 up to 25W",
         "iOS 27 at launch", NET_5G, 254, 3},
        {4, "iPhone 17e", FAM_17, 599, 0, 8, "256GB / 512GB",
         "Black, White, Soft Pink", "6.1 inches", DISP_60, "A19", "48MP Fusion (single camera)",
         "12MP TrueDepth", "Up to 26 hrs video playback", 26,
         "USB-C: 50% in ~30 min (20W adapter); MagSafe/Qi2 up to 15W",
         "iOS 26 at launch", NET_5G, 169, 12},
        {5, "iPhone 17", FAM_17, 799, 0, 8, "256GB / 512GB",
         "Black, White, Mist Blue, Sage, Lavender", "6.3 inches", DISP_PRO, "A19",
         "48MP Fusion Main + 48MP Ultra Wide", "18MP Center Stage",
         "Up to 30 hrs video playback", 30, CHG_17, "iOS 26 at launch", NET_5G, 177, 10},
        {6, "iPhone Air", FAM_17, 999, 0, 12, "256GB / 512GB / 1TB",
         "Space Black, Cloud White, Light Gold, Sky Blue", "6.5 inches", DISP_PRO, "A19 Pro",
         "48MP Fusion (single camera)", "18MP Center Stage", "Up to 27 hrs video playback", 27,
         "USB-C: 50% in 30 min (20W adapter); MagSafe/Qi2 up to 20W",
         "iOS 26 at launch", "5G / 4G LTE (eSIM only)", 165, 5},
        {7, "iPhone 17 Pro", FAM_17, 1099, 0, 12, "256GB / 512GB / 1TB",
         "Silver, Cosmic Orange, Deep Blue", "6.3 inches", DISP_PRO, "A19 Pro", CAM_PRO3,
         "18MP Center Stage", "Up to 31 hrs video playback", 31, CHG_17,
         "iOS 26 at launch", NET_5G, 204, 8},
        {8, "iPhone 17 Pro Max", FAM_17, 1199, 0, 12, "256GB / 512GB / 1TB / 2TB",
         "Silver, Cosmic Orange, Deep Blue", "6.9 inches", DISP_PRO, "A19 Pro", CAM_PRO3,
         "18MP Center Stage", "Up to 37 hrs video playback", 37, CHG_17,
         "iOS 26 at launch", NET_5G, 231, 7},
        {9, "iPhone 16e", FAM_16, 599, 0, 8, "128GB / 256GB / 512GB",
         "Black, White", "6.1 inches", DISP_60, "A18", "48MP Fusion (single camera)",
         "12MP TrueDepth", "Up to 26 hrs video playback", 26,
         "USB-C: 50% in 30 min (20W adapter); Qi wireless 7.5W (no MagSafe)",
         "iOS 18 at launch", NET_5G, 167, 10},
        {10, "iPhone 16", FAM_16, 799, 0, 8, "128GB / 256GB / 512GB",
         "Black, White, Pink, Teal, Ultramarine", "6.1 inches", DISP_DI, "A18",
         "48MP Fusion + 12MP Ultra Wide", "12MP TrueDepth", "Up to 22 hrs video playback", 22,
         CHG_16, "iOS 18 at launch", NET_5G, 170, 9},
        {11, "iPhone 16 Plus", FAM_16, 899, 0, 8, "128GB / 256GB / 512GB",
         "Black, White, Pink, Teal, Ultramarine", "6.7 inches", DISP_DI, "A18",
         "48MP Fusion + 12MP Ultra Wide", "12MP TrueDepth", "Up to 27 hrs video playback", 27,
         CHG_16, "iOS 18 at launch", NET_5G, 199, 6},
        {12, "iPhone 16 Pro", FAM_16, 999, 0, 8, "128GB / 256GB / 512GB / 1TB",
         "Black Titanium, White Titanium, Natural Titanium, Desert Titanium", "6.3 inches",
         DISP_PRO, "A18 Pro", CAM_16P, "12MP TrueDepth", "Up to 27 hrs video playback", 27,
         CHG_16, "iOS 18 at launch", NET_5G, 199, 4},
        {13, "iPhone 16 Pro Max", FAM_16, 1199, 0, 8, "256GB / 512GB / 1TB",
         "Black Titanium, White Titanium, Natural Titanium, Desert Titanium", "6.9 inches",
         DISP_PRO, "A18 Pro", CAM_16P, "12MP TrueDepth", "Up to 33 hrs video playback", 33,
         CHG_16, "iOS 18 at launch", NET_5G, 227, 4},
        {14, "iPhone 15", FAM_15, 799, 0, 6, "128GB / 256GB / 512GB",
         "Black, Blue, Green, Yellow, Pink", "6.1 inches", DISP_DI, "A16 Bionic",
         "48MP Main + 12MP Ultra Wide", "12MP TrueDepth", "Up to 20 hrs video playback", 20,
         CHG_15, "iOS 17 at launch", NET_5G, 171, 5},
        {15, "iPhone 15 Plus", FAM_15, 899, 0, 6, "128GB / 256GB / 512GB",
         "Black, Blue, Green, Yellow, Pink", "6.7 inches", DISP_DI, "A16 Bionic",
         "48MP Main + 12MP Ultra Wide", "12MP TrueDepth", "Up to 26 hrs video playback", 26,
         CHG_15, "iOS 17 at launch", NET_5G, 201, 0}
    };
    int count = (int)(sizeof(builtin) / sizeof(builtin[0])), i;
    memcpy(products, builtin, sizeof(builtin));
    for (i = 0; i < count; i++) products[i].price = estimate_shop_price(products[i].usdPrice);
    return count;
}

static int save_products(const Product products[], int count) {
    return write_data_file(PRODUCT_FILE, CATALOG_MAGIC, products, sizeof(Product), count);
}

static void terminate_product_strings(Product *p) {
    p->model[sizeof(p->model) - 1] = '\0';
    p->family[sizeof(p->family) - 1] = '\0';
    p->storage[sizeof(p->storage) - 1] = '\0';
    p->colors[sizeof(p->colors) - 1] = '\0';
    p->displaySize[sizeof(p->displaySize) - 1] = '\0';
    p->displayType[sizeof(p->displayType) - 1] = '\0';
    p->chip[sizeof(p->chip) - 1] = '\0';
    p->rearCamera[sizeof(p->rearCamera) - 1] = '\0';
    p->frontCamera[sizeof(p->frontCamera) - 1] = '\0';
    p->battery[sizeof(p->battery) - 1] = '\0';
    p->charging[sizeof(p->charging) - 1] = '\0';
    p->os[sizeof(p->os) - 1] = '\0';
    p->network[sizeof(p->network) - 1] = '\0';
}

/* Loads the saved catalog (which holds the current stock levels). If the
 * file is missing, damaged or from an older version, the built-in catalog
 * is used and saved. */
static int load_products(Product products[]) {
    int count = read_data_file(PRODUCT_FILE, CATALOG_MAGIC, products, sizeof(Product), MAX_PRODUCTS);
    int i, j, valid = count > 0;
    for (i = 0; valid && i < count; i++) {
        terminate_product_strings(&products[i]);
        if (products[i].id <= 0 || products[i].model[0] == '\0' || products[i].price != products[i].price ||
            products[i].price <= 0 || products[i].price > 100000000.0 || products[i].stock < 0 ||
            products[i].stock > 100000 || products[i].ramGB < 0 || products[i].batteryHours < 0 ||
            products[i].weightGrams < 0) valid = 0;
        for (j = 0; j < i; j++) if (products[j].id == products[i].id) valid = 0;
    }
    if (!valid) {
        count = load_builtin_catalog(products);
        if (!save_products(products, count))
            printf(COLOR_RED "Warning: the catalog file could not be saved. Stock changes will not be kept." COLOR_RESET "\n");
    }
    return count;
}

static int find_product(const Product products[], int count, int id) {
    int i;
    for (i = 0; i < count; i++) if (products[i].id == id) return i;
    return -1;
}

static void print_catalog_note(void) {
    printf(COLOR_YELLOW "Prices" COLOR_RESET ": TRINITY shop estimates in BDT for the base storage model.\n"
           "        Apple US launch price x %.2f BDT/USD (Bangladesh Bank, %s),\n"
           "        rounded to the nearest Tk 100. These are not official Apple prices.\n"
           COLOR_YELLOW "Specs" COLOR_RESET " : Apple's official technical specifications (international models).\n"
           "        RAM is not published by Apple; RAM values are reported figures.\n",
           USD_TO_BDT, RATE_DATE);
}

static void print_product_card(const Product *p) {
    char title[80], buffer[128], number[32], storageBase[16];
    card_rule();
    snprintf(title, sizeof(title), "[ID %d] %s", p->id, p->model);
    card_title(title, COLOR_CYAN);
    card_rule();
    snprintf(number, sizeof(number), "%d", p->id);
    card_field("Product ID", number, "");
    card_field("Model", p->model, COLOR_BOLD);
    base_storage(p, storageBase, sizeof(storageBase));
    format_tk(p->price, number, sizeof(number));
    snprintf(buffer, sizeof(buffer), "%s (shop estimate, %s model)", number, storageBase);
    card_field("Price (BDT)", buffer, COLOR_GREEN COLOR_BOLD);
    format_number(p->usdPrice, number, sizeof(number));
    snprintf(buffer, sizeof(buffer), "Apple US launch price USD %s", number);
    card_field("Price basis", buffer, "");
    format_ram(p, buffer, sizeof(buffer), 1);
    card_field("RAM", buffer, "");
    card_field("Storage", p->storage, "");
    card_field("Colors", p->colors, "");
    card_field("Display size", p->displaySize, "");
    card_field("Display type", p->displayType, "");
    card_field("Processor", p->chip, "");
    card_field("Rear camera", p->rearCamera, "");
    card_field("Front camera", p->frontCamera, "");
    card_field("Battery", p->battery, "");
    card_field("Charging", p->charging, "");
    card_field("OS", p->os, "");
    card_field("Network", p->network, "");
    format_weight(p->weightGrams, buffer, sizeof(buffer));
    card_field("Weight", buffer, "");
    card_field("Warranty", "1 year + physical warranty card", "");
    format_stock(p->stock, buffer, sizeof(buffer));
    card_field("Stock", buffer, p->stock > 0 ? COLOR_GREEN : COLOR_RED);
    card_rule();
}

/* Compact table grouped by family. `show` may be NULL (= list all) or an
 * array of flags marking which products to list. */
static void list_products_compact(const Product products[], int count, const int show[]) {
    const char *lastFamily = "";
    char price[32], ram[16], storage[16], stock[24];
    int i;
    const char *rule = "+-----+--------------------+-------------+--------+--------+--------------+\n";
    printf("%s", rule);
    printf("| " COLOR_BOLD "%3s" COLOR_RESET " | " COLOR_BOLD "%-18s" COLOR_RESET " | " COLOR_BOLD "%11s" COLOR_RESET
           " | " COLOR_BOLD "%-6s" COLOR_RESET " | " COLOR_BOLD "%-6s" COLOR_RESET " | " COLOR_BOLD "%-12s" COLOR_RESET " |\n",
           "ID", "Model", "Price (BDT)", "RAM", "From", "Stock");
    printf("%s", rule);
    for (i = 0; i < count; i++) {
        if (show != NULL && !show[i]) continue;
        if (strcmp(lastFamily, products[i].family) != 0) {
            printf("| " COLOR_MAGENTA COLOR_BOLD "%-70s" COLOR_RESET " |\n", products[i].family);
            lastFamily = products[i].family;
        }
        format_tk(products[i].price, price, sizeof(price));
        format_ram(&products[i], ram, sizeof(ram), 0);
        base_storage(&products[i], storage, sizeof(storage));
        format_stock(products[i].stock, stock, sizeof(stock));
        printf("| " COLOR_CYAN "%3d" COLOR_RESET " | %-18.18s | " COLOR_GREEN "%11s" COLOR_RESET " | %-6s | %-6s | %s%-12s" COLOR_RESET " |\n",
               products[i].id, products[i].model, price, ram, storage,
               products[i].stock > 0 ? "" : COLOR_RED, stock);
    }
    printf("%s", rule);
    printf("RAM: reported figure (Apple does not publish RAM); N/D = not disclosed. From = base storage.\n");
}

/* Lets the customer open the full specification card of any product. */
static void product_details_loop(const Product products[], int count) {
    int id, index;
    for (;;) {
        id = read_int("\nEnter a Product ID to see full details (0 = back to home menu): ", 0, 9999);
        if (id == 0) return;
        index = find_product(products, count, id);
        if (index < 0) {
            printf(COLOR_RED "There is no iPhone with Product ID %d. Please choose an ID from the table." COLOR_RESET "\n", id);
            continue;
        }
        printf("\n");
        print_product_card(&products[index]);
    }
}

static void browse_catalog(const Product products[], int count) {
    print_section(SHOP_NAME " - Apple iPhone Catalog");
    if (count == 0) {
        print_not_found("NO PRODUCTS", "The catalog is empty right now.", NULL);
        pause_for_menu();
        return;
    }
    print_catalog_note();
    list_products_compact(products, count, NULL);
    printf("%d iPhone models listed.\n", count);
    product_details_loop(products, count);
}

/* =====================================================================
 *  Brand restriction: the shop sells Apple iPhones only
 * ===================================================================== */

static const BrandInfo UNAVAILABLE_BRANDS[] = {
    {"samsung", "Samsung", 1}, {"galaxy", "Samsung", 1}, {"xiaomi", "Xiaomi", 1},
    {"redmi", "Xiaomi", 1}, {"poco", "Xiaomi", 1}, {"vivo", "Vivo", 1}, {"iqoo", "iQOO", 1},
    {"oppo", "Oppo", 1}, {"oneplus", "OnePlus", 1}, {"one plus", "OnePlus", 1},
    {"realme", "Realme", 1}, {"huawei", "Huawei", 1}, {"honor", "Honor", 1}, {"nokia", "Nokia", 1},
    {"motorola", "Motorola", 1}, {"moto", "Motorola", 1}, {"google pixel", "Google Pixel", 1},
    {"pixel phone*", "Google Pixel", 1}, {"infinix", "Infinix", 1}, {"tecno", "Tecno", 1},
    {"itel", "itel", 1}, {"symphony", "Symphony", 1}, {"walton", "Walton", 1}, {"sony", "Sony", 1},
    {"xperia", "Sony", 1}, {"asus", "Asus", 1}, {"lenovo", "Lenovo", 1}, {"lg", "LG", 1},
    {"nothing phone*", "Nothing", 1}, {"zte", "ZTE", 1}, {"nubia", "Nubia", 1}, {"meizu", "Meizu", 1},
    {"htc", "HTC", 1}, {"blackberry", "BlackBerry", 1}, {"tcl", "TCL", 1}, {"android", "Android", 1},
    /* Apple products that are not iPhones */
    {"ipad*", "iPads", 0}, {"macbook*", "MacBooks", 0}, {"imac*", "iMacs", 0},
    {"apple watch*", "Apple Watches", 0}, {"airpod*", "AirPods", 0}, {"ipod*", "iPods", 0},
    {NULL, NULL, 0}
};

/* Appends `name` to a list such as "Samsung, Vivo and Oppo". */
static void join_name(char *out, size_t size, const char *name, int index, int total) {
    size_t used = strlen(out);
    const char *separator = index == 0 ? "" : (index == total - 1 ? " and " : ", ");
    snprintf(out + used, size - used, "%s%s", separator, name);
}

/* Builds the "not available" message for every other brand or non-iPhone
 * Apple product named in the text. Returns 0 if none is mentioned. */
static int unavailable_brand_message(const char *normalizedText, char *out, size_t size) {
    const char *phones[8], *others[8];
    char list[160] = "";
    int phoneCount = 0, otherCount = 0, i, j, seen;
    for (i = 0; UNAVAILABLE_BRANDS[i].keyword != NULL; i++) {
        const BrandInfo *b = &UNAVAILABLE_BRANDS[i];
        if (!has_word(normalizedText, b->keyword)) continue;
        seen = 0;
        for (j = 0; j < phoneCount; j++) if (strcmp(phones[j], b->name) == 0) seen = 1;
        for (j = 0; j < otherCount; j++) if (strcmp(others[j], b->name) == 0) seen = 1;
        if (seen) continue;
        if (b->phoneBrand && phoneCount < 8) phones[phoneCount++] = b->name;
        else if (!b->phoneBrand && otherCount < 8) others[otherCount++] = b->name;
    }
    if (phoneCount == 0 && otherCount == 0) return 0;
    for (i = 0; i < phoneCount; i++) join_name(list, sizeof(list), phones[i], i, phoneCount);
    if (phoneCount > 0) strncat(list, " phones", sizeof(list) - strlen(list) - 1);
    if (phoneCount > 0 && otherCount > 0) strncat(list, " and ", sizeof(list) - strlen(list) - 1);
    for (i = 0; i < otherCount; i++) join_name(list, sizeof(list), others[i], i, otherCount);
    snprintf(out, size, "Sorry! %s are currently not available at " SHOP_NAME ". We exclusively offer Apple iPhones.",
             list);
    return 1;
}

/* =====================================================================
 *  Product search (by Product ID, model name, model number or chipset)
 * ===================================================================== */

static void product_key(const Product *p, char *out, size_t size) {
    char normalized[64];
    normalize_text(p->model, normalized, sizeof(normalized));
    copy_text(out, size, strncmp(normalized, "iphone ", 7) == 0 ? normalized + 7 : normalized);
}

/* One search word against the words of a product's model name and chip.
 * Numbers match model numbers ("16" matches "16" and "16e", not "160");
 * other words match the beginning of a word ("pro", "a19", "max"). */
static int token_matches_product(const char *token, const Product *p) {
    char text[96], word[32];
    const char *cursor;
    size_t tokenLength = strlen(token);
    int numeric = is_all_digits(token);
    snprintf(text, sizeof(text), "%s %s", p->model, p->chip);
    normalize_text(text, text, sizeof(text));
    for (cursor = text; *cursor != '\0';) {
        while (*cursor == ' ') cursor++;
        if (*cursor == '\0') break;
        copy_word(cursor, word, sizeof(word));
        cursor += strlen(word);
        if (strncmp(word, token, tokenLength) != 0) continue;
        if (!numeric || !isdigit((unsigned char)word[tokenLength])) return 1;
    }
    return 0;
}

static void search_products(const Product products[], int count) {
    char query[100], norm[128], word[32], tokens[8][32], line[200], shown[64];
    const char *cursor;
    int matched[MAX_PRODUCTS], i, t, tokenCount = 0, found = 0, idMatch = -1, hasNumber = 0;
    int typedIphone = 0, typedId = 0;

    print_section("Search for an iPhone");
    printf("Search by Product ID (e.g. 5), model name (e.g. Air, 16 Pro Max),\n"
           "model number (e.g. 17) or chipset (e.g. A19, A18 Pro).\n");
    if (!read_line("Search: ", query, sizeof(query))) { pause_for_menu(); return; }
    normalize_text(query, norm, sizeof(norm));
    if (norm[0] == '\0') {
        print_not_found("NOTHING TO SEARCH", "You did not type a search word.",
                        "Try a model name such as \"Air\", a model number such as \"17\" or a chip such as \"A19\".");
        pause_for_menu();
        return;
    }

    /* 1. Other brands and non-iPhone Apple products are not sold here. */
    if (unavailable_brand_message(norm, line, sizeof(line))) {
        print_not_found("BRAND NOT AVAILABLE", line, "Choose option 1 to browse our Apple iPhone collection.");
        pause_for_menu();
        return;
    }

    /* 2. Split the query into words, ignoring "apple", "iphone", "id". */
    shown[0] = '\0';
    for (cursor = norm; *cursor != '\0' && tokenCount < 8;) {
        while (*cursor == ' ') cursor++;
        if (*cursor == '\0') break;
        copy_word(cursor, word, sizeof(word));
        cursor += strlen(word);
        if (strcmp(word, "iphone") == 0 || strcmp(word, "iphones") == 0) typedIphone = 1;
        if (strcmp(word, "id") == 0 || (strncmp(word, "id", 2) == 0 && is_all_digits(word + 2))) typedId = 1;
        if (strcmp(word, "apple") == 0 || strcmp(word, "iphone") == 0 || strcmp(word, "iphones") == 0 ||
            strcmp(word, "phone") == 0 || strcmp(word, "model") == 0 || strcmp(word, "id") == 0 ||
            strcmp(word, "chip") == 0 || strcmp(word, "chipset") == 0) continue;
        if (strncmp(word, "id", 2) == 0 && is_all_digits(word + 2)) memmove(word, word + 2, strlen(word + 2) + 1);
        copy_text(tokens[tokenCount++], sizeof(tokens[0]), word);
        if (is_all_digits(word)) hasNumber = 1;
        {
            char display[32];
            model_word_display(word, display, sizeof(display));
            if (shown[0] != '\0') strncat(shown, " ", sizeof(shown) - strlen(shown) - 1);
            strncat(shown, display, sizeof(shown) - strlen(shown) - 1);
        }
    }

    /* "iphone" or "apple iphone" alone: every product is an iPhone. */
    if (tokenCount == 0) {
        printf("\nAll our phones are Apple iPhones. Here is the full list:\n");
        list_products_compact(products, count, NULL);
        product_details_loop(products, count);
        return;
    }

    /* 3. A single number can be a Product ID and/or a model number.
     *    "iPhone 14" is a model number only, never Product ID 14. */
    if (tokenCount == 1 && is_all_digits(tokens[0]) && (!typedIphone || typedId)) {
        long id = strtol(tokens[0], NULL, 10);
        if (id > 0 && id < 100000) idMatch = find_product(products, count, (int)id);
    }
    for (i = 0; i < count; i++) {
        matched[i] = (i == idMatch);
        if (!matched[i]) {
            int all = 1;
            for (t = 0; t < tokenCount && all; t++) all = token_matches_product(tokens[t], &products[i]);
            matched[i] = all;
        }
        if (matched[i]) found++;
    }

    if (found == 0) {
        if (hasNumber || typedIphone) {
            snprintf(line, sizeof(line), "Sorry! iPhone %s is currently not available at " SHOP_NAME ".", shown);
            print_not_found("MODEL NOT AVAILABLE", line, "Choose option 1 to see the iPhone models we sell.");
        } else {
            snprintf(line, sizeof(line), "No iPhone in our catalog matches \"%.50s\".", query);
            print_not_found("NO MATCH FOUND", line,
                            "Try a model name (Air, Pro Max), a model number (16, 17) or a chip (A18, A19).");
        }
        pause_for_menu();
        return;
    }

    printf("\n%d iPhone(s) found for \"%s\".\n", found, query);
    if (idMatch >= 0)
        printf("Product ID %d is %s.\n", products[idMatch].id, products[idMatch].model);
    if (found <= 2) {
        for (i = 0; i < count; i++) {
            if (!matched[i]) continue;
            printf("\n");
            print_product_card(&products[i]);
        }
        pause_for_menu();
    } else {
        list_products_compact(products, count, matched);
        product_details_loop(products, count);
    }
}

/* =====================================================================
 *  Compare two iPhones side by side
 * ===================================================================== */

static void cmp_rule(void) {
    putchar('+');
    repeat_char('-', CMP_LABEL_W + 2);
    putchar('+');
    repeat_char('-', CMP_COL_W + 2);
    putchar('+');
    repeat_char('-', CMP_COL_W + 2);
    printf("+\n");
}

/* winner: 0 = none, 1 = left column, 2 = right column (shown in green) */
static void cmp_row(const char *label, const char *left, const char *right, int winner) {
    const char *a = (left != NULL && left[0] != '\0') ? left : "-";
    const char *b = (right != NULL && right[0] != '\0') ? right : "-";
    char chunkA[160], chunkB[160];
    int first = 1, gotA, gotB;
    for (;;) {
        gotA = wrap_take(&a, CMP_COL_W, chunkA, sizeof(chunkA));
        gotB = wrap_take(&b, CMP_COL_W, chunkB, sizeof(chunkB));
        if (!gotA && !gotB) break;
        printf("| " COLOR_BOLD "%-*s" COLOR_RESET " | %s%-*s" COLOR_RESET " | %s%-*s" COLOR_RESET " |\n",
               CMP_LABEL_W, first ? label : "",
               winner == 1 ? COLOR_GREEN COLOR_BOLD : "", CMP_COL_W, chunkA,
               winner == 2 ? COLOR_GREEN COLOR_BOLD : "", CMP_COL_W, chunkB);
        first = 0;
    }
}

static int lower_wins(double a, double b) {
    if (a <= 0 || b <= 0 || a == b) return 0;
    return a < b ? 1 : 2;
}

static int higher_wins(double a, double b) {
    if (a <= 0 || b <= 0 || a == b) return 0;
    return a > b ? 1 : 2;
}

static void print_comparison(const Product *a, const Product *b) {
    char left[160], right[160], diff[48];
    int priceWin = lower_wins(a->price, b->price);
    int ramWin = higher_wins(a->ramGB, b->ramGB);
    int batteryWin = higher_wins(a->batteryHours, b->batteryHours);
    int weightWin = lower_wins(a->weightGrams, b->weightGrams);

    print_section("iPhone Comparison");
    cmp_rule();
    printf("| " COLOR_BOLD "%-*s" COLOR_RESET " | " COLOR_CYAN COLOR_BOLD "%-*.*s" COLOR_RESET
           " | " COLOR_CYAN COLOR_BOLD "%-*.*s" COLOR_RESET " |\n",
           CMP_LABEL_W, "Feature", CMP_COL_W, CMP_COL_W, a->model, CMP_COL_W, CMP_COL_W, b->model);
    cmp_rule();
    snprintf(left, sizeof(left), "%s (ID %d)", a->model, a->id);
    snprintf(right, sizeof(right), "%s (ID %d)", b->model, b->id);
    cmp_row("Model", left, right, 0);
    format_tk(a->price, left, sizeof(left));
    format_tk(b->price, right, sizeof(right));
    cmp_row("Price (BDT)", left, right, priceWin);
    format_ram(a, left, sizeof(left), 0);
    format_ram(b, right, sizeof(right), 0);
    cmp_row("RAM", left, right, ramWin);
    cmp_row("Storage", a->storage, b->storage, 0);
    snprintf(left, sizeof(left), "%s, %s", a->displaySize, a->displayType);
    snprintf(right, sizeof(right), "%s, %s", b->displaySize, b->displayType);
    cmp_row("Display", left, right, 0);
    cmp_row("Processor", a->chip, b->chip, 0);
    cmp_row("Rear camera", a->rearCamera, b->rearCamera, 0);
    cmp_row("Front camera", a->frontCamera, b->frontCamera, 0);
    cmp_row("Battery", a->battery, b->battery, batteryWin);
    cmp_row("Charging", a->charging, b->charging, 0);
    cmp_row("OS", a->os, b->os, 0);
    cmp_row("Network", a->network, b->network, 0);
    format_weight(a->weightGrams, left, sizeof(left));
    format_weight(b->weightGrams, right, sizeof(right));
    cmp_row("Weight", left, right, weightWin);
    cmp_row("Warranty", "1 year", "1 year", 0);
    format_stock(a->stock, left, sizeof(left));
    format_stock(b->stock, right, sizeof(right));
    cmp_row("Stock", left, right, 0);
    cmp_rule();

    printf("\n" COLOR_BOLD "Summary" COLOR_RESET " (the better value is shown in green above)\n");
    if (priceWin) {
        format_tk(priceWin == 1 ? b->price - a->price : a->price - b->price, diff, sizeof(diff));
        printf("  - Lower price    : %s (%s cheaper)\n", priceWin == 1 ? a->model : b->model, diff);
    } else {
        printf("  - Price          : both cost the same\n");
    }
    if (ramWin) printf("  - More RAM       : %s\n", ramWin == 1 ? a->model : b->model);
    if (batteryWin) {
        int extra = batteryWin == 1 ? a->batteryHours - b->batteryHours : b->batteryHours - a->batteryHours;
        printf("  - Longer battery : %s (+%d hrs video playback)\n", batteryWin == 1 ? a->model : b->model, extra);
    }
    if (weightWin) {
        int lighter = weightWin == 1 ? b->weightGrams - a->weightGrams : a->weightGrams - b->weightGrams;
        printf("  - Lighter        : %s (%d g lighter)\n", weightWin == 1 ? a->model : b->model, lighter);
    }
    printf("Prices are TRINITY shop estimates; specifications are Apple's official figures.\n");
}

/* Asks for a Product ID until a valid one (or 0 to cancel) is entered. */
static int ask_product_index(const Product products[], int count, const char *prompt) {
    int id, index;
    for (;;) {
        id = read_int(prompt, 0, 9999);
        if (id == 0) return -1;
        index = find_product(products, count, id);
        if (index >= 0) return index;
        printf(COLOR_RED "There is no iPhone with Product ID %d. Please choose an ID from the table." COLOR_RESET "\n", id);
    }
}

static void compare_products(const Product products[], int count) {
    int a, b;
    print_section("Compare Two iPhones");
    if (count < 2) {
        print_not_found("NOT ENOUGH PRODUCTS", "At least two iPhones are needed for a comparison.", NULL);
        pause_for_menu();
        return;
    }
    list_products_compact(products, count, NULL);
    a = ask_product_index(products, count, "First iPhone - Product ID (0 to cancel): ");
    if (a < 0) { printf("Comparison cancelled.\n"); return; }
    for (;;) {
        b = ask_product_index(products, count, "Second iPhone - Product ID (0 to cancel): ");
        if (b < 0) { printf("Comparison cancelled.\n"); return; }
        if (b != a) break;
        printf(COLOR_RED "Please choose a different iPhone for the second phone." COLOR_RESET "\n");
    }
    print_comparison(&products[a], &products[b]);
    pause_for_menu();
}

/* =====================================================================
 *  Customers: registration, login and logout
 * ===================================================================== */

static int normalize_bd_phone(const char *input, char *out, size_t size);

static int create_password_hash(const char *password, const unsigned char salt[PASSWORD_SALT_BYTES],
                                unsigned char hash[PASSWORD_HASH_BYTES]) {
#ifdef _WIN32
    BCRYPT_ALG_HANDLE algorithm = NULL;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL,
                                                  BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (status >= 0) {
        status = BCryptDeriveKeyPBKDF2(algorithm, (PUCHAR)password, (ULONG)strlen(password),
                                       (PUCHAR)salt, PASSWORD_SALT_BYTES, PASSWORD_ITERATIONS,
                                       hash, PASSWORD_HASH_BYTES, 0);
        BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    return status >= 0;
#else
    return PKCS5_PBKDF2_HMAC(password, (int)strlen(password), salt, PASSWORD_SALT_BYTES,
                              PASSWORD_ITERATIONS, EVP_sha256(), PASSWORD_HASH_BYTES, hash) == 1;
#endif
}

static int generate_password_salt(unsigned char salt[PASSWORD_SALT_BYTES]) {
#ifdef _WIN32
    return BCryptGenRandom(NULL, salt, PASSWORD_SALT_BYTES, BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0;
#else
    return RAND_bytes(salt, PASSWORD_SALT_BYTES) == 1;
#endif
}

static int constant_time_equal(const unsigned char *a, const unsigned char *b, size_t size) {
    unsigned char difference = 0;
    size_t i;
    for (i = 0; i < size; i++) difference |= (unsigned char)(a[i] ^ b[i]);
    return difference == 0;
}

static void clear_secret(char *secret, size_t size) {
    volatile char *p = (volatile char *)secret;
    while (size-- > 0) *p++ = '\0';
}

static int save_customers(const Customer customers[], int count) {
    return write_data_file(ACCOUNT_FILE, ACCOUNT_MAGIC, customers, sizeof(Customer), count);
}

/* Converts an account file from the previous version (name, phone and
 * password hash only). Email and address are left empty; the customer is
 * asked for a delivery address when ordering. */
static int migrate_v1_accounts(Customer customers[]) {
    static CustomerV1 old[MAX_CUSTOMERS];
    char backupPath[64];
    int count = read_data_file(ACCOUNT_FILE, ACCOUNT_MAGIC_V1, old, sizeof(CustomerV1), MAX_CUSTOMERS), i;
    if (count < 0) return -1;
    for (i = 0; i < count; i++) {
        memset(&customers[i], 0, sizeof(Customer));
        old[i].name[sizeof(old[i].name) - 1] = '\0';
        old[i].phone[sizeof(old[i].phone) - 1] = '\0';
        copy_text(customers[i].name, sizeof(customers[i].name), old[i].name);
        copy_text(customers[i].phone, sizeof(customers[i].phone), old[i].phone);
        memcpy(customers[i].passwordSalt, old[i].passwordSalt, PASSWORD_SALT_BYTES);
        memcpy(customers[i].passwordHash, old[i].passwordHash, PASSWORD_HASH_BYTES);
    }
    snprintf(backupPath, sizeof(backupPath), "%s.v1.bak", ACCOUNT_FILE);
    remove(backupPath);
    if (rename(ACCOUNT_FILE, backupPath) == 0 && !save_customers(customers, count)) {
        rename(backupPath, ACCOUNT_FILE);   /* keep the old file if saving failed */
    }
    return count;
}

/* Returns the number of accounts, or -1 if the account file is damaged. */
static int load_customer_accounts(Customer customers[]) {
    FILE *file = fopen(ACCOUNT_FILE, "rb");
    char tag[8], normalized[24];
    int count, i;
    if (file == NULL) return 0;
    if (fread(tag, 1, sizeof(tag), file) != sizeof(tag)) { fclose(file); return -1; }
    fclose(file);
    if (memcmp(tag, ACCOUNT_MAGIC_V1, 8) == 0) count = migrate_v1_accounts(customers);
    else count = read_data_file(ACCOUNT_FILE, ACCOUNT_MAGIC, customers, sizeof(Customer), MAX_CUSTOMERS);
    if (count < 0) return -1;
    for (i = 0; i < count; i++) {
        customers[i].name[sizeof(customers[i].name) - 1] = '\0';
        customers[i].phone[sizeof(customers[i].phone) - 1] = '\0';
        customers[i].email[sizeof(customers[i].email) - 1] = '\0';
        customers[i].address[sizeof(customers[i].address) - 1] = '\0';
        if (customers[i].name[0] == '\0' ||
            !normalize_bd_phone(customers[i].phone, normalized, sizeof(normalized))) return -1;
        copy_text(customers[i].phone, sizeof(customers[i].phone), normalized);
    }
    return count;
}

static int find_customer_by_phone(const Customer customers[], int count, const char *phone) {
    int i;
    for (i = 0; i < count; i++) if (strcmp(customers[i].phone, phone) == 0) return i;
    return -1;
}

static int find_customer_by_email(const Customer customers[], int count, const char *email) {
    int i;
    for (i = 0; i < count; i++) if (customers[i].email[0] != '\0' && equals_ignore_case(customers[i].email, email)) return i;
    return -1;
}

/* Letters, spaces, dots, hyphens and apostrophes; at least two letters. */
static int valid_full_name(const char *name) {
    int letters = 0;
    if (!isalpha((unsigned char)name[0])) return 0;
    for (; *name != '\0'; name++) {
        unsigned char c = (unsigned char)*name;
        if (isalpha(c)) letters++;
        else if (c != ' ' && c != '.' && c != '-' && c != '\'') return 0;
    }
    return letters >= 2;
}

/* Accepts 01XXXXXXXXX, +8801XXXXXXXXX or 8801XXXXXXXXX (spaces/dashes ok).
 * Writes the normalized 11-digit form to `out`. */
static int normalize_bd_phone(const char *input, char *out, size_t size) {
    char digits[32];
    size_t n = 0;
    const char *p = input;
    for (; *p != '\0'; p++) {
        if (isdigit((unsigned char)*p)) {
            if (n + 1 >= sizeof(digits)) return 0;
            digits[n++] = *p;
        } else if (*p != ' ' && *p != '-' && *p != '+' && *p != '(' && *p != ')') {
            return 0;
        }
    }
    digits[n] = '\0';
    p = digits;
    if (n == 13 && strncmp(digits, "880", 3) == 0) {
        p = digits + 2;
        n = 11;
    }
    if (n != 11 || p[0] != '0' || p[1] != '1' || p[2] < '3' || p[2] > '9') return 0;
    copy_text(out, size, p);
    return 1;
}

/* Simple email check: name@domain.tld, no spaces, one '@'. */
static int valid_email(const char *email) {
    const char *at = strchr(email, '@'), *dot, *p;
    size_t length = strlen(email);
    if (length < 6 || length > 63 || at == NULL || at == email || strchr(at + 1, '@') != NULL) return 0;
    for (p = email; *p != '\0'; p++) {
        unsigned char c = (unsigned char)*p;
        if (c > 127 || isspace(c) || !(isalnum(c) || strchr("@._-+", c) != NULL)) return 0;
    }
    dot = strrchr(at, '.');
    if (dot == NULL || dot == at + 1 || strlen(dot + 1) < 2 || email[length - 1] == '.') return 0;
    if (strstr(email, "..") != NULL || at[1] == '.' || at[-1] == '.') return 0;
    return 1;
}

static int valid_address(const char *address) {
    int letters = 0;
    size_t length = strlen(address);
    if (length < 10 || length > 139) return 0;
    for (; *address != '\0'; address++) {
        unsigned char c = (unsigned char)*address;
        if (c > 127 || !isprint(c)) return 0;
        if (isalpha(c)) letters++;
    }
    return letters >= 3;
}

/* The ask_* functions return 1 on success or 0 if the user pressed Enter
 * on an empty line to cancel. They keep asking until the input is valid. */
static int ask_name(char *name, size_t size) {
    char line[128];
    for (;;) {
        if (!read_line("Full name (Enter to cancel): ", line, sizeof(line))) continue;
        if (line[0] == '\0') return 0;
        if (strlen(line) >= size) {
            printf(COLOR_RED "The name is too long (maximum %d characters)." COLOR_RESET "\n", (int)size - 1);
            continue;
        }
        if (valid_full_name(line)) { copy_text(name, size, line); return 1; }
        printf(COLOR_RED "Please enter a real name using letters only (for example: Rahim Uddin)." COLOR_RESET "\n");
    }
}

static int ask_phone(char *phone, size_t size) {
    char line[48];
    for (;;) {
        if (!read_line("Mobile number (e.g. 01712345678, Enter to cancel): ", line, sizeof(line))) continue;
        if (line[0] == '\0') return 0;
        if (normalize_bd_phone(line, phone, size)) return 1;
        printf(COLOR_RED "That is not a valid Bangladeshi mobile number (11 digits starting with 013-019)." COLOR_RESET "\n");
    }
}

static int ask_email(char *email, size_t size, const Customer customers[], int count) {
    char line[128];
    for (;;) {
        if (!read_line("Email address (Enter to cancel): ", line, sizeof(line))) continue;
        if (line[0] == '\0') return 0;
        if (!valid_email(line)) {
            printf(COLOR_RED "Please enter a valid email address (for example: name@example.com)." COLOR_RESET "\n");
            continue;
        }
        if (find_customer_by_email(customers, count, line) >= 0) {
            printf(COLOR_RED "This email address is already registered. Please use a different email." COLOR_RESET "\n");
            continue;
        }
        copy_text(email, size, line);
        return 1;
    }
}

static int ask_address(const char *prompt, char *address, size_t size) {
    char line[220];
    for (;;) {
        if (!read_line(prompt, line, sizeof(line))) continue;
        if (line[0] == '\0') return 0;
        if (valid_address(line) && strlen(line) < size) { copy_text(address, size, line); return 1; }
        printf(COLOR_RED "Please enter a full address of 10-139 characters (house, road, area, city)." COLOR_RESET "\n");
    }
}

/* Asks for a password and its confirmation until they are valid and match. */
static int ask_new_password(char *password, size_t size) {
    char confirmation[PASSWORD_MAX + 2];
    size_t length;
    for (;;) {
        if (!read_secret_line("Password (10-128 characters, Enter to cancel): ", password, size)) {
            printf(COLOR_RED "Please use at most %d characters." COLOR_RESET "\n", PASSWORD_MAX);
            continue;
        }
        if (password[0] == '\0') return 0;
        length = strlen(password);
        if (length < PASSWORD_MIN || length > PASSWORD_MAX) {
            printf(COLOR_RED "The password must be %d-%d characters long." COLOR_RESET "\n", PASSWORD_MIN, PASSWORD_MAX);
            clear_secret(password, size);
            continue;
        }
        read_secret_line("Confirm password: ", confirmation, sizeof(confirmation));
        if (strcmp(password, confirmation) == 0) {
            clear_secret(confirmation, sizeof(confirmation));
            return 1;
        }
        printf(COLOR_RED "The passwords do not match. Please enter them again." COLOR_RESET "\n");
        clear_secret(password, size);
        clear_secret(confirmation, sizeof(confirmation));
    }
}

static void register_customer(void) {
    Customer account;
    char password[PASSWORD_MAX + 2];
    int count;

    print_section("Customer Registration");
    if (g_customer_logged_in) {
        print_not_found("ALREADY SIGNED IN", "Log out (option 5) before creating another customer account.", NULL);
        pause_for_menu();
        return;
    }
    count = load_customer_accounts(g_customers);
    if (count < 0) {
        print_not_found("REGISTRATION UNAVAILABLE", "The account file is damaged or incompatible.",
                        "Please contact the shop before changing account files.");
        pause_for_menu();
        return;
    }
    if (count >= MAX_CUSTOMERS) {
        print_not_found("REGISTRATION UNAVAILABLE", "The customer account limit has been reached.", NULL);
        pause_for_menu();
        return;
    }
    printf("Create an account to place orders. Press Enter on an empty prompt to cancel.\n\n");
    memset(&account, 0, sizeof(account));

    printf(COLOR_BOLD "Step 1 of 5 - Full name" COLOR_RESET "\n");
    if (!ask_name(account.name, sizeof(account.name))) { printf("Registration cancelled.\n"); return; }

    printf(COLOR_BOLD "Step 2 of 5 - Mobile number" COLOR_RESET "\n");
    for (;;) {
        if (!ask_phone(account.phone, sizeof(account.phone))) { printf("Registration cancelled.\n"); return; }
        if (find_customer_by_phone(g_customers, count, account.phone) < 0) break;
        printf(COLOR_RED "The mobile number %s is already registered. Please log in (option 5)\n"
               "or use a different mobile number." COLOR_RESET "\n", account.phone);
    }

    printf(COLOR_BOLD "Step 3 of 5 - Email address" COLOR_RESET "\n");
    if (!ask_email(account.email, sizeof(account.email), g_customers, count)) { printf("Registration cancelled.\n"); return; }

    printf(COLOR_BOLD "Step 4 of 5 - Password and confirm password" COLOR_RESET "\n");
    if (!ask_new_password(password, sizeof(password))) { printf("Registration cancelled.\n"); return; }

    printf(COLOR_BOLD "Step 5 of 5 - Delivery address" COLOR_RESET "\n");
    if (!ask_address("Delivery address (Enter to cancel): ", account.address, sizeof(account.address))) {
        clear_secret(password, sizeof(password));
        printf("Registration cancelled.\n");
        return;
    }

    account.registeredAt = time(NULL);
    if (!generate_password_salt(account.passwordSalt) ||
        !create_password_hash(password, account.passwordSalt, account.passwordHash)) {
        clear_secret(password, sizeof(password));
        print_not_found("REGISTRATION FAILED", "The password could not be secured. Please try again.", NULL);
        pause_for_menu();
        return;
    }
    clear_secret(password, sizeof(password));
    g_customers[count] = account;
    if (save_customers(g_customers, count + 1)) {
        print_notice(COLOR_GREEN, "ACCOUNT CREATED SUCCESSFULLY", account.name,
                     "You can now log in with your mobile number (option 5) to place orders.");
    } else {
        print_not_found("REGISTRATION FAILED", "The account could not be saved to the file.", "Please try again.");
    }
    clear_secret((char *)&account, sizeof(account));
    pause_for_menu();
}

static void show_account_and_logout(void) {
    char date[32];
    print_section("Customer Account");
    printf("\n");
    card_rule();
    card_title("SIGNED IN", COLOR_GREEN);
    card_rule();
    card_field("Name", g_logged_in_customer.name, COLOR_BOLD);
    card_field("Mobile", g_logged_in_customer.phone, "");
    card_field("Email", g_logged_in_customer.email[0] ? g_logged_in_customer.email : "Not provided", "");
    card_field("Address", g_logged_in_customer.address[0] ? g_logged_in_customer.address : "Not provided", "");
    if (g_logged_in_customer.registeredAt > 0) {
        format_date(g_logged_in_customer.registeredAt, date, sizeof(date), 0);
        card_field("Member since", date, "");
    }
    card_rule();
    if (read_int("  1. Log out   0. Back to home menu: ", 0, 1) == 1) {
        printf("Goodbye, %s. You have been logged out.\n", g_logged_in_customer.name);
        clear_secret((char *)&g_logged_in_customer, sizeof(g_logged_in_customer));
        g_customer_logged_in = 0;
    }
}

static void customer_login(void) {
    char phone[24], password[PASSWORD_MAX + 2], welcome[96];
    unsigned char candidate[PASSWORD_HASH_BYTES];
    int count, index, attempt;

    if (g_customer_logged_in) {
        show_account_and_logout();
        return;
    }
    print_section("Customer Login");
    count = load_customer_accounts(g_customers);
    if (count < 0) {
        print_not_found("LOGIN UNAVAILABLE", "The account file is damaged or incompatible.",
                        "Contact support before changing account files.");
        pause_for_menu();
        return;
    }
    if (count == 0) {
        print_not_found("NO CUSTOMER ACCOUNTS", "Register a customer account (option 4) before logging in.", NULL);
        pause_for_menu();
        return;
    }
    printf("Log in with your registered mobile number and password. Press Enter to cancel.\n");
    for (attempt = 1; attempt <= 3; attempt++) {
        if (!ask_phone(phone, sizeof(phone))) { printf("Login cancelled.\n"); return; }
        read_secret_line("Password: ", password, sizeof(password));
        if (password[0] == '\0') { printf("Login cancelled.\n"); return; }
        index = find_customer_by_phone(g_customers, count, phone);
        memset(candidate, 0, sizeof(candidate));
        if (index >= 0 && create_password_hash(password, g_customers[index].passwordSalt, candidate) &&
            constant_time_equal(candidate, g_customers[index].passwordHash, sizeof(candidate))) {
            g_logged_in_customer = g_customers[index];
            g_customer_logged_in = 1;
            clear_secret(password, sizeof(password));
            clear_secret((char *)candidate, sizeof(candidate));
            snprintf(welcome, sizeof(welcome), "Welcome, %s!", g_logged_in_customer.name);
            print_notice(COLOR_GREEN, "LOGIN SUCCESSFUL", welcome, "You can now place orders and view your order history.");
            pause_for_menu();
            return;
        }
        clear_secret(password, sizeof(password));
        clear_secret((char *)candidate, sizeof(candidate));
        printf(COLOR_RED "The mobile number or password is incorrect. (Attempt %d of 3)" COLOR_RESET "\n", attempt);
    }
    print_not_found("LOGIN FAILED", "Too many incorrect attempts.", "Please try again later or contact " SHOP_PHONE ".");
    pause_for_menu();
}

/* =====================================================================
 *  Orders and warranty records
 * ===================================================================== */

static int load_orders(Order orders[]) {
    int count = read_data_file(ORDER_FILE, ORDER_MAGIC, orders, sizeof(Order), MAX_ORDERS), i;
    for (i = 0; i < count; i++) {
        orders[i].customerName[sizeof(orders[i].customerName) - 1] = '\0';
        orders[i].customerPhone[sizeof(orders[i].customerPhone) - 1] = '\0';
        orders[i].productName[sizeof(orders[i].productName) - 1] = '\0';
        orders[i].storage[sizeof(orders[i].storage) - 1] = '\0';
        orders[i].color[sizeof(orders[i].color) - 1] = '\0';
        orders[i].address[sizeof(orders[i].address) - 1] = '\0';
        orders[i].warrantyId[sizeof(orders[i].warrantyId) - 1] = '\0';
    }
    return count;
}

static int load_warranties(Warranty warranties[]) {
    int count = read_data_file(WARRANTY_FILE, WARRANTY_MAGIC, warranties, sizeof(Warranty), MAX_WARRANTIES), i;
    for (i = 0; i < count; i++) {
        warranties[i].id[sizeof(warranties[i].id) - 1] = '\0';
        warranties[i].imei[sizeof(warranties[i].imei) - 1] = '\0';
        warranties[i].customerPhone[sizeof(warranties[i].customerPhone) - 1] = '\0';
        warranties[i].productName[sizeof(warranties[i].productName) - 1] = '\0';
    }
    return count;
}

static int save_orders(const Order orders[], int count) {
    return write_data_file(ORDER_FILE, ORDER_MAGIC, orders, sizeof(Order), count);
}

static int save_warranties(const Warranty warranties[], int count) {
    return write_data_file(WARRANTY_FILE, WARRANTY_MAGIC, warranties, sizeof(Warranty), count);
}

/* Called once at start-up: old-format order/warranty files are backed up. */
static void check_data_files(void) {
    if (load_orders(g_orders) < 0) backup_incompatible_file(ORDER_FILE);
    if (load_warranties(g_warranties) < 0) backup_incompatible_file(WARRANTY_FILE);
}

static int luhn_valid(const char *digits) {
    int sum = 0, doubleIt = 0, i;
    for (i = (int)strlen(digits) - 1; i >= 0; i--) {
        int d = digits[i] - '0';
        if (doubleIt) {
            d *= 2;
            if (d > 9) d -= 9;
        }
        sum += d;
        doubleIt = !doubleIt;
    }
    return sum % 10 == 0;
}

/* Creates a 15-digit test IMEI for each phone in an order: "00" (the
 * reporting body code reserved for test IMEIs), year, order number, phone
 * number in the order, and a Luhn check digit. Real IMEIs would be read
 * from the phone boxes in the shop. */
static void generate_demo_imei(int orderId, int unit, char *out, size_t size) {
    char digits[48];
    time_t now = time(NULL);
    struct tm *info = localtime(&now);
    int year = info != NULL ? info->tm_year % 100 : 26, sum = 0, i, d;
    snprintf(digits, sizeof(digits), "00%02d%06d%04d", year, orderId % 1000000, unit % 10000);
    for (i = 13; i >= 0; i--) {
        d = digits[i] - '0';
        if ((13 - i) % 2 == 0) {
            d *= 2;
            if (d > 9) d -= 9;
        }
        sum += d;
    }
    digits[14] = (char)('0' + (10 - sum % 10) % 10);
    digits[15] = '\0';
    copy_text(out, size, digits);
}

static int imei_in_use(const Warranty warranties[], int count, const char *imei) {
    int i;
    for (i = 0; i < count; i++) if (strcmp(warranties[i].imei, imei) == 0) return 1;
    return 0;
}

static time_t one_year_later(time_t start) {
    struct tm info, *local = localtime(&start);
    if (local == NULL) return start + 365L * 24L * 60L * 60L;
    info = *local;
    info.tm_year += 1;
    info.tm_isdst = -1;
    return mktime(&info);
}

static void print_order_receipt(const Order *order, const Warranty warranties[], int warrantyCount) {
    char title[64], buffer[200], money[48], date[32], label[24];
    int i, listed = 0;
    time_t expiresAt = 0;

    printf("\n");
    card_rule();
    snprintf(title, sizeof(title), "ORDER RECEIPT  -  ORD-%06d", order->id);
    card_title(title, COLOR_CYAN);
    card_text(SHOP_NAME " | " SHOP_ADDRESS);
    card_text("Contact: " SHOP_PHONE);
    card_rule();
    snprintf(buffer, sizeof(buffer), "ORD-%06d", order->id);
    card_field("Order ID", buffer, COLOR_BOLD);
    format_date(order->placedAt, date, sizeof(date), 1);
    card_field("Order date", date, "");
    card_field("Customer name", order->customerName[0] ? order->customerName : "-", "");
    card_field("Mobile", order->customerPhone, "");
    card_rule();
    snprintf(buffer, sizeof(buffer), "%s (Product ID %d)", order->productName, order->productId);
    card_field("Product", buffer, COLOR_BOLD);
    card_field("Storage", order->storage, "");
    card_field("Color", order->color, "");
    snprintf(buffer, sizeof(buffer), "%d", order->quantity);
    card_field("Quantity", buffer, "");
    format_tk(order->unitPrice, money, sizeof(money));
    card_field("Unit price", money, "");
    format_tk(order->unitPrice * order->quantity, money, sizeof(money));
    card_field("Subtotal", money, "");
    if (order->deliverySelected) {
        card_field("Delivery", "Home delivery", "");
        card_field("Address", order->address, "");
        format_tk(order->deliveryFee, money, sizeof(money));
        card_field("Delivery fee", money, "");
    } else {
        card_field("Delivery", "Shop pickup - " SHOP_ADDRESS, "");
        card_field("Delivery fee", "Free", "");
    }
    format_tk(order->total, money, sizeof(money));
    card_field("TOTAL", money, COLOR_GREEN COLOR_BOLD);
    card_rule();

    card_title("WARRANTY", COLOR_CYAN);
    card_rule();
    card_field("Period", "1 year from the order date", "");
    for (i = 0; i < warrantyCount; i++) {
        if (warranties[i].orderId != order->id) continue;
        listed++;
        expiresAt = warranties[i].expiresAt;
        snprintf(label, sizeof(label), "Phone %d", listed);
        snprintf(buffer, sizeof(buffer), "%.23s, IMEI %.19s", warranties[i].id, warranties[i].imei);
        card_field(label, buffer, "");
    }
    if (listed == 0) card_field("Warranty ID", order->warrantyId, "");
    if (expiresAt > 0) {
        format_date(expiresAt, date, sizeof(date), 0);
        card_field("Valid until", date, COLOR_BOLD);
    }
    card_rule();
    card_title("WARRANTY CARD INFORMATION", COLOR_CYAN);
    card_rule();
    card_item("- ", "A physical warranty card is provided with every phone. It shows the product details, "
                    "IMEI/serial number, purchase date and warranty validity.");
    if (order->deliverySelected)
        card_item("- ", "Home delivery: receive the warranty card from the delivery person when you receive the product.");
    else
        card_item("- ", "Shop pickup: collect the warranty card from the shop when you collect your phone.");
    card_item("- ", "Keep this receipt and the warranty card. Both are needed for warranty support.");
    card_item("- ", "Returns: within 7 days of purchase or delivery. Physically damaged products are not eligible.");
    card_item("- ", "IMEI numbers in this demo are system-generated test values.");
    card_rule();
}

/* Shows a numbered color list and returns the chosen color name. */
static int choose_color(const Product *p, char *out, size_t size) {
    char colors[16][32];
    const char *cursor = p->colors;
    int count = 0, choice, i;
    while (*cursor != '\0' && count < 16) {
        size_t n = 0;
        while (*cursor == ' ' || *cursor == ',') cursor++;
        while (cursor[n] != '\0' && cursor[n] != ',') n++;
        if (n == 0) break;
        if (n >= sizeof(colors[0])) n = sizeof(colors[0]) - 1;
        memcpy(colors[count], cursor, n);
        colors[count][n] = '\0';
        trim(colors[count]);
        count++;
        cursor += n;
        while (*cursor != '\0' && *cursor != ',') cursor++;
    }
    if (count == 0) { copy_text(out, size, "Standard"); return 1; }
    printf("Available colors:\n");
    for (i = 0; i < count; i++) printf("  %d. %s\n", i + 1, colors[i]);
    choice = read_int("Choose a color (0 to cancel): ", 0, count);
    if (choice == 0) return 0;
    copy_text(out, size, colors[choice - 1]);
    return 1;
}

static void place_order(Product products[], int productCount) {
    Order order;
    Warranty newWarranties[MAX_QUANTITY];
    char money[48], line[200], storage[16], stock[24];
    int index, quantity, maxQuantity, delivery, orderCount, warrantyCount, maxId = 0, i;
    Product *p;

    print_section("Place an Order");
    /* Step 1: customer login */
    if (!g_customer_logged_in) {
        print_not_found("LOGIN REQUIRED", "Please log in before placing an order.",
                        "Choose option 4 to register or option 5 to log in.");
        pause_for_menu();
        return;
    }
    orderCount = load_orders(g_orders);
    warrantyCount = load_warranties(g_warranties);
    if (orderCount < 0 || warrantyCount < 0) {
        print_not_found("ORDERS UNAVAILABLE", "The order or warranty file is damaged.", "Please contact the shop.");
        pause_for_menu();
        return;
    }
    if (orderCount >= MAX_ORDERS || warrantyCount > MAX_WARRANTIES - MAX_QUANTITY) {
        print_not_found("RECORD LIMIT REACHED", "This demo has reached its order or warranty record limit.", NULL);
        pause_for_menu();
        return;
    }
    printf("Ordering as: " COLOR_BOLD "%s" COLOR_RESET " (%s)\n", g_logged_in_customer.name, g_logged_in_customer.phone);

    /* Step 2: select the iPhone model (Step 4: stock is checked here) */
    list_products_compact(products, productCount, NULL);
    for (;;) {
        index = ask_product_index(products, productCount, "Choose a Product ID (0 to cancel): ");
        if (index < 0) { printf("Order cancelled.\n"); return; }
        if (products[index].stock > 0) break;
        printf(COLOR_RED "Sorry, %s is currently out of stock. Please choose another iPhone." COLOR_RESET "\n",
               products[index].model);
    }
    p = &products[index];
    base_storage(p, storage, sizeof(storage));
    format_tk(p->price, money, sizeof(money));
    format_stock(p->stock, stock, sizeof(stock));
    printf("\nSelected: " COLOR_CYAN COLOR_BOLD "%s" COLOR_RESET " (%s) - " COLOR_GREEN "%s" COLOR_RESET " - %s\n",
           p->model, storage, money, stock);

    memset(&order, 0, sizeof(order));
    memset(newWarranties, 0, sizeof(newWarranties));
    if (!choose_color(p, order.color, sizeof(order.color))) { printf("Order cancelled.\n"); return; }

    /* Step 3: quantity, limited by the stock available */
    maxQuantity = p->stock < MAX_QUANTITY ? p->stock : MAX_QUANTITY;
    snprintf(line, sizeof(line), "Quantity (1-%d, 0 to cancel): ", maxQuantity);
    quantity = read_int(line, 0, maxQuantity);
    if (quantity == 0) { printf("Order cancelled.\n"); return; }

    /* Step 5 and 6: delivery or shop pickup, address if needed */
    printf("Delivery options:\n  1. Home delivery (Tk 100)\n  2. Shop pickup at %s (free)\n", SHOP_ADDRESS);
    delivery = read_int("Choose delivery option (1-2, 0 to cancel): ", 0, 2);
    if (delivery == 0) { printf("Order cancelled.\n"); return; }
    order.deliverySelected = delivery == 1;
    if (order.deliverySelected) {
        int useSaved = 0;
        if (g_logged_in_customer.address[0] != '\0') {
            printf("Saved address: %s\n", g_logged_in_customer.address);
            useSaved = read_int("  1. Use saved address   2. Enter a different address: ", 1, 2) == 1;
        }
        if (useSaved) copy_text(order.address, sizeof(order.address), g_logged_in_customer.address);
        else if (!ask_address("Delivery address (Enter to cancel): ", order.address, sizeof(order.address))) {
            printf("Order cancelled.\n");
            return;
        }
    }

    /* Step 7: calculate the total */
    order.productId = p->id;
    copy_text(order.productName, sizeof(order.productName), p->model);
    copy_text(order.storage, sizeof(order.storage), storage);
    order.quantity = quantity;
    order.unitPrice = p->price;
    order.deliveryFee = order.deliverySelected ? DELIVERY_FEE : 0.0;
    order.total = order.unitPrice * quantity + order.deliveryFee;

    printf("\n");
    card_rule();
    card_title("ORDER SUMMARY - PLEASE CHECK", COLOR_YELLOW);
    card_rule();
    snprintf(line, sizeof(line), "%s, %s, %s", p->model, storage, order.color);
    card_field("Product", line, COLOR_BOLD);
    snprintf(line, sizeof(line), "%d x %s", quantity, money);
    card_field("Quantity", line, "");
    format_tk(order.unitPrice * quantity, money, sizeof(money));
    card_field("Subtotal", money, "");
    if (order.deliverySelected) {
        card_field("Delivery", "Home delivery (Tk 100)", "");
        card_field("Address", order.address, "");
    } else {
        card_field("Delivery", "Shop pickup (free)", "");
    }
    format_tk(order.total, money, sizeof(money));
    card_field("TOTAL", money, COLOR_GREEN COLOR_BOLD);
    card_field("Warranty", "1 year + physical warranty card for each phone", "");
    card_rule();

    /* Step 8: confirm */
    if (read_int("Confirm this order? 1 = yes, 0 = no: ", 0, 1) == 0) {
        printf("Order cancelled. Nothing was charged or saved.\n");
        return;
    }

    for (i = 0; i < orderCount; i++) if (g_orders[i].id > maxId) maxId = g_orders[i].id;
    order.id = maxId + 1;
    copy_text(order.customerName, sizeof(order.customerName), g_logged_in_customer.name);
    copy_text(order.customerPhone, sizeof(order.customerPhone), g_logged_in_customer.phone);
    order.placedAt = time(NULL);
    snprintf(order.warrantyId, sizeof(order.warrantyId), quantity == 1 ? "WAR-%06d" : "WAR-%06d-1", order.id);

    /* One warranty record and IMEI for every phone in the order (Step 10). */
    for (i = 0; i < quantity; i++) {
        Warranty *w = &newWarranties[i];
        int attempt = 0;
        if (quantity == 1) snprintf(w->id, sizeof(w->id), "WAR-%06d", order.id);
        else snprintf(w->id, sizeof(w->id), "WAR-%06d-%d", order.id, i + 1);
        w->orderId = order.id;
        w->unitNumber = i + 1;
        do {
            generate_demo_imei(order.id, i + 1 + attempt * 100, w->imei, sizeof(w->imei));
            attempt++;
        } while (imei_in_use(g_warranties, warrantyCount, w->imei) && attempt < 50);
        copy_text(w->customerPhone, sizeof(w->customerPhone), order.customerPhone);
        w->productId = p->id;
        copy_text(w->productName, sizeof(w->productName), p->model);
        w->purchasedAt = order.placedAt;
        w->expiresAt = one_year_later(order.placedAt);
    }

    /* Save stock, warranties and the order. If a later step fails, the
     * earlier files are restored so the records always stay consistent. */
    p->stock -= quantity;
    if (!save_products(products, productCount)) {
        p->stock += quantity;
        print_not_found("ORDER NOT PLACED", "The stock file could not be updated. Nothing was saved.", NULL);
        pause_for_menu();
        return;
    }
    for (i = 0; i < quantity; i++) g_warranties[warrantyCount + i] = newWarranties[i];
    if (!save_warranties(g_warranties, warrantyCount + quantity)) {
        p->stock += quantity;
        save_products(products, productCount);
        print_not_found("ORDER NOT PLACED", "The warranty records could not be saved. Nothing was charged.", NULL);
        pause_for_menu();
        return;
    }
    g_orders[orderCount] = order;
    if (!save_orders(g_orders, orderCount + 1)) {
        save_warranties(g_warranties, warrantyCount);
        p->stock += quantity;
        save_products(products, productCount);
        print_not_found("ORDER NOT PLACED", "The order could not be saved. Your stock and warranty records were restored.", NULL);
        pause_for_menu();
        return;
    }

    /* Step 9 and 10: receipt with warranty information */
    snprintf(line, sizeof(line), "Order ORD-%06d is confirmed. A 1-year warranty is registered for each phone.", order.id);
    print_notice(COLOR_GREEN, "ORDER PLACED SUCCESSFULLY", line,
                 order.deliverySelected ? "Your warranty card will be handed over by the delivery person."
                                        : "Please collect your phone and warranty card from the shop.");
    print_order_receipt(&order, g_warranties, warrantyCount + quantity);
    pause_for_menu();
}

/* Reads "5", "ORD-000005" or "ord5" and returns 5 (0 if no number). */
static int parse_order_number(const char *text) {
    long value = 0;
    while (*text != '\0' && !isdigit((unsigned char)*text)) text++;
    while (isdigit((unsigned char)*text) && value < 100000000L) value = value * 10 + (*text++ - '0');
    return (int)value;
}

static void show_all_order_history(void) {
    int orderCount, warrantyCount, i, found = 0, phones = 0, number, index;
    double spent = 0.0;
    char date[32], money[48], line[64];
    const char *rule = "+------------+------------+--------------------+-----+--------------+----------+\n";

    print_section("All Order History");
    if (!g_customer_logged_in) {
        print_not_found("LOGIN REQUIRED", "Please log in to view your order history.",
                        "Choose option 5 to log in, or option 4 to create an account.");
        pause_for_menu();
        return;
    }
    orderCount = load_orders(g_orders);
    warrantyCount = load_warranties(g_warranties);
    if (orderCount < 0 || warrantyCount < 0) {
        print_not_found("HISTORY UNAVAILABLE", "The order or warranty file is damaged.", "Please contact the shop.");
        pause_for_menu();
        return;
    }
    printf("Customer: %s (%s)\n", g_logged_in_customer.name, g_logged_in_customer.phone);
    for (i = 0; i < orderCount; i++) {
        if (strcmp(g_orders[i].customerPhone, g_logged_in_customer.phone) != 0) continue;
        if (found == 0) {
            printf("%s", rule);
            printf("| " COLOR_BOLD "%-10s" COLOR_RESET " | " COLOR_BOLD "%-10s" COLOR_RESET " | " COLOR_BOLD "%-18s"
                   COLOR_RESET " | " COLOR_BOLD "%3s" COLOR_RESET " | " COLOR_BOLD "%12s" COLOR_RESET " | "
                   COLOR_BOLD "%-8s" COLOR_RESET " |\n", "Order ID", "Date", "Product", "Qty", "Total", "Method");
            printf("%s", rule);
        }
        found++;
        phones += g_orders[i].quantity;
        spent += g_orders[i].total;
        format_date(g_orders[i].placedAt, date, sizeof(date), 0);
        format_tk(g_orders[i].total, money, sizeof(money));
        printf("| " COLOR_CYAN "ORD-%06d" COLOR_RESET " | %-10s | %-18.18s | %3d | " COLOR_GREEN "%12s" COLOR_RESET " | %-8s |\n",
               g_orders[i].id, date, g_orders[i].productName, g_orders[i].quantity, money,
               g_orders[i].deliverySelected ? "Delivery" : "Pickup");
    }
    if (found == 0) {
        print_notice(COLOR_CYAN, "NO PRODUCTS PURCHASED", "You have not placed any orders with this account yet.",
                     "Choose option 6 to place your first order.");
        pause_for_menu();
        return;
    }
    printf("%s", rule);
    format_tk(spent, money, sizeof(money));
    printf("Orders: %d | Phones purchased: %d | Total spent: %s\n", found, phones, money);

    for (;;) {
        if (!read_line("\nEnter an Order ID to view its receipt (e.g. ORD-000001 or 1, 0 = back): ", line, sizeof(line))) continue;
        if (strcmp(line, "0") == 0 || line[0] == '\0') return;
        number = parse_order_number(line);
        index = -1;
        for (i = 0; i < orderCount; i++) {
            if (g_orders[i].id == number && strcmp(g_orders[i].customerPhone, g_logged_in_customer.phone) == 0) {
                index = i;
                break;
            }
        }
        if (index < 0) {
            printf(COLOR_RED "No order with that ID was found in your history." COLOR_RESET "\n");
            continue;
        }
        print_order_receipt(&g_orders[index], g_warranties, warrantyCount);
    }
}

/* Keeps only letters and digits in upper case: "war-000001-2" -> "WAR0000012". */
static void compact_upper(const char *in, char *out, size_t size) {
    size_t n = 0;
    for (; *in != '\0' && n + 1 < size; in++) {
        if (isalnum((unsigned char)*in)) out[n++] = (char)toupper((unsigned char)*in);
    }
    out[n] = '\0';
}

static void check_warranty_status(void) {
    char line[64], query[64], key[64], date[32], buffer[96];
    int count, i, found = -1;
    long daysLeft;
    time_t now = time(NULL);

    count = load_warranties(g_warranties);
    if (count < 0) {
        print_not_found("WARRANTY CHECK UNAVAILABLE", "The warranty file is damaged.", "Please contact the shop.");
        return;
    }
    if (!read_line("Enter the IMEI or Warranty ID (e.g. WAR-000001, Enter to cancel): ", line, sizeof(line)) ||
        line[0] == '\0') return;
    compact_upper(line, query, sizeof(query));
    for (i = 0; i < count && found < 0; i++) {
        compact_upper(g_warranties[i].id, key, sizeof(key));
        if (strcmp(key, query) == 0 || strcmp(g_warranties[i].imei, query) == 0) found = i;
    }
    if (found < 0) {
        if (is_all_digits(query) && strlen(query) == 15 && !luhn_valid(query))
            print_not_found("INVALID IMEI", "This IMEI number is not valid (check digit error).", "Please check the number on the warranty card.");
        else
            print_not_found("WARRANTY NOT FOUND", "No warranty record matches that IMEI or Warranty ID.",
                            "Check the number on your warranty card or receipt.");
        return;
    }
    printf("\n");
    card_rule();
    card_title("WARRANTY STATUS", COLOR_CYAN);
    card_rule();
    card_field("Warranty ID", g_warranties[found].id, COLOR_BOLD);
    snprintf(buffer, sizeof(buffer), "%s (Product ID %d)", g_warranties[found].productName, g_warranties[found].productId);
    card_field("Product", buffer, "");
    card_field("IMEI", g_warranties[found].imei, "");
    snprintf(buffer, sizeof(buffer), "ORD-%06d", g_warranties[found].orderId);
    card_field("Order ID", buffer, "");
    format_date(g_warranties[found].purchasedAt, date, sizeof(date), 0);
    card_field("Purchased", date, "");
    format_date(g_warranties[found].expiresAt, date, sizeof(date), 0);
    card_field("Valid until", date, "");
    if (now <= g_warranties[found].expiresAt) {
        daysLeft = (long)((g_warranties[found].expiresAt - now + 86399) / 86400);
        snprintf(buffer, sizeof(buffer), "ACTIVE (%ld day%s left)", daysLeft, daysLeft == 1 ? "" : "s");
        card_field("Status", buffer, COLOR_GREEN COLOR_BOLD);
    } else {
        card_field("Status", "EXPIRED", COLOR_RED COLOR_BOLD);
    }
    card_rule();
    card_text("For a warranty claim, bring the phone, the original purchase receipt and the warranty card to the shop.");
    card_rule();
}

static void show_warranty_menu(void) {
    int choice;
    print_section("Warranty Information");
    printf("\n");
    print_warranty_policy_card();
    for (;;) {
        printf("\n  1. Check warranty status (IMEI or Warranty ID)\n  0. Back to home menu\n");
        choice = read_int("Choose an option: ", 0, 1);
        if (choice == 0) return;
        check_warranty_status();
    }
}

/* =====================================================================
 *  MIKEY - rule-based customer care chatbot (English only)
 *  Mikey normalizes each question and looks for keywords. It is not an
 *  AI: every answer comes from the fixed rules and shop data below.
 * ===================================================================== */

#define MIKEY_UNKNOWN "I'm sorry, I couldn't understand your question. Please try asking in a different way or contact our customer support team."

static int g_bot_started = 0;

static void bot_begin(void) {
    g_bot_started = 0;
}

/* Prints one paragraph of Mikey's answer, wrapped. The first line starts
 * with "Mikey:"; `hang` extra spaces indent wrapped lines of list items. */
static void bot_print(const char *text, int hang) {
    const char *cursor = text;
    char chunk[200];
    int first = 1, width = BOT_TEXT_W;
    while (wrap_take(&cursor, width, chunk, sizeof(chunk))) {
        if (!g_bot_started) {
            printf(COLOR_MAGENTA BOT_NAME ":" COLOR_RESET " %s\n", chunk);
            g_bot_started = 1;
        } else {
            printf("       %*s%s\n", first ? 0 : hang, "", chunk);
        }
        if (first) { first = 0; width = BOT_TEXT_W - hang; }
    }
}

static void bot_say(const char *text) {
    bot_print(text, 0);
}

static void bot_sayf(const char *format, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    bot_print(buffer, 0);
}

/* A list item such as "- iPhone 17: Tk 99,600" (wrapped lines are indented). */
static void bot_itemf(const char *format, ...) {
    char buffer[512];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    bot_print(buffer, 2);
}

/* ---- Keyword lists (NULL-terminated; '*' = any word starting with) ---- */

static const char *const KW_EXIT[] = {"back", "menu", "main menu", "home menu", "exit", "quit", "bye", "goodbye",
                                      "good bye", "bye bye", "see you", "0", NULL};
static const char *const KW_GREETING[] = {"hi", "hello", "hey", "hii", "hiii", "helo", "hlw", "greetings", "yo",
                                          "good morning", "good afternoon", "good evening", "good day", NULL};
static const char *const KW_THANKS[] = {"thank*", "thx", "thnx", "tnx", "ty", NULL};
static const char *const KW_ACK[] = {"ok", "okay", "okey", "fine", "great", "nice", "cool", "good", "alright",
                                     "got it", "understood", "sure", "perfect", NULL};
static const char *const KW_IDENTITY[] = {"who are you", "your name", "are you a bot", "are you human",
                                          "are you real", "are you ai", "are you a robot", "what are you", NULL};
static const char *const KW_HELP[] = {"what can you do", "what can i ask", "topics", "how can you help",
                                      "what do you know", NULL};

static const char *const KW_PROBLEM[] = {"problem*", "issue*", "not", "doesnt", "isnt", "wont", "cant", "cannot",
    "unable", "fail*", "error*", "broken", "dead", "drain*", "slow*", "lag*", "hang*", "freez*", "frozen", "crash*",
    "stuck", "overheat*", "heating", "weak", "poor", "bad", "fix*", "trouble*", "stopped", "keeps", "flicker*",
    "blur*", "noise", "noisy", "distort*", "drop*", "disconnect*", "repair*", "faulty", "damaged", "crack*",
    "wrong", "low battery", "battery low", "low volume", "low sound", "low signal", "no signal", "no service",
    "no sound", "no internet", "black screen", "shuts down", "turns off", "dont work", "too hot", "gets hot",
    "getting hot", "very hot", NULL};
static const char *const KW_T_BATTERY[] = {"battery", "batteries", "battary", "drain*", "battery life", NULL};
static const char *const KW_T_CHARGING[] = {"charg*", "cable", "adapter", "port", NULL};
static const char *const KW_T_HEAT[] = {"overheat*", "hot", "heat*", "warm", "temperature", NULL};
static const char *const KW_T_WIFI[] = {"wifi", "wi fi", "internet", "router", "hotspot", "wlan", NULL};
static const char *const KW_T_NETWORK[] = {"network*", "signal*", "sim", "esim", "cellular", "mobile data", "data",
    "4g", "5g", "lte", "call", "calls", "calling", "operator", "carrier", "service", NULL};
static const char *const KW_T_DISPLAY[] = {"display", "screen*", "touch*", "flicker*", "brightness", "dim", "lines",
    NULL};
static const char *const KW_T_CAMERA[] = {"camera*", "photo*", "picture*", "lens", "blur*", "focus*", "selfie*", NULL};
static const char *const KW_T_SPEAKER[] = {"speaker*", "sound", "audio", "volume", "microphone", "mic", "hear",
    "ringtone", "earpiece", NULL};
static const char *const KW_T_SOFTWARE[] = {"software", "slow*", "lag*", "hang*", "freez*", "frozen", "crash*",
    "stuck", "restart*", "reboot*", "update*", "app", "apps", "application*", "not responding", "ios", NULL};

static const char *const KW_A_PRICE[] = {"price*", "cost*", "taka", "tk", "bdt", "expensive", "cheap*",
    "rate", NULL};
static const char *const KW_A_RAM[] = {"ram", "memory", NULL};
static const char *const KW_A_STORAGE[] = {"storage", "gb", "tb", "rom", "capacity", "space", "memory",
    "128gb", "256gb", "512gb", "1tb", "2tb", NULL};
static const char *const KW_A_CAMERA[] = {"camera*", "mp", "megapixel*", "selfie*", "photo*", "lens*", "zoom",
    "telephoto", NULL};
static const char *const KW_A_BATTERY[] = {"battery", "batteries", "battery life", "backup", "mah",
    "video playback", "last", NULL};
static const char *const KW_A_CHARGING[] = {"charg*", "magsafe", "wireless", "watt*", "adapter", "qi2", NULL};
static const char *const KW_A_STOCK[] = {"stock", "available", "availability", "in stock", NULL};
/* "how much" and "have"/"sell" only mean price or stock when no other
 * detail is asked: "how much RAM" is about RAM, not the price. */
static const char *const KW_A_PRICE_WEAK[] = {"how much", NULL};
static const char *const KW_A_STOCK_WEAK[] = {"have", "sell", "got", NULL};
static const char *const KW_A_COLORS[] = {"colour*", "color*", NULL};
static const char *const KW_A_DISPLAY[] = {"display*", "screen*", "inch*", "size", "hz", "refresh*", "oled",
    "resolution", NULL};
static const char *const KW_A_CHIP[] = {"chip*", "processor*", "cpu", "gpu", "performance", "bionic", NULL};
static const char *const KW_A_WEIGHT[] = {"weight", "weigh*", "heavy", "gram*", "lightweight", "how light", NULL};
static const char *const KW_A_OS[] = {"ios", "os", "operating system", NULL};
static const char *const KW_A_NETWORK[] = {"5g", "4g", "lte", "network*", "sim", "esim", "dual sim", NULL};
static const char *const KW_A_WARRANTY[] = {"warrant*", "guarantee*", NULL};
static const char *const KW_A_SPECS[] = {"spec*", "specification*", "detail*", "feature*", "info*", "about",
    "full", NULL};

static const char *const KW_DELIVERY_WORDS[] = {"deliver*", "shipping", "ship", "courier", "pickup", "pick up", NULL};

/* ---- Answers about the shop ---- */

static void mikey_hours(void) {
    bot_sayf("We are open from %s, every day except %s (our weekly holiday).", SHOP_HOURS, SHOP_HOLIDAY);
}

static void mikey_owners(void) {
    int i;
    bot_say(SHOP_NAME " is owned and run by three team members:");
    for (i = 0; i < OWNER_COUNT; i++) bot_itemf("- %s: %s", OWNERS[i].name, OWNERS[i].phone);
    bot_say("There is no separate manager position; the three owners run the shop together.");
}

static void mikey_contact(void) {
    int i;
    bot_sayf("You can call " SHOP_NAME " at %s.", SHOP_PHONE);
    bot_say("You can also contact the owners:");
    for (i = 0; i < OWNER_COUNT; i++) bot_itemf("- %s: %s", OWNERS[i].name, OWNERS[i].phone);
    bot_sayf("Shop address: %s. Opening hours: %s (closed on %s).", SHOP_ADDRESS, SHOP_HOURS, SHOP_HOLIDAY);
}

static void mikey_warranty_answer(const char *t) {
    if (has_word(t, "card")) {
        bot_say("Every phone comes with a physical warranty card. It shows the product details, the IMEI/serial "
                "number, the purchase date and the warranty validity.");
        bot_say("- Shop purchase or shop pickup: collect the warranty card from the shop.");
        bot_say("- Home delivery: receive the warranty card from the delivery person when you receive the product.");
    } else if (has_any(t, (const char *const[]){"claim*", "process", "how to", "how do", "how can", "procedure",
                                                "repair*", "service", NULL})) {
        bot_say("To claim warranty: bring your phone, the original purchase receipt and the warranty card to "
                SHOP_NAME " (" SHOP_ADDRESS "). Your claim will be handled according to our one-year warranty policy.");
        bot_sayf("You can check a warranty's status with home menu option 13, or call us at %s.", SHOP_PHONE);
    } else {
        bot_say("Every iPhone purchased from " SHOP_NAME " comes with a one-year warranty from the purchase date, "
                "plus a physical warranty card showing the product details, IMEI/serial number, purchase date and "
                "warranty validity.");
        bot_say("For warranty support, please bring the original purchase receipt and the warranty card. "
                "Home menu option 13 shows the full policy and lets you check warranty status.");
    }
}

static void mikey_return_answer(const char *t) {
    if (has_any(t, (const char *const[]){"damage*", "broken", "crack*", "scratch*", "dent*", "physical*", NULL})) {
        bot_say("Physically damaged products are NOT eligible for return, and products with physical damage caused "
                "by customers will not be accepted for return.");
        bot_say("Warranty claims are handled according to our one-year warranty policy. Please bring the original "
                "purchase receipt and warranty card.");
        return;
    }
    bot_say("Our Return & Refund Policy (return period: 7 days):");
    bot_itemf("1. You may request a return within seven days of purchase or delivery.");
    bot_itemf("2. Physically damaged products are NOT eligible for return.");
    bot_itemf("3. Products with physical damage caused by customers will not be accepted for return.");
    bot_itemf("4. Warranty claims are handled according to the one-year warranty policy.");
    bot_itemf("5. Bring the original purchase receipt and warranty card when requesting warranty support.");
    bot_sayf("To request a return, call %s or visit the shop. Home menu option 12 shows the full policy.", SHOP_PHONE);
}

static void mikey_delivery_answer(const char *t) {
    if (has_any(t, (const char *const[]){"pickup", "pick up", "collect*", NULL}) && !has_word(t, "home")) {
        bot_sayf("Shop pickup is free. Collect your phone and its warranty card from %s during opening hours "
                 "(%s, closed on %s).", SHOP_ADDRESS, SHOP_HOURS, SHOP_HOLIDAY);
        return;
    }
    if (has_any(t, (const char *const[]){"how long", "when", "time", "days", "fast", "track*", NULL})) {
        bot_sayf("This system does not show delivery times. After you order, please call %s for delivery updates.",
                 SHOP_PHONE);
        return;
    }
    bot_say("We offer two options when you place an order:");
    bot_itemf("1. Home delivery: Tk 100 delivery charge. You receive the warranty card from the delivery person.");
    bot_itemf("2. Shop pickup: free. Collect your phone and warranty card from " SHOP_ADDRESS ".");
    bot_say("You choose the option at checkout (home menu option 6).");
}

static void mikey_open_now(void) {
    char status[80];
    shop_status_text(status, sizeof(status));
    bot_sayf("Right now the shop is %s, based on this computer's clock.", status);
    mikey_hours();
}

/* ---- Answers about products ---- */

static void mikey_product_attribute(const Product *p, int attribute) {
    char buffer[128], storageBase[16], usd[32];
    switch (attribute) {
        case 0: /* price */
            format_tk(p->price, buffer, sizeof(buffer));
            base_storage(p, storageBase, sizeof(storageBase));
            format_number(p->usdPrice, usd, sizeof(usd));
            bot_sayf("%s costs %s (TRINITY shop estimate for the %s model, based on Apple's US launch price of USD %s).",
                     p->model, buffer, storageBase, usd);
            break;
        case 1: /* RAM */
            if (p->ramGB > 0) bot_sayf("%s has %d GB RAM (reported figure; Apple does not publish RAM).", p->model, p->ramGB);
            else bot_sayf("Apple has not disclosed the RAM of %s.", p->model);
            break;
        case 2: /* storage */
            base_storage(p, storageBase, sizeof(storageBase));
            bot_sayf("%s storage options: %s. Our listed price is for the %s model.", p->model, p->storage, storageBase);
            break;
        case 3: /* camera */
            bot_sayf("%s cameras - Rear: %s. Front: %s.", p->model, p->rearCamera, p->frontCamera);
            break;
        case 4: /* battery */
            bot_sayf("%s battery: %s (Apple's figure). Charging: %s.", p->model, p->battery, p->charging);
            break;
        case 5: /* charging */
            bot_sayf("%s charging: %s.", p->model, p->charging);
            break;
        case 6: /* stock */
            if (p->stock > 0) bot_sayf("Yes! %s is in stock (%d available).", p->model, p->stock);
            else bot_sayf("Sorry, %s is currently out of stock. Please check another model or call %s.", p->model, SHOP_PHONE);
            break;
        case 7: /* colors */
            bot_sayf("%s colors: %s.", p->model, p->colors);
            break;
        case 8: /* display */
            bot_sayf("%s display: %s, %s.", p->model, p->displaySize, p->displayType);
            break;
        case 9: /* chip */
            bot_sayf("%s is powered by the Apple %s chip.", p->model, p->chip);
            break;
        case 10: /* weight */
            bot_sayf("%s weighs %d g.", p->model, p->weightGrams);
            break;
        case 11: /* OS */
            bot_sayf("%s runs Apple's iOS (%s). It receives iOS updates from Apple.", p->model, p->os);
            break;
        case 12: /* network */
            bot_sayf("%s network support: %s.", p->model, p->network);
            break;
        case 13: /* warranty */
            bot_sayf("%s comes with our one-year warranty and a physical warranty card.", p->model);
            break;
        default:
            break;
    }
}

static void mikey_product_summary(const Product *p) {
    char price[48], storageBase[16], ram[64], stock[24];
    format_tk(p->price, price, sizeof(price));
    base_storage(p, storageBase, sizeof(storageBase));
    format_ram(p, ram, sizeof(ram), 0);
    format_stock(p->stock, stock, sizeof(stock));
    bot_sayf("Here are the details of %s (Product ID %d):", p->model, p->id);
    bot_itemf("- Price: %s (shop estimate, %s model)", price, storageBase);
    bot_itemf("- RAM: %s | Storage: %s", ram, p->storage);
    bot_itemf("- Display: %s, %s", p->displaySize, p->displayType);
    bot_itemf("- Processor: %s", p->chip);
    bot_itemf("- Rear camera: %s | Front: %s", p->rearCamera, p->frontCamera);
    bot_itemf("- Battery: %s", p->battery);
    bot_itemf("- Charging: %s", p->charging);
    bot_itemf("- Colors: %s", p->colors);
    bot_itemf("- Stock: %s | Warranty: 1 year", stock);
}

static void mikey_quick_compare(const Product *a, const Product *b) {
    char pa[48], pb[48], ra[16], rb[16];
    format_tk(a->price, pa, sizeof(pa));
    format_tk(b->price, pb, sizeof(pb));
    format_ram(a, ra, sizeof(ra), 0);
    format_ram(b, rb, sizeof(rb), 0);
    bot_sayf("Quick comparison: %s vs %s", a->model, b->model);
    bot_itemf("- Price: %s vs %s", pa, pb);
    bot_itemf("- RAM: %s vs %s", ra, rb);
    bot_itemf("- Processor: %s vs %s", a->chip, b->chip);
    bot_itemf("- Display: %s vs %s", a->displaySize, b->displaySize);
    bot_itemf("- Rear camera: %s vs %s", a->rearCamera, b->rearCamera);
    bot_itemf("- Battery: %d vs %d hrs video playback", a->batteryHours, b->batteryHours);
    bot_itemf("- Weight: %d g vs %d g", a->weightGrams, b->weightGrams);
    bot_say("For the full side-by-side table, use home menu option 3 (Compare two iPhones).");
}

/* Finds up to two catalog models mentioned in the question, longest name
 * first ("16 pro max" before "16 pro"). Returns the number found, or -1 if
 * the question names an iPhone we do not sell (its name is put in
 * `unknown`). Bare numbers ("16") only count if "iphone" is also typed. */
static int find_mentioned_products(const Product products[], int count, const char *norm,
                                   int found[2], char *unknown, size_t unknownSize) {
    char work[256], key[40], next[32], display[32];
    int n = 0, positions[2] = {0, 0}, lengths[2] = {0, 0}, round, i;
    int hasIphone = has_word(norm, "iphone") || has_word(norm, "iphones");
    const char *p;

    unknown[0] = '\0';
    copy_text(work, sizeof(work), norm);
    for (round = 0; round < 2; round++) {
        int best = -1, bestPos = -1;
        size_t bestLength = 0;
        for (i = 0; i < count; i++) {
            int at;
            size_t length;
            product_key(&products[i], key, sizeof(key));
            length = strlen(key);
            if (length == 0 || length <= bestLength) continue;
            if (is_all_digits(key) && !hasIphone) continue;
            at = find_phrase(work, key);
            if (at >= 0) { best = i; bestPos = at; bestLength = length; }
        }
        if (best < 0) break;
        found[n] = best;
        positions[n] = bestPos;
        lengths[n] = (int)bestLength;
        n++;
        memset(work + bestPos, '#', bestLength);   /* do not match the same words again */
    }

    /* "iphone 15 pro" matches "15", but 15 Pro is a different model. */
    for (i = 0; i < n; i++) {
        const char *after = norm + positions[i] + lengths[i];
        if (*after == ' ') {
            copy_word(after + 1, next, sizeof(next));
            if (is_model_variant_word(next)) {
                char base[32];
                copy_text(base, sizeof(base), products[found[i]].model);
                model_word_display(next, display, sizeof(display));
                snprintf(unknown, unknownSize, "%s %s", base, display);
                return -1;
            }
        }
    }
    if (n == 2 && positions[1] < positions[0]) {
        int temp = found[0];
        found[0] = found[1];
        found[1] = temp;
    }
    if (n > 0) return n;

    /* No catalog model: look for "iphone <something>" such as "iphone 14". */
    for (p = norm; *p != '\0'; p++) {
        if ((p == norm || p[-1] == ' ') && strncmp(p, "iphone ", 7) == 0) {
            char word[32];
            copy_word(p + 7, word, sizeof(word));
            if (isdigit((unsigned char)word[0]) || strcmp(word, "se") == 0 || strcmp(word, "x") == 0 ||
                strcmp(word, "xr") == 0 || strcmp(word, "xs") == 0 || is_model_variant_word(word)) {
                const char *after = p + 7 + strlen(word);
                model_word_display(word, display, sizeof(display));
                snprintf(unknown, unknownSize, "iPhone %s", display);
                if (*after == ' ') {
                    copy_word(after + 1, next, sizeof(next));
                    if (is_model_variant_word(next)) {
                        size_t used = strlen(unknown);
                        model_word_display(next, display, sizeof(display));
                        snprintf(unknown + used, unknownSize - used, " %s", display);
                    }
                }
                return -1;
            }
        }
    }
    return 0;
}

/* Returns a bit for every product attribute mentioned in the question. */
static int detect_attributes(const char *t) {
    int bits = 0;
    if (has_any(t, KW_A_PRICE) && !has_any(t, KW_DELIVERY_WORDS)) bits |= 1 << 0;
    if (has_any(t, KW_A_RAM)) bits |= 1 << 1;
    if (has_any(t, KW_A_STORAGE)) bits |= 1 << 2;
    if (has_any(t, KW_A_CAMERA)) bits |= 1 << 3;
    if (has_any(t, KW_A_BATTERY)) bits |= 1 << 4;
    if (has_any(t, KW_A_CHARGING) && !(bits & (1 << 4))) bits |= 1 << 5;
    if (has_any(t, KW_A_STOCK)) bits |= 1 << 6;
    if (has_any(t, KW_A_COLORS)) bits |= 1 << 7;
    if (has_any(t, KW_A_DISPLAY)) bits |= 1 << 8;
    if (has_any(t, KW_A_CHIP)) bits |= 1 << 9;
    if (has_any(t, KW_A_WEIGHT)) bits |= 1 << 10;
    if (has_any(t, KW_A_OS)) bits |= 1 << 11;
    if (has_any(t, KW_A_NETWORK)) bits |= 1 << 12;
    if (has_any(t, KW_A_WARRANTY)) bits |= 1 << 13;
    if (bits == 0 && has_any(t, KW_A_PRICE_WEAK) && !has_any(t, KW_DELIVERY_WORDS)) bits |= 1 << 0;
    if (bits == 0 && has_any(t, KW_A_STOCK_WEAK)) bits |= 1 << 6;
    return bits;
}

/* Finds a budget such as "under 100k", "below Tk 90,000" or "budget 1.5 lakh".
 * Works on the original text so commas and decimal points are kept. */
static long extract_budget(const char *question) {
    static const char *const anchors[] = {"under", "below", "within", "budget", "around", "less than",
                                          "upto", "up to", "max", "maximum", "tk", "taka", "bdt", NULL};
    char lower[256];
    size_t i, n = strlen(question);
    int a;
    if (n >= sizeof(lower)) n = sizeof(lower) - 1;
    for (i = 0; i < n; i++) lower[i] = (char)tolower((unsigned char)question[i]);
    lower[n] = '\0';
    for (a = 0; anchors[a] != NULL; a++) {
        const char *p = strstr(lower, anchors[a]);
        while (p != NULL) {
            const char *q = p + strlen(anchors[a]);
            int skipped = 0;
            while (*q != '\0' && !isdigit((unsigned char)*q) && skipped < 20) { q++; skipped++; }
            if (isdigit((unsigned char)*q)) {
                double value = 0.0, scale = 0.1;
                while (isdigit((unsigned char)*q) || *q == ',') {
                    if (*q != ',') value = value * 10.0 + (*q - '0');
                    if (value > 1e9) return 0;
                    q++;
                }
                if (*q == '.' && isdigit((unsigned char)q[1])) {
                    q++;
                    while (isdigit((unsigned char)*q)) { value += (*q - '0') * scale; scale /= 10.0; q++; }
                }
                while (*q == ' ') q++;
                if ((*q == 'k' && !isalpha((unsigned char)q[1])) || strncmp(q, "thousand", 8) == 0) value *= 1000.0;
                else if (strncmp(q, "lakh", 4) == 0 || strncmp(q, "lac", 3) == 0) value *= 100000.0;
                if (value >= 1000.0 && value < 1e9) return (long)value;
            }
            p = strstr(p + 1, anchors[a]);
        }
    }
    return 0;
}

static void mikey_budget(const Product products[], int count, long budget) {
    int used[MAX_PRODUCTS] = {0}, shown = 0, i, best;
    char money[48], price[48];
    format_tk((double)budget, money, sizeof(money));
    for (shown = 0; shown < 3; shown++) {
        best = -1;
        for (i = 0; i < count; i++) {
            if (used[i] || products[i].stock <= 0 || products[i].price > (double)budget) continue;
            if (best < 0 || products[i].price > products[best].price) best = i;
        }
        if (best < 0) break;
        used[best] = 1;
        format_tk(products[best].price, price, sizeof(price));
        if (shown == 0) bot_sayf("For a budget of %s, these in-stock iPhones fit:", money);
        bot_itemf("- %s: %s (%s, %s)", products[best].model, price, products[best].chip, products[best].battery);
    }
    if (shown == 0) {
        bot_sayf("Sorry, none of our in-stock iPhones fit within %s. Type 'price list' to see all our prices.", money);
    } else {
        bot_say("Tell me what matters most (camera, battery or storage) and I can help you narrow it down.");
    }
}

static void mikey_list_models(const Product products[], int count) {
    char price[48], stock[24];
    int i;
    bot_sayf("We exclusively sell Apple iPhones. Our %d models:", count);
    for (i = 0; i < count; i++) {
        format_tk(products[i].price, price, sizeof(price));
        format_stock(products[i].stock, stock, sizeof(stock));
        bot_itemf("- [%d] %s: %s (%s)", products[i].id, products[i].model, price, stock);
    }
    bot_say("Ask me about any model, e.g. 'iPhone 17 camera' or 'Is iPhone Air in stock?'.");
}

/* Answers attribute questions that do not name a model, e.g. "which
 * iPhone has the best battery?" or "how much RAM do your phones have?". */
static int mikey_catalog_attribute(const Product products[], int count, int bits) {
    char buffer[64];
    int i, j, best;
    if (bits & (1 << 4)) {           /* battery: show the top three */
        int used[MAX_PRODUCTS] = {0};
        bot_say("Longest battery life (Apple's video playback figures):");
        for (j = 0; j < 3; j++) {
            best = -1;
            for (i = 0; i < count; i++) if (!used[i] && (best < 0 || products[i].batteryHours > products[best].batteryHours)) best = i;
            if (best < 0) break;
            used[best] = 1;
            bot_itemf("%d. %s: %s", j + 1, products[best].model, products[best].battery);
        }
        return 1;
    }
    if (bits & (1 << 3)) {           /* camera */
        bot_say("iPhones with a telephoto (optical-quality zoom) camera:");
        for (i = 0; i < count; i++) if (strstr(products[i].rearCamera, "Telephoto") != NULL)
            bot_itemf("- %s: %s", products[i].model, products[i].rearCamera);
        bot_say("Ask about a specific model for its full camera details, e.g. 'iPhone 17 camera'.");
        return 1;
    }
    if (bits & (1 << 1)) {           /* RAM */
        bot_say("RAM of our iPhones (reported figures; Apple does not publish RAM):");
        for (i = 0; i < count; i++) {
            format_ram(&products[i], buffer, sizeof(buffer), 0);
            bot_itemf("- %s: %s", products[i].model, buffer);
        }
        return 1;
    }
    if (bits & (1 << 2)) {           /* storage */
        bot_say("Storage options (our listed price is for the first, smallest option):");
        for (i = 0; i < count; i++) bot_itemf("- %s: %s", products[i].model, products[i].storage);
        return 1;
    }
    if (bits & (1 << 10)) {          /* weight: lightest */
        best = 0;
        for (i = 1; i < count; i++) if (products[i].weightGrams < products[best].weightGrams) best = i;
        bot_sayf("Our lightest iPhone is %s at %d g. Ask about any model for its weight.",
                 products[best].model, products[best].weightGrams);
        return 1;
    }
    if (bits & (1 << 8)) {           /* display sizes */
        bot_say("Display sizes of our iPhones:");
        for (i = 0; i < count; i++) bot_itemf("- %s: %s, %s", products[i].model, products[i].displaySize, products[i].displayType);
        return 1;
    }
    if (bits & (1 << 9)) {           /* chips */
        bot_say("Processors used in our iPhones:");
        for (i = 0; i < count; i++) bot_itemf("- %s: %s", products[i].model, products[i].chip);
        return 1;
    }
    if (bits & (1 << 5)) {           /* charging */
        bot_say("Charging details:");
        for (i = 0; i < count; i++) bot_itemf("- %s: %s", products[i].model, products[i].charging);
        return 1;
    }
    if (bits & (1 << 7)) {           /* colors */
        bot_say("Available colors:");
        for (i = 0; i < count; i++) bot_itemf("- %s: %s", products[i].model, products[i].colors);
        return 1;
    }
    if (bits & (1 << 11)) {          /* OS */
        bot_say("All our iPhones run Apple's iOS and receive iOS updates from Apple. Ask about a model to see "
                "which iOS version it launched with.");
        return 1;
    }
    if (bits & (1 << 12)) {          /* network */
        bot_say("All the iPhones we sell support 5G and 4G LTE networks. Note: iPhone Air uses eSIM only "
                "(no physical SIM card slot).");
        return 1;
    }
    if (bits & (1 << 0)) {           /* price list */
        bot_say("Our current prices (TRINITY shop estimates for the base storage model):");
        for (i = 0; i < count; i++) {
            format_tk(products[i].price, buffer, sizeof(buffer));
            bot_itemf("- %s: %s", products[i].model, buffer);
        }
        return 1;
    }
    if (bits & (1 << 6)) {           /* stock */
        mikey_list_models(products, count);
        return 1;
    }
    if (bits & (1 << 13)) {          /* warranty */
        mikey_warranty_answer("");
        return 1;
    }
    return 0;
}

/* ---- Technical support ---- */

static int detect_tech_topic(const char *t) {
    if (has_any(t, KW_T_CHARGING)) return 2;
    if (has_any(t, KW_T_BATTERY)) return 1;
    if (has_any(t, KW_T_HEAT)) return 3;
    if (has_any(t, KW_T_WIFI)) return 4;
    if (has_any(t, KW_T_CAMERA)) return 7;
    if (has_any(t, KW_T_SPEAKER)) return 8;
    if (has_any(t, KW_T_DISPLAY)) return 6;
    if (has_any(t, KW_T_NETWORK)) return 5;
    if (has_any(t, KW_T_SOFTWARE)) return 9;
    return 0;
}

static void mikey_tech_answer(int topic, const Product *p) {
    if (p != NULL) bot_sayf("For your %s, please try these steps:", p->model);
    switch (topic) {
        case 1:
            bot_say("Battery tips:");
            bot_itemf("1. Check Settings > Battery to see which apps use the most battery.");
            bot_itemf("2. Lower the screen brightness or turn on Auto-Brightness.");
            bot_itemf("3. Turn on Low Power Mode when the battery is low.");
            bot_itemf("4. Update iOS (Settings > General > Software Update).");
            bot_itemf("5. Check Battery Health in Settings > Battery.");
            bot_say("If the battery still drains abnormally, visit our shop with your receipt and warranty card.");
            break;
        case 2:
            bot_say("Charging tips:");
            bot_itemf("1. Try a different Apple or certified USB-C cable and power adapter.");
            bot_itemf("2. Check the USB-C port for dust or lint and clean it gently. Do not use metal objects.");
            bot_itemf("3. Try another wall outlet, then restart the iPhone.");
            bot_itemf("4. For wireless charging, remove thick cases and place the phone in the center of the charger.");
            bot_say("If it still does not charge, or it becomes very hot, stop charging and bring it to our shop.");
            break;
        case 3:
            bot_say("If your iPhone feels hot:");
            bot_itemf("1. Stop charging and close games or heavy apps.");
            bot_itemf("2. Remove the case and keep the phone out of direct sunlight.");
            bot_itemf("3. Let it cool down before using it again.");
            bot_say("If it overheats often, or the battery looks swollen, stop using it and bring it to our shop.");
            break;
        case 4:
            bot_say("Wi-Fi tips:");
            bot_itemf("1. Turn Wi-Fi off and on again in Settings > Wi-Fi.");
            bot_itemf("2. Restart your Wi-Fi router and your iPhone.");
            bot_itemf("3. Forget the network (Settings > Wi-Fi > tap the (i) icon > Forget This Network), then join again.");
            bot_itemf("4. Check whether other devices can connect to the same Wi-Fi.");
            bot_itemf("5. Reset Network Settings (Settings > General > Transfer or Reset iPhone > Reset). "
                      "This removes saved Wi-Fi passwords.");
            break;
        case 5:
            bot_say("Mobile network tips:");
            bot_itemf("1. Turn Airplane Mode on, wait 10 seconds, then turn it off.");
            bot_itemf("2. Make sure your SIM or eSIM line is turned on in Settings > Cellular (Mobile Data).");
            bot_itemf("3. Restart the iPhone and update iOS.");
            bot_itemf("4. Reset Network Settings (Settings > General > Transfer or Reset iPhone > Reset). "
                      "This removes saved Wi-Fi passwords.");
            bot_say("If there is still no signal, please contact your mobile operator.");
            break;
        case 6:
            bot_say("Display tips:");
            bot_itemf("1. Restart the iPhone.");
            bot_itemf("2. Clean the screen and remove any damaged screen protector.");
            bot_itemf("3. Check Settings > Display & Brightness (brightness, True Tone, Night Shift).");
            bot_itemf("4. Update iOS.");
            bot_say("If the screen is cracked, shows lines or does not respond to touch, please bring it to our shop "
                    "for inspection. Note: physically damaged products are not eligible for return.");
            break;
        case 7:
            bot_say("Camera tips:");
            bot_itemf("1. Clean the camera lens with a soft, dry cloth.");
            bot_itemf("2. Remove any case or lens protector that covers the lens.");
            bot_itemf("3. Close the Camera app and open it again.");
            bot_itemf("4. Restart the iPhone and update iOS.");
            bot_say("If the camera shows a black screen or stays blurry, please visit our shop for a check.");
            break;
        case 8:
            bot_say("Speaker and sound tips:");
            bot_itemf("1. Turn the volume up and make sure Silent mode is off.");
            bot_itemf("2. Disconnect Bluetooth headphones or speakers.");
            bot_itemf("3. Gently clean the speaker and microphone openings with a soft, dry brush.");
            bot_itemf("4. Restart the iPhone, then test the sound in Settings > Sounds & Haptics.");
            bot_say("If the sound is still low or distorted, please visit our shop.");
            break;
        case 9:
            bot_say("Basic software troubleshooting:");
            bot_itemf("1. Close apps that are not responding, then restart the iPhone.");
            bot_itemf("2. If it is frozen, force restart: press and release Volume Up, press and release Volume Down, "
                      "then press and hold the Side button until the Apple logo appears.");
            bot_itemf("3. Update iOS (Settings > General > Software Update) and update your apps.");
            bot_itemf("4. Free up storage in Settings > General > iPhone Storage.");
            bot_say("Always back up your data before any reset. If the problem continues, visit our shop.");
            break;
        default:
            break;
    }
}

/* ---- Small talk ---- */

static void mikey_help(void) {
    bot_say("I can answer questions like these:");
    bot_itemf("- Shop: address, contact number, opening hours, weekly holiday, owners, services");
    bot_itemf("- iPhones: 'price of iPhone 17', 'iPhone Air camera', 'Is iPhone 16 in stock?', 'models'");
    bot_itemf("- Budget: 'best iPhone under 100k'");
    bot_itemf("- Compare: 'compare iPhone 17 and iPhone Air'");
    bot_itemf("- Help: how to register, log in, place an order, check order history");
    bot_itemf("- Delivery, shop pickup, warranty, warranty card, return and refund policy");
    bot_itemf("- Problems: battery, charging, network, Wi-Fi, display, camera, speaker, software");
    bot_say("Type 'back' or 'menu' to return to the home menu.");
}

/* Handles greetings, thanks and similar. Returns 1 if answered. `rest`
 * receives the question without a leading greeting ("hi, price?" -> "price"). */
static int mikey_small_talk(const char *t, const char **rest) {
    const char *p = t;
    int greeted = 0, i;
    *rest = t;
    /* Strip leading greeting words. */
    for (;;) {
        int matched = 0;
        for (i = 0; KW_GREETING[i] != NULL; i++) {
            size_t length = strlen(KW_GREETING[i]);
            if (strncmp(p, KW_GREETING[i], length) == 0 && (p[length] == ' ' || p[length] == '\0')) {
                p += length;
                while (*p == ' ') p++;
                greeted = matched = 1;
                break;
            }
        }
        if (strncmp(p, "mikey", 5) == 0 && (p[5] == ' ' || p[5] == '\0')) {
            p += 5;
            while (*p == ' ') p++;
            matched = 1;
        }
        if (!matched) break;
    }
    if (greeted && *p == '\0') {
        bot_say("Hello! I'm Mikey, the customer care assistant of " SHOP_NAME ". How can I help you today?");
        bot_say("You can ask about our iPhones, prices, orders, delivery, warranty, returns or phone problems.");
        return 1;
    }
    *rest = p;
    if (greeted) bot_say("Hello!");
    if (*p == '\0') return 1;
    if (has_any(p, KW_THANKS) && word_count(p) <= 5) {
        bot_say("You're welcome! Is there anything else I can help you with?");
        return 1;
    }
    if (has_word(p, "how are you") || has_word(p, "how r u") || has_word(p, "how are u")) {
        bot_say("I'm doing great, thank you for asking! How can I help you with iPhones today?");
        return 1;
    }
    if (has_any(p, KW_IDENTITY)) {
        bot_say("I'm Mikey, the customer care chatbot of " SHOP_NAME ". I am a simple rule-based assistant "
                "(not an AI): I answer common questions in English using keywords.");
        return 1;
    }
    if (strcmp(p, "help") == 0 || strcmp(p, "help me") == 0 || strcmp(p, "i need help") == 0 ||
        (has_any(p, KW_HELP) && !has_word(p, "help"))) {
        mikey_help();
        return 1;
    }
    if (word_count(p) <= 2) {
        for (i = 0; KW_ACK[i] != NULL; i++) {
            if (strcmp(p, KW_ACK[i]) == 0) {
                bot_say("Great! Is there anything else I can help you with?");
                return 1;
            }
        }
    }
    if (has_word(p, "go back") || has_word(p, "return to menu") || has_word(p, "go to menu") ||
        has_word(p, "take me to menu") || has_word(p, "go home") || has_word(p, "return to the menu")) {
        bot_say("Type 'back' or 'menu' to leave the chat and return to the home menu.");
        return 1;
    }
    return 0;
}

/* ---- General topics (shop, policies, customer assistance) ---- */

static int mikey_general_topics(const char *t) {
    static const char *const days[] = {"sunday", "monday", "tuesday", "wednesday", "thursday", "friday",
                                       "saturday", NULL};
    int d;
    for (d = 0; days[d] != NULL; d++) {
        if (has_word(t, days[d]) && has_any(t, (const char *const[]){"open*", "close*", "holiday*", "off",
                                                                       "working", "visit", "come", NULL})) {
            char day[16];
            model_word_display(days[d], day, sizeof(day));
            if (d == SHOP_HOLIDAY_WDAY)
                bot_sayf("No, the shop is closed on %s - it is our weekly holiday. We are open on all other days, %s.",
                         day, SHOP_HOURS);
            else
                bot_sayf("Yes, we are open on %s from %s. Our only weekly holiday is %s.", day, SHOP_HOURS, SHOP_HOLIDAY);
            return 1;
        }
    }
    if (has_any(t, (const char *const[]){"open now", "open today", "open right now", "are you open",
                                          "is the shop open", "shop open", "is it open", "open tomorrow", NULL})) {
        mikey_open_now();
        return 1;
    }
    if (has_any(t, (const char *const[]){"warrant*", "guarantee*", "claim*", NULL})) {
        mikey_warranty_answer(t);
        return 1;
    }
    if (has_any(t, (const char *const[]){"return*", "refund*", "money back", "exchange*", NULL})) {
        mikey_return_answer(t);
        return 1;
    }
    if (has_any(t, (const char *const[]){"order history", "my order", "my orders", "previous order*", "past order*",
                                          "purchase history", "order status", "check order*", "check my order*",
                                          "old order*", "order list", NULL})) {
        bot_say("To check your order history: log in with option 5, then choose option 7 (All Order History). "
                "You will see every order with its date, product, quantity and total. Type an Order ID there to view "
                "the full receipt with warranty IDs and IMEI numbers.");
        return 1;
    }
    if (has_any(t, KW_DELIVERY_WORDS) || has_word(t, "collect")) {
        mikey_delivery_answer(t);
        return 1;
    }
    if (has_any(t, (const char *const[]){"register*", "registration", "sign up", "signup", "create account",
                                          "create an account", "new account", "open an account", "open account", NULL})) {
        bot_say("To register: choose option 4 on the home menu and enter your full name, Bangladeshi mobile number, "
                "email address, password (10-128 characters), confirm password and delivery address. "
                "Each mobile number can be registered only once.");
        return 1;
    }
    if (has_any(t, (const char *const[]){"forgot*", "forget password", "reset password", "change password", NULL})) {
        bot_sayf("This system does not have a password reset option. Please call %s for help with your account.", SHOP_PHONE);
        return 1;
    }
    if (has_any(t, (const char *const[]){"login", "log in", "sign in", "signin", "logout", "log out", "sign out",
                                          "password*", "account", NULL})) {
        bot_say("To log in: choose option 5 and enter your registered mobile number and password "
                "(you have 3 attempts). To log out, choose option 5 again and select 'Log out'.");
        return 1;
    }
    if (has_any(t, (const char *const[]){"compar*", "difference", "vs", "versus", NULL})) {
        bot_say("To compare phones: choose option 3 on the home menu and enter two Product IDs to see their "
                "specifications side by side. You can also ask me, e.g. 'compare iPhone 17 and iPhone Air'.");
        return 1;
    }
    if (has_any(t, (const char *const[]){"search*", "find a phone", "find an iphone", "look for", NULL})) {
        bot_say("To search: choose option 2 and type a Product ID (e.g. 5), a model name (e.g. 16 Pro Max), "
                "a model number (e.g. 17) or a chipset (e.g. A19).");
        return 1;
    }
    if (has_any(t, (const char *const[]){"order*", "buy*", "purchas*", "checkout", "book*", NULL})) {
        bot_say("To place an order:");
        bot_itemf("1. Register (option 4) and log in (option 5).");
        bot_itemf("2. Choose option 6 and select an iPhone by its Product ID.");
        bot_itemf("3. Choose a color and quantity (stock is checked automatically).");
        bot_itemf("4. Choose home delivery (Tk 100) or free shop pickup.");
        bot_itemf("5. Check the total and confirm. You get a receipt with warranty details.");
        return 1;
    }
    if (has_any(t, (const char *const[]){"pay*", "bkash", "nagad", "rocket", "cash", "credit card", "debit card",
                                          "emi", "installment*", "instalment*", "cod", NULL})) {
        bot_sayf("Payment methods are not handled by this system. Please call %s for payment details.", SHOP_PHONE);
        return 1;
    }
    if (has_any(t, (const char *const[]){"owner*", "founder*", "proprietor", "who runs", "who owns", "team",
                                          "partner*", "manager*", "boss", NULL})) {
        mikey_owners();
        return 1;
    }
    if (has_any(t, (const char *const[]){"contact*", "phone number", "mobile number", "call you", "call the shop",
                                          "hotline", "helpline", "customer support", "customer care", "support number",
                                          "reach you", "whatsapp", "email", NULL})) {
        mikey_contact();
        return 1;
    }
    if (has_any(t, (const char *const[]){"hour*", "timing*", "opening", "closing", "open", "close*", "what time",
                                          "time", NULL})) {
        mikey_hours();
        return 1;
    }
    if (has_any(t, (const char *const[]){"holiday*", "off day", "weekly off", "day off", "closed", "wednesday",
                                          "weekend", "friday", NULL})) {
        bot_sayf("Our weekly holiday is %s - the shop is closed every %s. On all other days we are open %s.",
                 SHOP_HOLIDAY, SHOP_HOLIDAY, SHOP_HOURS);
        return 1;
    }
    if (has_any(t, (const char *const[]){"address", "location", "locat*", "where", "direction*", "map", "uttara",
                                          "jamjam", "branch*", "visit", NULL})) {
        bot_sayf("%s is located at %s.", SHOP_NAME, SHOP_ADDRESS);
        bot_sayf("Opening hours: %s (closed on %s). Phone: %s.", SHOP_HOURS, SHOP_HOLIDAY, SHOP_PHONE);
        return 1;
    }
    if (has_any(t, (const char *const[]){"shop name", "name of the shop", "name of your shop", "about the shop",
                                          "about your shop", "trinity", "which shop", "your shop", NULL})) {
        bot_sayf("Welcome to %s! We are an Apple iPhone specialist shop at %s. "
                 "We exclusively sell Apple iPhones.", SHOP_NAME, SHOP_ADDRESS);
        return 1;
    }
    if (has_any(t, (const char *const[]){"service*", "facilit*", "what do you offer", "offer*", NULL})) {
        bot_say("Our services: Premium Apple iPhone Collection, Genuine Product Assurance, Competitive Pricing, "
                "Home Delivery Service, Easy Shop Pickup, One-Year Warranty Support, Professional Customer Assistance, "
                "Expert Product Consultation, After-Sales Support and Customer Satisfaction Priority.");
        bot_say("See home menu option 11 for details.");
        return 1;
    }
    if (has_any(t, (const char *const[]){"human", "agent", "representative", "complain*", "talk to", "speak to",
                                          "real person", "staff", "support", NULL})) {
        bot_sayf("I'm an automated assistant. To talk to our team, please call %s or visit %s.", SHOP_PHONE, SHOP_ADDRESS);
        return 1;
    }
    return 0;
}

/* ---- Catalog questions that do not name a specific model ---- */

static int mikey_catalog_questions(const char *raw, const char *t, const Product products[], int count) {
    int i, best, bits;
    char price[48];
    long budget = extract_budget(raw);

    if (budget > 0 && has_any(t, (const char *const[]){"under", "below", "within", "budget", "around", "less than",
                                                        "upto", "up to", "max", "maximum", NULL})) {
        mikey_budget(products, count, budget);
        return 1;
    }
    if (has_any(t, (const char *const[]){"cheap*", "lowest", "affordable", "low price", "low cost", "budget",
                                          "least expensive", "minimum price", NULL})) {
        best = -1;
        for (i = 0; i < count; i++) if (products[i].stock > 0 && (best < 0 || products[i].price < products[best].price)) best = i;
        if (best < 0) { bot_say("Sorry, all our iPhones are out of stock right now."); return 1; }
        format_tk(products[best].price, price, sizeof(price));
        bot_sayf("Our most affordable in-stock iPhone is %s at %s.", products[best].model, price);
        bot_say("Tell me your budget, e.g. 'iPhone under 100k', and I will suggest more options.");
        return 1;
    }
    if (has_any(t, (const char *const[]){"most expensive", "highest price", "premium", "top model", "flagship",
                                          "latest", "newest", "new model*", "best iphone", "best phone", NULL})) {
        best = 0;
        for (i = 1; i < count; i++) if (products[i].price > products[best].price) best = i;
        format_tk(products[best].price, price, sizeof(price));
        bot_sayf("Our most premium iPhone is the foldable %s at %s. The newest standard flagships are "
                 "iPhone 18 Pro and iPhone 18 Pro Max (A20 Pro chip).", products[best].model, price);
        bot_say("The best choice depends on your budget and needs - tell me your budget or your priority "
                "(camera, battery or storage).");
        return 1;
    }
    if (has_any(t, (const char *const[]){"recommend*", "suggest*", "which iphone", "which phone", "which one",
                                          "should i buy", "advice", "advise", NULL})) {
        bits = detect_attributes(t);
        if (bits != 0 && mikey_catalog_attribute(products, count, bits)) return 1;
        bot_say("I can recommend an iPhone by budget or priority. For example, ask 'best iPhone under 100k', "
                "'which iPhone has the best battery' or 'which iPhone has the best camera'.");
        return 1;
    }
    bits = detect_attributes(t);
    if (bits != 0 && mikey_catalog_attribute(products, count, bits)) return 1;
    if (has_any(t, (const char *const[]){"model*", "iphone", "iphones", "phone", "phones", "catalog*", "collection",
                                          "product*", "list", "lineup", "what do you sell", "what you sell", NULL})) {
        mikey_list_models(products, count);
        return 1;
    }
    return 0;
}

static void mikey_reply(const Product products[], int count, const char *raw) {
    char norm[256], unknown[64], line[200];
    const char *t;
    int found[2], n, topic, bits, i, answered;

    bot_begin();
    if (has_non_ascii(raw)) {
        bot_say("Sorry, I can only understand and reply in English. Please type your question in English.");
        return;
    }
    normalize_text(raw, norm, sizeof(norm));
    if (norm[0] == '\0') {
        bot_say("Please type your question in English, or type 'help' to see what I can answer.");
        return;
    }
    if (mikey_small_talk(norm, &t)) return;

    /* Other brands and non-iPhone Apple products are not sold here. */
    if (unavailable_brand_message(t, line, sizeof(line))) {
        bot_say(line);
        bot_say("Ask me about any iPhone model we sell, or type 'models' to see the list.");
        return;
    }

    n = find_mentioned_products(products, count, t, found, unknown, sizeof(unknown));
    if (n < 0) {
        bot_sayf("Sorry! %s is currently not available at %s.", unknown, SHOP_NAME);
        bot_say("Type 'models' to see the iPhone models we sell.");
        return;
    }

    /* Technical problems: a problem word plus a topic word. */
    topic = detect_tech_topic(t);
    if (topic != 0 && has_any(t, KW_PROBLEM)) {
        mikey_tech_answer(topic, n > 0 ? &products[found[0]] : NULL);
        return;
    }

    if (n == 2) {
        mikey_quick_compare(&products[found[0]], &products[found[1]]);
        return;
    }
    if (n == 1) {
        const Product *p = &products[found[0]];
        bits = detect_attributes(t);
        if (bits != 0) {
            answered = 0;
            for (i = 0; i <= 13; i++) {
                if (bits & (1 << i)) {
                    mikey_product_attribute(p, i);
                    answered++;
                }
            }
            if (answered > 0) return;
        }
        if (has_any(t, KW_A_SPECS)) { mikey_product_summary(p); return; }
        if (mikey_general_topics(t)) return;
        mikey_product_summary(p);
        return;
    }

    if (mikey_general_topics(t)) return;
    if (has_any(t, (const char *const[]){"problem*", "issue*", "not working", "broken", "repair*", "fix*",
                                          "trouble*", NULL})) {
        bot_say("I'm sorry to hear that. What kind of problem do you have? I can help with battery, charging, "
                "network, Wi-Fi, display, camera, speaker or software problems.");
        return;
    }
    if (mikey_catalog_questions(raw, t, products, count)) return;

    /* A topic word on its own, e.g. "wifi" or "speaker". */
    if (topic >= 3) {
        mikey_tech_answer(topic, NULL);
        return;
    }
    bot_say(MIKEY_UNKNOWN);
    bot_sayf("Customer support: %s. Type 'help' to see the topics I can answer.", SHOP_PHONE);
}

static void chat_with_mikey(const Product products[], int count) {
    char question[200], norm[256];
    print_section("Chat with " BOT_NAME " - Customer Care");
    bot_begin();
    bot_say("Hello! I'm Mikey, the customer care assistant of " SHOP_NAME ". I understand English only.");
    bot_say("Ask me about iPhone models, prices, specifications, stock, orders, delivery, warranty, returns, "
            "shop information or phone problems. Type 'help' for examples, or 'back' to return to the home menu.");
    for (;;) {
        if (!read_line("\nYou: ", question, sizeof(question))) continue;
        if (question[0] == '\0') continue;
        normalize_text(question, norm, sizeof(norm));
        if (!has_non_ascii(question) && norm[0] != '\0') {
            int i, isExit = 0;
            for (i = 0; KW_EXIT[i] != NULL; i++) if (strcmp(norm, KW_EXIT[i]) == 0) isExit = 1;
            if (isExit) {
                bot_begin();
                bot_say("Goodbye! Thank you for chatting with Mikey at " SHOP_NAME ".");
                break;
            }
        }
        mikey_reply(products, count, question);
    }
    printf("Returning to the home menu.\n");
}

/* =====================================================================
 *  Main menu
 * ===================================================================== */

static void print_banner(void) {
    const int width = 78;
    const char *lines[3] = {SHOP_NAME, APP_SUBTITLE, "Hello! How can I help you today?"};
    const char *lineColors[3] = {COLOR_BOLD COLOR_CYAN, COLOR_CYAN, COLOR_BLUE};
    int i;
    printf("\n" COLOR_CYAN "+");
    repeat_char('=', width);
    printf("+\n");
    for (i = 0; i < 3; i++) {
        int length = (int)strlen(lines[i]);
        int left = (width - length) / 2;
        printf("|");
        repeat_char(' ', left);
        printf("%s%s" COLOR_RESET COLOR_CYAN, lineColors[i], lines[i]);
        repeat_char(' ', width - length - left);
        printf("|\n");
    }
    printf("+");
    repeat_char('=', width);
    printf("+" COLOR_RESET "\n");
}

static void print_menu(void) {
    printf("\n" COLOR_BOLD "HOME MENU" COLOR_RESET);
    if (g_customer_logged_in) printf("   (signed in as " COLOR_GREEN "%s" COLOR_RESET ")", g_logged_in_customer.name);
    printf("\n" COLOR_GREEN
           "  1. Browse all iPhones & prices\n"
           "  2. Search for an iPhone\n"
           "  3. Compare two iPhones\n"
           "  4. Register customer account\n"
           "  5. Customer login / logout\n"
           "  6. Place an order (login required)\n"
           "  7. All order history (login required)\n"
           "  8. Chat with Mikey (Customer Care Bot)\n"
           "  9. Shop information & location\n"
           " 10. Owner information\n"
           " 11. Our services\n"
           " 12. Return & refund policy\n"
           " 13. Warranty information & status check\n"
           "  0. Exit\n" COLOR_RESET);
}

int main(void) {
    static Product products[MAX_PRODUCTS];
    int productCount, choice;

    setup_console();
    productCount = load_products(products);
    check_data_files();
    print_banner();
    do {
        print_menu();
        choice = read_int("Choose an option (0-13): ", 0, 13);
        switch (choice) {
            case 1: browse_catalog(products, productCount); break;
            case 2: search_products(products, productCount); break;
            case 3: compare_products(products, productCount); break;
            case 4: register_customer(); break;
            case 5: customer_login(); break;
            case 6: place_order(products, productCount); break;
            case 7: show_all_order_history(); break;
            case 8: chat_with_mikey(products, productCount); break;
            case 9: show_shop_information(); break;
            case 10: show_owner_information(); break;
            case 11: show_services(); break;
            case 12: show_return_policy(); break;
            case 13: show_warranty_menu(); break;
            case 0: printf("\nThank you for visiting " SHOP_NAME ". Goodbye!\n"); break;
        }
    } while (choice != 0);
    return 0;
}
