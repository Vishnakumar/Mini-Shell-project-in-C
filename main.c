/*------------------------------------------
  main.c
  Entry point of the mini shell
------------------------------------------*/

#include "header.h"

/*---------------- Global Variables ----------------*/

// Default shell prompt
char prompt[25] = "minishell$: ";

// Stores the current input command
char input_cmd[25];

// Holds PID of the currently running child process
int pid;

// Exit/status of child process (defined in another file)
extern int status;

// Head pointer for linked list storing stopped background jobs
Slist *head = NULL;

/*---------------- Main Function ----------------*/

int main()
{
    // Clear the terminal screen
    system("clear");

    // Start shell input loop
    scan_input(prompt, input_cmd);
}

/*---------------- Signal Handler ----------------
  Handles:
  - SIGINT  (Ctrl + C)
  - SIGTSTP (Ctrl + Z)
  - SIGCHLD (Child process termination)
------------------------------------------------*/

void signal_handler(int signum)
{
    /*---------- SIGINT : Ctrl + C ----------*/
    if(signum == SIGINT)
    {
        // If no child process is running
        if(pid == 0)
        {
            // Just move to new line and reprint prompt
            printf("\n%s", prompt);
            fflush(stdout);
        }
        else
        {
            // Child process exists, send newline only
            printf("\n");
        }
    }

    /*---------- SIGTSTP : Ctrl + Z ----------*/
    if(signum == SIGTSTP)
    {
        // If no child process is running
        if(pid == 0)
        {
            // Reprint prompt
            printf("\n%s", prompt);
            fflush(stdout);
        }
        else
        {
            // Allocate memory for new stopped job node
            Slist *new = malloc(sizeof(Slist));

            // Store stopped process information
            new->Pid = pid;
            new->count = 1;

            // Store command name
            new->cmd = malloc(strlen(input_cmd) + 1);
            strcpy(new->cmd, input_cmd);

            new->link = NULL;

            // Insert job into linked list
            if(head == NULL)
            {
                head = new;
            }
            else
            {
                // Increment job count and insert at beginning
                new->count = head->count + 1;
                new->link = head;
                head = new;
            }

            // Display job stopped message
            printf("\n[%d]+     stopped              %s\n",
                   new->count, new->cmd);
        }

        /*---------- SIGCHLD : Child Exit ----------*/
        if(signum == SIGCHLD)
        {
            // Reap terminated child without blocking
            waitpid(-1, &status, WNOHANG);
        }
    }
}
