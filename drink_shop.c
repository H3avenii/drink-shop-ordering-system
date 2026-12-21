/*
 * 飲料店點餐系統 (Drink Shop Ordering System)
 *
 * 菜單從 menu.txt 讀入，換一家店只要改 menu.txt，不用重新編譯。
 *
 * 使用的資料結構：
 *   1. Array（陣列）：存放菜單、甜度、冰塊、加料選項
 *   2. Linked List（鏈結串列）：存放一張訂單裡點的飲料
 *   3. Queue（佇列）：訂單依先後順序排隊等待出餐
 *
 * 編譯：gcc -Wall -std=c99 drink_shop.c -o drink_shop
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_MENU      50
#define MAX_ORDERS    20
#define MENU_FILE     "menu.txt"
#define TOPPING_PRICE 10

/* ========== 1. Array：菜單與選項 ========== */
typedef struct {
    char category[40];      /* 分類 */
    char name[60];          /* 品名 */
    int priceM;             /* 中杯價，0 表示沒有中杯 */
    int priceL;             /* 大杯價，0 表示沒有大杯 */
    int recommend;          /* 1 = 推薦 */
    int canHot;             /* 1 = 可做熱飲 */
    int fixedLessIce;       /* 1 = 固定少冰 */
} Drink;

Drink menu[MAX_MENU];
int menuSize = 0;
char shopName[100] = "飲料店";

const char *SIZE_TEXT[]    = { "中杯", "大杯" };
const char *SUGAR_TEXT[]   = { "正常糖", "少糖", "半糖", "微糖", "無糖" };
const char *ICE_TEXT[]     = { "正常冰", "少冰", "微冰", "去冰", "熱飲" };
const char *TOPPING_TEXT[] = { "不加料", "珍珠", "黃金珍珠", "焙烏龍茶凍" };

/* 從檔案讀入菜單，回傳讀到幾個品項 */
int load_menu(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char line[256];
    Drink d;

    if (fp == NULL) return 0;
    while (fgets(line, sizeof(line), fp) != NULL && menuSize < MAX_MENU) {
        char *p = line;
        if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB &&
            (unsigned char)p[2] == 0xBF) p += 3;          /* 略過 UTF-8 BOM */
        p[strcspn(p, "\r\n")] = '\0';                     /* 去掉換行 */

        if (p[0] == '\0' || p[0] == '#') continue;        /* 空行、註解 */
        if (p[0] == '@') {                                /* 店名 */
            strncpy(shopName, p + 1, sizeof(shopName) - 1);
            continue;
        }
        if (sscanf(p, "%39s %59s %d %d %d %d %d", d.category, d.name, &d.priceM,
                   &d.priceL, &d.recommend, &d.canHot, &d.fixedLessIce) == 7)
            menu[menuSize++] = d;
        else
            printf("  （略過格式錯誤的一行：%s）\n", p);
    }
    fclose(fp);
    return menuSize;
}

/* ========== 2. Linked List：訂單內的飲料 ========== */
typedef struct Item {
    int drink;              /* 菜單編號 */
    int size;               /* 0 中杯 / 1 大杯 */
    int sugar;
    int ice;
    int topping;
    int qty;                /* 杯數 */
    int unitPrice;          /* 單杯價格（含加料） */
    struct Item *next;
} Item;

typedef struct {
    int number;             /* 取餐號碼 */
    Item *head;             /* 鏈結串列的開頭 */
    int total;              /* 總金額 */
} Order;

/* 把一項飲料加到串列尾端 */
Item *add_item(Item *head, Item data)
{
    Item *newItem = (Item *)malloc(sizeof(Item));
    Item *cur;
    *newItem = data;
    newItem->next = NULL;

    if (head == NULL) return newItem;
    cur = head;
    while (cur->next != NULL) cur = cur->next;
    cur->next = newItem;
    return head;
}

