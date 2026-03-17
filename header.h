/*========================================================
  header.h
  Common header file for custom shell implementation
========================================================*/

#ifndef HEADER_H
#define HEADER_H

/*---------------- Standard Header Files ----------------*/
#include <stdio.h>      // Standard input-output functions
#include <string.h>     // String handling functions
#include <stdlib.h>     // Memory allocation, exit(), etc.
#include <stdio_ext.h>  // GNU extension (__fpurge)
#include <sys/types.h>  // Data types used in system calls
#include <sys/stat.h>   // File status information
#include <fcntl.h>      // File control options
#include <unistd.h>     // POSIX API (fork, exec, read, write)
#include <signal.h>     // Signal handling
#include <sys/wait.h>   // wait(), waitpid()

/*---------------- Command Type Definitions --------------*/
#define BUILTIN     1   // Built-in shell command
#define EXTERNAL    2   // External command
#define NO_COMMAND  3   // Invalid or empty command

/*---------------- ANSI Color Codes ----------------------*/
#define ANSI_COLOR_RED     "\x1b[31m"   // Red text
#define ANSI_COLOR_GREEN   "\x1b[32m"   // Green text
#define ANSI_COLOR_YELLOW  "\x1b[33m"   // Yellow text
#define ANSI_COLOR_BLUE    "\x1b[34m"   // Blue text
#define ANSI_COLOR_MAGENTA "\x1b[35m"   // Magenta text
#define ANSI_COLOR_CYAN    "\x1b[36m"   // Cyan text
#define ANSI_COLOR_RESET   "\x1b[0m"    // Reset color

/*---------------- Linked List Structure -----------------
  Used to store background process information
--------------------------------------------------------*/
typedef struct slist
{
    int Pid;                // Process ID
    int count;              // Job count or process number
    char *cmd;              // Command name
    struct slist *link;     // Pointer to next node
} Slist;

/*---------------- Function Declarations ----------------*/

/* Reads user input from terminal */
void scan_input(char *prompt, char *input_string);

/* Extracts the command from input string */
char *get_command(char *input_string);

/* Copies or updates the shell prompt */
void copy_change(char *prompt, char *input_string);

/* Checks whether command is built-in or external */
int check_command_type(char *command, char **external_commands);

/* Handles echo command with exit status */
void echo(char *input_string, int status);

/* Executes built-in shell commands */
void execute_internal_commands(char *input_string);

/* Signal handler for SIGINT, SIGTSTP, etc. */
void signal_handler(int sig_num);

/* Extracts available external commands */
void extract_external_commands(char **external_commands);

/* Executes external commands using fork & exec */
void execute_external_commands(char *input_string);

/* Deletes the first node in linked list */
void delete_first();

/* Prints the linked list of background processes */
void print_linked_list();

#endif  // HEADER_H
