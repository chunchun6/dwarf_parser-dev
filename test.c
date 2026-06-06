#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

// 定义一个嵌套结构体
typedef struct {
    int id;
    char name[20];
    double salary;
} Employee;

// 定义包含各种数据类型的结构体
typedef struct {
    char a;                    // 字符
    short b;                   // 短整型
    int c;                     // 整型
    long d;                    // 长整型
    float e;                   // 浮点型
    double f;                  // 双精度浮点型
    bool g;                    // 布尔值
    char str[50];              // 字符数组
    int numbers[5];            // 整数数组
    Employee team[3];          // 结构体数组
    struct {
        int x;
        char y;
    } nested_struct[2];        // 数组结构体
    Employee *leader;          // 结构体指针
    int *dynamicArray;         // 动态分配的整数数组
    union {
        int u_int;
        double u_double;
        char u_str[8];
    } data_union;              // 联合体
} ComplexStruct;

// 结构体打印函数
void print_complex_struct(const ComplexStruct *cs) {
    printf("a: %c\n", cs->a);
    printf("b: %d\n", cs->b);
    printf("c: %d\n", cs->c);
    printf("d: %ld\n", cs->d);
    printf("e: %f\n", cs->e);
    printf("f: %lf\n", cs->f);
    printf("g: %d\n", cs->g);
    printf("str: %s\n", cs->str);
    
    printf("numbers: ");
    for (int i = 0; i < 5; i++) {
        printf("%d ", cs->numbers[i]);
    }
    printf("\n");

    printf("team:\n");
    for (int i = 0; i < 3; i++) {
        printf("  Employee %d -> id: %d, name: %s, salary: %.2lf\n", 
               i, cs->team[i].id, cs->team[i].name, cs->team[i].salary);
    }

    printf("nested_struct:\n");
    for (int i = 0; i < 2; i++) {
        printf("  nested_struct[%d] -> x: %d, y: %c\n", 
               i, cs->nested_struct[i].x, cs->nested_struct[i].y);
    }

    if (cs->leader) {
        printf("Leader -> id: %d, name: %s, salary: %.2lf\n",
               cs->leader->id, cs->leader->name, cs->leader->salary);
    } else {
        printf("Leader: NULL\n");
    }

    printf("Dynamic Array: ");
    if (cs->dynamicArray) {
        for (int i = 0; i < 5; i++) {
            printf("%d ", cs->dynamicArray[i]);
        }
        printf("\n");
    } else {
        printf("NULL\n");
    }

    printf("Union Values: u_int = %d, u_double = %lf, u_str = %s\n", 
           cs->data_union.u_int, cs->data_union.u_double, cs->data_union.u_str);
}

int main() {
    // 初始化结构体
    ComplexStruct cs = {
        .a = 'Z',
        .b = 100,
        .c = 2000,
        .d = 300000L,
        .e = 1.23f,
        .f = 4.5678,
        .g = true,
        .str = "Hello, Struct!",
        .numbers = {10, 20, 30, 40, 50},
        .team = {
            {1, "Alice", 50000.5},
            {2, "Bob", 60000.75},
            {3, "Charlie", 70000.25}
        },
        .nested_struct = {
            {10, 'A'},
            {20, 'B'}
        },
        .leader = NULL, // 先置空
        .dynamicArray = NULL // 先置空
    };

    // 动态分配 leader
    cs.leader = (Employee *)malloc(sizeof(Employee));
    if (cs.leader) {
        cs.leader->id = 99;
        strcpy(cs.leader->name, "Eve");
        cs.leader->salary = 99999.99;
    }

    // 动态分配整数数组
    cs.dynamicArray = (int *)malloc(5 * sizeof(int));
    if (cs.dynamicArray) {
        for (int i = 0; i < 5; i++) {
            cs.dynamicArray[i] = (i + 1) * 10;
        }
    }

    // 初始化联合体
    cs.data_union.u_int = 1234;
    strcpy(cs.data_union.u_str, "UnStr");

    // 打印结构体内容
    print_complex_struct(&cs);

    // 释放动态分配的内存
    free(cs.leader);
    free(cs.dynamicArray);

    return 0;
}