void print_items(Item *head)
{
    Item *cur;
    for (cur = head; cur != NULL; cur = cur->next) {
        printf("    %s（%s／%s／%s", menu[cur->drink].name, SIZE_TEXT[cur->size],
               SUGAR_TEXT[cur->sugar], ICE_TEXT[cur->ice]);
        if (cur->topping) printf("／加%s", TOPPING_TEXT[cur->topping]);
        printf("） x %d = %d 元\n", cur->qty, cur->unitPrice * cur->qty);
    }
}

void free_items(Item *head)
{
    while (head != NULL) {
        Item *next = head->next;
        free(head);
        head = next;
    }
}

/* ========== 3. Queue：等待出餐的訂單（環狀陣列） ========== */
Order queue[MAX_ORDERS];
int front = 0, rear = 0, count = 0;

int is_empty(void) { return count == 0; }
int is_full(void)  { return count == MAX_ORDERS; }

void enqueue(Order o)
{
    queue[rear] = o;
    rear = (rear + 1) % MAX_ORDERS;
    count++;
}

Order dequeue(void)
{
    Order o = queue[front];
    front = (front + 1) % MAX_ORDERS;
    count--;
    return o;
}

/* ========== 輸入、輸出工具 ========== */
int read_int(const char *prompt, int min, int max)
{
    int x;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &x) == 1 && x >= min && x <= max) {
            while (getchar() != '\n') { }
            return x;
        }
        if (feof(stdin)) exit(0);
        while (getchar() != '\n') { }       /* 清掉錯誤的輸入 */
        printf("  輸入錯誤，請輸入 %d ~ %d。\n", min, max);
    }
}

/* 印出文字並補空白到指定寬度（中文字佔 2 格，排版才會對齊） */
void print_padded(const char *s, int width)
{
    const unsigned char *p;
    int w = 0;
    for (p = (const unsigned char *)s; *p; p++) {
        if (*p < 0x80) w += 1;                  /* 英文、數字 */
        else if ((*p & 0xC0) != 0x80) w += 2;   /* 中文字的第一個 byte */
    }
    printf("%s", s);
    for (; w < width; w++) putchar(' ');
}

void print_price(int price)
{
    if (price > 0) printf("  %4d", price);
    else printf("     -");
}

/* ========== 功能 ========== */
void show_menu(void)
{
    int i;
    printf("\n  ===== %s =====\n", shopName);
    for (i = 0; i < menuSize; i++) {
        if (i == 0 || strcmp(menu[i].category, menu[i - 1].category) != 0) {
            printf("\n  【%s】\n  No. ", menu[i].category);
            print_padded("品名", 16);
            printf("  中杯  大杯\n");
        }
        printf("  %2d. ", i + 1);
        print_padded(menu[i].name, 16);
        print_price(menu[i].priceM);
        print_price(menu[i].priceL);
        if (menu[i].recommend)    printf("  #推薦");
        if (menu[i].canHot)       printf("  可熱");
        if (menu[i].fixedLessIce) printf("  固定少冰");
        printf("\n");
    }
    printf("\n  加料 +%d 元：珍珠／黃金珍珠／焙烏龍茶凍\n", TOPPING_PRICE);
}

int nextNumber = 1;     /* 下一個取餐號碼 */
int todaySales = 0;     /* 今日營業額 */

