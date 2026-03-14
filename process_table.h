#include <stdbool.h>

#define MAX_NAME_LENGTH 20
#define RUNNING 0
#define GHOUL 1

typedef struct {
    char name[MAX_NAME_LENGTH];
    int pid;
    int state;
    bool background;
} pcb;

typedef struct node {
    pcb data;
    struct node *next;
} node;

typedef struct {
    node* head;
} process_table; // Note: a singly linked list

void init_table(process_table* list);

void add_process(process_table* list, pcb data);

bool make_process_ghoul(process_table* list, int pid);

void smite_ghouls(process_table* list);

void print_table(process_table* list);

void free_table(process_table* list);