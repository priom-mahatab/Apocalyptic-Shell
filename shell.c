#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h> 
#include <sys/wait.h>
#include <string.h>
#include <stdbool.h>

#include "process_table.h"

#define MAX_INPUT_LEN 1024 // max input length
// allowed global process_table structure, notice is NOT a pointer
process_table table;
static int builtin_id_counter = 1; // process pid counter for built-in process

// sets the pcb struct for built-in commands and returns pcb
pcb handle_pcb_built_in_commands(char **args, int counter) {
    pcb p;
    strcpy(p.name, args[0]);
    p.pid = counter++;
    p.state = GHOUL;
    p.background = false;
    return p;
}

// sets the pcb struct for non built-in commands and returns pcb
pcb handle_pcb_external(char **args, pid_t pid, bool is_background) {
    pcb p;
    strcpy(p.name, args[0]);
    p.pid = pid;
    p.state = RUNNING;
    p.background = is_background;
    return p;
}

// handles the SIGCHILD command that is sent to the parent whenever a child ends
void handler(int sig) {
    int status;
    pid_t pid;

    
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // keeps looping as long as it finds a dead process. exits when there is no more dead process (WNOHANG returns 0)
        // make_process_ghoul makes the child with the pid a ghoul
        // we must reap every dead process because we cannot coalesce multiple SIGCHILD signals into one

        make_process_ghoul(&table, pid);
        fflush(stdout); // makes prints happen (semi) synchronously
    }
}

// takes in a string and returns an array of strings that are the "arguments" from
// the given input which is the full command line (including the name of the command)
// Important: returned char** is null terminated, allows us to easily get the number of arguments later
char** gather_command_line_arguments(const char* input) {
    char *copy = strdup(input); 
    int capacity = 10; // the starting capacity, can update later
    int count = 0;

    char** command_line = malloc(sizeof(char*) * capacity);

    char* arg = strtok(copy, " \t\n");

    while (arg != NULL) {
        // need to double the size of the array because we have reached the capacity
        if (count >= capacity) {
            capacity *= 2;

            // realloc, allocates space and copies over existing memory
            command_line = realloc(command_line, sizeof(char*) * capacity);
        }

        command_line[count++] = strdup(arg);
        arg = strtok(NULL, " \t\n");
    }

    command_line[count] = NULL;   // null terminate array

    free(copy);
    return command_line;
}

// returns the number of arguments in the command line (array of strings)
// assumption: command_line is null terminated
int command_line_args_count(char** command_line) {
    int count = 0;

    if (command_line == NULL) return 0;

    while (command_line[count] != NULL) {
        count++;
    }

    return count;
}


// walks over command line (array of strings) and frees every argument then frees the commmand line itself
void free_command_line_args(char** command_line) {
    if (command_line == NULL) return;

    for (int i = 0; command_line[i] != NULL; i++) {
        free(command_line[i]);
    }
    
    free(command_line);
}

// takes in the command line array of strings and determines if it should be
// run in the background, the command line ends in & when a command should
// be run in the background. The & will be removed when it is a background process.
bool is_background(char** command_line) {

    int is_background = 0;
    int i = 0;
    // loops until we reach the end of the array of strings from the command line input
    while (command_line[i] != NULL)
    {
        i++;
    }

    if (i > 0 && strcmp(command_line[i-1], "&") == 0) {
        is_background = 1; // set is_background to true
        free(command_line[i-1]); // free up the block from &
        command_line[i-1] = NULL; // set that block to NULL
    }

    return is_background;
}

int main() {

    signal(SIGCHLD, handler); // register to SIGCHLD handler with our custom handler
    table.head = NULL;
    init_table(&table);

    int arg_count;

    char input[MAX_INPUT_LEN]; // array of chars for maximum input length
    while (1) { // infinite loop
        printf("\nApocalypse > ");
        char *result = fgets(input, MAX_INPUT_LEN, stdin); // read full line of text

        if (result == NULL) {
            break; // quit the loop if fgets returns NULL
        }

        char** args = gather_command_line_arguments(input);
        arg_count = command_line_args_count(args);

        if (arg_count == 0) {
            free_command_line_args(args);
            continue; // re run the loop if the input is empty
        }

        bool background = is_background(args);

        // handling built-in commands
        if (strcmp(args[0], "exit") == 0) { // if args[0] == "exit"
            printf("The apocalypse is ending...\n");
            free_command_line_args(args); // free args array
            break; // break the loop (terminate the terminal)
        }

        else if (strcmp(args[0], "ps") == 0) { // if args[0] == "ps"
            pcb ps_pcb = handle_pcb_built_in_commands(args, builtin_id_counter++); // get the pcb for "ps"
            add_process(&table, ps_pcb); // add ps to process table
            print_table(&table); // print the process table
            free_command_line_args(args); // free args array
        }

        else if (strcmp(args[0], "smite") == 0) { // if args[0] == "smite"
            pcb smite_pcb = handle_pcb_built_in_commands(args, builtin_id_counter++); // get the pcb for "smite"
            add_process(&table, smite_pcb); // add smite to process table
            smite_ghouls(&table); // remove GHOUL processes
            free_command_line_args(args); // free args array
        }

        // handling external commands
        else {
            pid_t pid = fork(); // spawn a single child process

            // unsuccessful fork
            if (pid == -1) {
                perror("fork");
                free_command_line_args(args);
                exit(EXIT_FAILURE);
            }

            // child
            else if (pid == 0) {
                fflush(stdout);
                execvp(args[0], args); // replace the args[0] with args
                perror("execvp"); // runs if exec fails
                free_command_line_args(args);
                exit(EXIT_FAILURE);
            }
            
            // parent
            else {
                pcb parent_pcb = handle_pcb_external(args, pid, background);
                add_process(&table, parent_pcb);

                if (!background) { // if not background
                    int status;
                    waitpid(parent_pcb.pid, &status, 0); // wait for the child to finish
                    make_process_ghoul(&table, parent_pcb.pid); // make the process GHOUL after finishing
                } else {
                    printf("[%s in background with pid %d]\n", parent_pcb.name, parent_pcb.pid); // print the background message
                }
            }
        free_command_line_args(args); // free to prevent memory leak
        }
    }

    free_table(&table);
    return 0; // exited successfully
}