void place_order(void)
{
    Order o;
    Item it;
    Drink *dr;
    char prompt[128];
    int d;

    if (is_full()) {
        printf("  訂單太多了，請稍後再點。\n");
        return;
    }
    o.head = NULL;
    o.total = 0;

    show_menu();
    while (1) {
        d = read_int("\n  請選擇飲料編號（輸入 0 結束點餐）：", 0, menuSize);
        if (d == 0) break;
        it.drink = d - 1;
        dr = &menu[it.drink];

        /* 杯型 */
        if (dr->priceM > 0 && dr->priceL > 0) {
            snprintf(prompt, sizeof(prompt), "  杯型（1=中杯 %d 元  2=大杯 %d 元）：",
                     dr->priceM, dr->priceL);
            it.size = read_int(prompt, 1, 2) - 1;
        } else {
            it.size = (dr->priceM > 0) ? 0 : 1;
            printf("  %s只有%s。\n", dr->name, SIZE_TEXT[it.size]);
        }

        /* 甜度 */
        it.sugar = read_int("  甜度（1=正常糖 2=少糖 3=半糖 4=微糖 5=無糖）：", 1, 5) - 1;

        /* 冰塊 */
        if (dr->fixedLessIce) {
            it.ice = 1;
            printf("  奶蓋飲品固定少冰。\n");
        } else if (dr->canHot) {
            it.ice = read_int("  冰塊（1=正常冰 2=少冰 3=微冰 4=去冰 5=熱飲）：", 1, 5) - 1;
        } else {
            it.ice = read_int("  冰塊（1=正常冰 2=少冰 3=微冰 4=去冰）：", 1, 4) - 1;
        }

        /* 加料、杯數 */
        it.topping = read_int("  加料 +10 元（0=不加 1=珍珠 2=黃金珍珠 3=焙烏龍茶凍）：", 0, 3);
        it.qty = read_int("  杯數：", 1, 99);

        it.unitPrice = (it.size == 0 ? dr->priceM : dr->priceL)
                     + (it.topping ? TOPPING_PRICE : 0);
        o.head = add_item(o.head, it);
        o.total += it.unitPrice * it.qty;
        printf("  已加入！目前共 %d 元\n", o.total);
    }

    if (o.head == NULL) {
        printf("  沒有點任何飲料，取消訂單。\n");
        return;
    }
    o.number = nextNumber++;
    enqueue(o);
    printf("\n  點餐完成！取餐號碼：%d 號\n", o.number);
    print_items(o.head);
    printf("    總金額：%d 元，前面還有 %d 張訂單。\n", o.total, count - 1);
}

void show_waiting(void)
{
    int i;
    if (is_empty()) {
        printf("  目前沒有等待中的訂單。\n");
        return;
    }
    printf("\n  目前共有 %d 張訂單等待中：\n", count);
    for (i = 0; i < count; i++) {
        Order *o = &queue[(front + i) % MAX_ORDERS];
        printf("  【%d 號】共 %d 元\n", o->number, o->total);
        print_items(o->head);
    }
}

void serve_order(void)
{
    Order o;
    if (is_empty()) {
        printf("  目前沒有訂單需要製作。\n");
        return;
    }
    o = dequeue();
    printf("\n  >>> %d 號請取餐！<<<\n", o.number);
    print_items(o.head);
    todaySales += o.total;
    free_items(o.head);
}

int main(void)
{
    int choice;

#ifdef _WIN32
    SetConsoleOutputCP(65001);      /* 讓 Windows 主控台正確顯示中文 */
#endif

    if (load_menu(MENU_FILE) == 0) {
        printf("讀不到菜單！請確認 %s 和程式放在同一個資料夾。\n", MENU_FILE);
        return 1;
    }

    while (1) {
        printf("\n======= %s 點餐系統 =======\n", shopName);
        printf(" 1. 查看菜單\n 2. 點餐\n 3. 查看等待中的訂單\n 4. 出餐（叫號）\n 5. 今日營業額\n 0. 離開\n");
        choice = read_int("請選擇：", 0, 5);

        if (choice == 1) show_menu();
        else if (choice == 2) place_order();
        else if (choice == 3) show_waiting();
        else if (choice == 4) serve_order();
        else if (choice == 5) printf("  今日營業額（已出餐）：%d 元\n", todaySales);
        else break;
    }

    while (!is_empty()) {           /* 離開前釋放記憶體 */
        Order o = dequeue();
        free_items(o.head);
    }
    printf("今天辛苦了，再見！\n");
    return 0;
}
