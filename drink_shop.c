/*
 * 飲料店點餐系統
 * 資料結構：Array（菜單）、Linked List（訂單內容）、Queue（等待出餐的訂單）
 * 編譯：gcc -Wall -std=c99 drink_shop.c -o drink_shop
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_MENU   50
#define MAX_ORDERS 20

/* ===== 1. Array：菜單 ===== */
typedef struct {
    char category[40];   /* 分類 */
    char name[60];       /* 品名 */
    int priceM;          /* 中杯價 */
    int priceL;          /* 大杯價，0 表示沒有大杯 */
} Drink;

Drink menu[MAX_MENU];
int menuSize = 0;

const char *SUGAR[]   = { "正常糖", "少糖", "半糖", "微糖", "無糖" };
const char *ICE[]     = { "正常冰", "少冰", "微冰", "去冰" };
const char *TOPPING[] = { "", "／加珍珠", "／加黃金珍珠", "／加焙烏龍茶凍" };

/* ===== 2. Linked List：一張訂單裡的飲料 ===== */
typedef struct Item {
    int drink;           /* 菜單編號 */
    int large;           /* 0 中杯、1 大杯 */
    int sugar, ice, topping, qty;
    int price;           /* 單杯價格（含加料） */
    struct Item *next;
} Item;

typedef struct {
    int number;          /* 取餐號碼 */
    Item *head;          /* 串列開頭 */
    int total;           /* 總金額 */
} Order;

/* 把飲料接到串列尾端 */
Item *add_item(Item *head, Item data)
{
    Item *node = (Item *)malloc(sizeof(Item)), *p;
    *node = data;
    node->next = NULL;
    if (head == NULL) return node;
    for (p = head; p->next != NULL; p = p->next) { }
    p->next = node;
    return head;
}

void print_items(Item *head)
{
    Item *p;
    for (p = head; p != NULL; p = p->next)
        printf("    %s（%s／%s／%s%s） x %d = %d 元\n", menu[p->drink].name,
               p->large ? "大杯" : "中杯", SUGAR[p->sugar], ICE[p->ice],
               TOPPING[p->topping], p->qty, p->price * p->qty);
}

void free_items(Item *head)
{
    while (head != NULL) {
        Item *next = head->next;
        free(head);
        head = next;
    }
}

/* ===== 3. Queue：等待出餐的訂單（環狀陣列） ===== */
Order queue[MAX_ORDERS];
int front = 0, rear = 0, count = 0;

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

/* ===== 輸入 ===== */
int read_int(const char *prompt, int min, int max)
{
    int x, c;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &x) == 1 && x >= min && x <= max) return x;
        if (feof(stdin)) exit(0);
        while ((c = getchar()) != '\n' && c != EOF) { }   /* 清掉錯誤輸入 */
        printf("  請輸入 %d ~ %d\n", min, max);
    }
}

/* ===== 功能 ===== */
int load_menu(void)
{
    FILE *fp = fopen("menu.txt", "r");
    if (fp == NULL) return 0;
    while (menuSize < MAX_MENU &&
           fscanf(fp, "%39s %59s %d %d", menu[menuSize].category, menu[menuSize].name,
                  &menu[menuSize].priceM, &menu[menuSize].priceL) == 4)
        menuSize++;
    fclose(fp);
    return menuSize;
}

void show_menu(void)
{
    int i;
    for (i = 0; i < menuSize; i++) {
        if (i == 0 || strcmp(menu[i].category, menu[i - 1].category) != 0)
            printf("\n  【%s】\n", menu[i].category);
        printf("  %2d. 中杯 %d", i + 1, menu[i].priceM);
        if (menu[i].priceL > 0) printf("  大杯 %d", menu[i].priceL);
        else                    printf("  大杯 --");
        printf("  %s\n", menu[i].name);
    }
    printf("\n  加料一律 +10 元：珍珠、黃金珍珠、焙烏龍茶凍\n");
}

int lastNumber = 0;      /* 上一個取餐號碼 */

void place_order(void)
{
    Order o = { 0, NULL, 0 };
    Item it;
    int d;

    if (count == MAX_ORDERS) {
        printf("  訂單已滿，請稍後再點。\n");
        return;
    }
    show_menu();
    while ((d = read_int("\n  飲料編號（0 = 點完了）：", 0, menuSize)) != 0) {
        it.drink = d - 1;
        it.large = 0;
        if (menu[it.drink].priceL > 0)
            it.large = read_int("  杯型（1=中杯 2=大杯）：", 1, 2) - 1;
        it.sugar   = read_int("  甜度（1=正常 2=少糖 3=半糖 4=微糖 5=無糖）：", 1, 5) - 1;
        it.ice     = read_int("  冰塊（1=正常 2=少冰 3=微冰 4=去冰）：", 1, 4) - 1;
        it.topping = read_int("  加料（0=不加 1=珍珠 2=黃金珍珠 3=焙烏龍茶凍）：", 0, 3);
        it.qty     = read_int("  杯數：", 1, 99);

        it.price = (it.large ? menu[it.drink].priceL : menu[it.drink].priceM)
                 + (it.topping ? 10 : 0);
        o.head = add_item(o.head, it);
        o.total += it.price * it.qty;
        printf("  已加入，目前共 %d 元\n", o.total);
    }

    if (o.head == NULL) {
        printf("  沒有點飲料，取消訂單。\n");
        return;
    }
    o.number = ++lastNumber;
    enqueue(o);
    printf("\n  點餐完成！取餐號碼 %d 號，總金額 %d 元\n", o.number, o.total);
    print_items(o.head);
}

void show_waiting(void)
{
    int i;
    if (count == 0) {
        printf("  目前沒有等待中的訂單。\n");
        return;
    }
    for (i = 0; i < count; i++) {
        Order *o = &queue[(front + i) % MAX_ORDERS];
        printf("  【%d 號】%d 元\n", o->number, o->total);
        print_items(o->head);
    }
}

void serve_order(void)
{
    Order o;
    if (count == 0) {
        printf("  目前沒有訂單。\n");
        return;
    }
    o = dequeue();
    printf("\n  >>> %d 號請取餐！<<<\n", o.number);
    print_items(o.head);
    free_items(o.head);
}

int main(void)
{
    int choice;

#ifdef _WIN32
    SetConsoleOutputCP(65001);   /* 讓 Windows 正確顯示中文 */
#endif

    if (load_menu() == 0) {
        printf("讀不到 menu.txt，請把它和程式放在同一個資料夾。\n");
        return 1;
    }

    while (1) {
        printf("\n===== 飲料店點餐系統 =====\n");
        printf(" 1. 查看菜單\n 2. 點餐\n 3. 等待中的訂單\n 4. 出餐\n 0. 離開\n");
        choice = read_int("請選擇：", 0, 4);

        if (choice == 1)      show_menu();
        else if (choice == 2) place_order();
        else if (choice == 3) show_waiting();
        else if (choice == 4) serve_order();
        else break;
    }

    while (count > 0) {          /* 釋放還沒出餐的訂單 */
        Order o = dequeue();
        free_items(o.head);
    }
    return 0;
}
