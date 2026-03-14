#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "process_table.h"


// initializes the process table, includes a starting node for the shell itself
void init_table(process_table* list) {
    // create a pcb for the shell to be inserted into the process_table
    pcb shell_data;
    shell_data.pid = getpid();
    shell_data.state = RUNNING;
    shell_data.background = false;

    // copy the name into the pcb's name field
    strncpy(shell_data.name, "shell", MAX_NAME_LENGTH - 1);
    shell_data.name[MAX_NAME_LENGTH - 1] = '\0';

    add_process(list, shell_data); // add shell pbc to process_table
}


// add a process to the process table based on the given pcb
void add_process(process_table* list, pcb data) {
    // allocate the node to be inserted
    node *new_node = malloc(sizeof(node));
    new_node->data = data;
    new_node->next = NULL;

    // if the list is empty
    if (list->head == NULL) {
        list->head = new_node;
        return;
    }

    node *current = list->head; // temp node

    // iterate until we reach the end of the list
    while (current->next != NULL) {
        current = current->next;
    }

    // update so that the new node is the end of the list
    current->next = new_node;
}

// marks the node with a pcb with the given pid as a ghoul
// when the process is background print a message about it ending
// returns true when successful and false if the pid is invalid
bool make_process_ghoul(process_table* list, int pid) {
    // 🚧 TODO: IMPLEMENT
    node *current = list->head;
    while (current != NULL)
    {
        if (current->data.pid == pid) {
            current->data.state = GHOUL;
            
            if (current->data.background) {
                printf("%s (%d) created a ghoul!\n", current->data.name, current->data.pid);
            }
            return 1;
        }
        current = current->next;
    }
    return 0;
}

// looks over every node in the list and removes the nodes with pcbs
// that have been marked as ghouls
void smite_ghouls(process_table* list) {

    node *current = list->head;
    node *previous = NULL;

    while (current != NULL)
    {
        if (current->data.state == GHOUL) {
            if (previous == NULL) {
                list->head = current->next;
            } else {
                previous->next = current->next;
            }

            node *temp = current->next;
            free(current);
            current = temp;

        } else {
            previous = current;
            current = current->next;
        }
    }
}

// iterates over the process table and prints information about each
// of the processes, including their state, pid, and if they are in the background
void print_table(process_table* list) {

    printf("%-10s %-10s %-5s %s\n", "PID", "STATE", "BG", "NAME");
    printf("-----------------------------------------\n");

    node *current = list->head; 
    while (current != NULL) {
        char *state = (current->data.state == RUNNING) ? "RUNNING" : "GHOUL";
        char *background = (current->data.background) ? "yes" : "no";

        printf("%-10d %-10s %-5s %s\n",
            current->data.pid,
            state,
            background,
            current->data.name
        );
        current = current->next;
    }
    
}


// frees all the nodes in the table, prevents memory leaks
void free_table(process_table* list) {
    // get the beginning of the list
    node *current = list->head;

    // walk over the list free each node as we come across it
    while (current != NULL) {
        node *temp = current;
        current = current->next;
        free(temp);
    }

    // totally null out the list
    list->head = NULL;
}