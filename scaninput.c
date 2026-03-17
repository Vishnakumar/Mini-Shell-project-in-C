// Scan input: main loop of the shell which reads user commands,
// identifies their type, and executes them accordingly

#include "header.h"

extern int pid;     // Global process ID used for child processes
int status;         // Stores child process exit/status information

void scan_input(char *prompt, char *input_string)
{
    char *external_commands[153];   // Array to store available external commands

    // Register signal handlers for Ctrl+C, Ctrl+Z, and child termination
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    signal(SIGCHLD, signal_handler);

    // Extract all external commands from system PATH
    extract_external_commands(external_commands);

    // Infinite loop to keep shell running
    while(1)
    {
        int flag = 0;   // Used to detect invalid PS1 format

        // Display shell prompt
        printf("%s", prompt);

        // Read full input line until newline
        int type = scanf("%[^\n]", input_string);
        getchar();   // Consume leftover newline character

        // Check if user is trying to change the prompt (PS1)
        if(strncmp(input_string, "PS1=", 4) == 0)
        {
            // Validate PS1 input (spaces in between are not allowed)
            for(int i = 4; input_string[i] != 0; i++)
            {
                if(input_string[i] == ' ' && input_string[i + 1] != 0)
                {
                    printf("command not found!\n");
                    flag = 1;
                    break;
                }
            }

            // If invalid PS1 format, skip execution
            if(flag == 1)
                continue;

            // Remove trailing space if present
            if(input_string[strlen(input_string) - 1] == ' ')
                input_string[strlen(input_string) - 1] = 0;

            // Update shell prompt
            strcpy(prompt, input_string + 4);
        }
        else
        {
            // Extract command name from input string
            char *cmd = get_command(input_string);

            // Determine whether command is BUILTIN or EXTERNAL
            int type = check_command_type(cmd, external_commands);

            if(type == BUILTIN)
            {
                // Execute internal shell command
                execute_internal_commands(input_string);
            }
            else if(type == EXTERNAL)
            {
                // Create a new process for external command
                pid = fork();

                if(pid > 0)
                {
                    // Parent process waits for child to complete or stop
                    waitpid(pid, &status, WUNTRACED);
                    pid = 0;
                }
                else if(pid == 0)
                {
                    // Child process: restore default signal behavior
                    signal(SIGINT, SIG_DFL);
                    signal(SIGTSTP, SIG_DFL);

                    // Execute external command
                    execute_external_commands(input_string);
                }
            }
            else if(input_string[0] != 0)
            {
                // Command is neither builtin nor external
                printf("No command!\n");
            }
        }

        // Clear input buffer for next command
        input_string[0] = 0;
    }
}
