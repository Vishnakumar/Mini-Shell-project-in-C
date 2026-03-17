/*------------------------------------------
  commands.c
  Handles command parsing and execution
------------------------------------------*/

#include "header.h"

/*---------------- External Variables ----------------*/

// Stores exit status of last executed child
extern int status;

// Head of linked list storing stopped background jobs
extern Slist *head;

/*---------------- Built-in Commands List ----------------
  Commands handled internally by the shell
--------------------------------------------------------*/
char *builtins[] = {
    "bg","echo", "printf", "read", "cd", "pwd", "pushd", "popd",
    "dirs", "let", "eval","jobs","set", "unset", "export",
    "declare", "typeset", "readonly", "getopts", "source","fg",
    "exit", "exec", "shopt", "caller", "true", "type", "hash",
    "bind", "help", NULL
};

/*--------------------------------------------------------
  get_command()
  Extracts the command name from input string
  Example:
    input: "ls -l /home"
    output: "ls"
--------------------------------------------------------*/
char* get_command(char *input_string)
{
    int count = 0;

    // Count characters until space or end of string
    for(int i = 0; input_string[i] != 0; i++)
    {
        if(input_string[i] == ' ')
            break;
        count++;
    }

    // Allocate memory for command
    char *dup = malloc(count + 1);

    // Copy command into new buffer
    for(int i = 0; i < count; i++)
    {
        dup[i] = input_string[i];
    }

    dup[count] = 0;   // Null terminate string
    return dup;
}

/*--------------------------------------------------------
  check_command_type()
  Determines whether the command is:
  - BUILTIN
  - EXTERNAL
  - NO_COMMAND
--------------------------------------------------------*/
int check_command_type(char *command, char **external_commands)
{
    // Check built-in commands
    for(int i = 0; builtins[i] != NULL; i++)
    {
        if(strcmp(command, builtins[i]) == 0)
        {
            return BUILTIN;
        }
    }

    // Check external commands list
    for(int i = 0; i < 153; i++)
    {
        if(strcmp(command, external_commands[i]) == 0)
        {
            return EXTERNAL;
        }
    }

    return NO_COMMAND;
}

/*--------------------------------------------------------
  extract_external_commands()
  Reads external commands from ext_cmd.txt
  and stores them in an array
--------------------------------------------------------*/
void extract_external_commands(char **external_commands)
{
    char ch;
    char buffer[50];
    int i = 0, j = 0;

    // Open file containing external commands
    int fd = open("ext_cmd.txt", O_RDONLY);

    // Read file character by character
    while(read(fd, &ch, 1) == 1)
    {
        // Ignore carriage return
        if(ch == '\r')
            continue;

        // New line indicates end of one command
        if(ch == '\n')
        {
            buffer[i] = 0;
            char *dup = malloc(strlen(buffer) + 1);
            strcpy(dup, buffer);
            external_commands[j++] = dup;
            i = 0;
            continue;
        }

        buffer[i++] = ch;
    }

    // Mark end of external command list
    external_commands[j + 1] = NULL;
}

/*--------------------------------------------------------
  execute_internal_commands()
  Executes built-in shell commands
--------------------------------------------------------*/
void execute_internal_commands(char *input_string)
{
    // Exit shell
    if(strcmp("exit", input_string) == 0)
    {
        exit(0);
    }

    // Print current working directory
    else if(strcmp("pwd", input_string) == 0)
    {
        char buffer[50];
        getcwd(buffer, 50);
        printf("%s\n", buffer);
    }

    // Change directory
    else if(strncmp("cd", input_string, 2) == 0)
    {
        chdir(input_string + 3);
        char buffer[50];
        getcwd(buffer, 50);
        printf("%s\n", buffer);
    }

    // Print shell PID
    else if(strcmp("echo $$", input_string) == 0)
    {
        printf("%d\n", getpid());
    }

    // Print exit status of last command
    else if(strcmp("echo $?", input_string) == 0)
    {
        if(WIFEXITED(status))
            printf("%d\n", WEXITSTATUS(status));
        else
            printf("%d\n", WEXITSTATUS(status));
    }

    // Print shell path
    else if(strcmp("echo $SHELL", input_string) == 0)
    {
        printf("%s\n", getenv("SHELL"));
    }

    // Display stopped jobs
    else if(strcmp("jobs", input_string) == 0)
    {
        print_linked_list();
    }

    // Bring job to foreground
    else if(strcmp("fg", input_string) == 0)
    {
        kill(head->Pid, SIGCONT);
        waitpid(head->Pid, NULL, 0);
        delete_first();
    }

    // Resume job in background
    else if(strcmp("bg", input_string) == 0)
    {
        if(head != NULL)
        {
            kill(head->Pid, SIGCONT);
            printf("[%d]+ %s &\n", head->count, head->cmd);
            delete_first();
        }
        else
        {
            printf("-bash: bg: current: no such job\n");
        }
    }
}

/*--------------------------------------------------------
  execute_external_commands()
  Executes external commands with or without pipes
--------------------------------------------------------*/
void execute_external_commands(char *input_string)
{
    int space_count = 1, pipe_flag = 0, space_flag = 0;

    // Count spaces and detect pipes
    for(int i = 0; input_string[i] != 0; i++)
    {
        if(input_string[i] == ' ')
            space_count++;
        if(input_string[i] == '|')
            pipe_flag = 1;
    }

    space_count++;
    char *arr[space_count];
    char buffer[50];
    int j = 0, k = 0;

    // Split input string into arguments
    for(int i = 0; i <= strlen(input_string); i++)
    {
        if(input_string[i] == ' ' || input_string[i] == 0)
        {
            space_flag = 1;
            buffer[j] = 0;
            j = 0;
            arr[k] = malloc(strlen(buffer) + 1);
            strcpy(arr[k], buffer);
            k++;
            if(input_string[i] == 0)
                break;
            continue;
        }
        buffer[j++] = input_string[i];
    }

    if(space_flag == 0)
        arr[k++] = input_string;

    arr[k] = NULL;

    // Execute without pipe
    if(pipe_flag == 0)
    {
        execvp(arr[0], arr);
    }
    else
    {
        // Pipe handling
        int cmd[space_count - 1], pipe_count = 0, count = 1;
        cmd[0] = 0;

        // Identify pipe positions
        for(int i = 0; i < space_count - 1; i++)
        {
            if(strcmp(arr[i], "|") == 0)
            {
                arr[i] = NULL;
                cmd[count++] = i + 1;
                pipe_count++;
            }
        }

        int fd[2];
        count = 0;

        // Create pipeline
        for(int i = 0; i <= pipe_count; i++)
        {
            if(i != pipe_count)
                pipe(fd);

            int pid1 = fork();

            if(pid1 > 0)
            {
                wait(NULL);
                if(i != pipe_count)
                {
                    dup2(fd[0], 0);
                    close(fd[0]);
                    close(fd[1]);
                }
            }
            else if(pid1 == 0)
            {
                if(i != pipe_count)
                {
                    dup2(fd[1], 1);
                    close(fd[0]);
                }
                execvp(arr[cmd[count]], arr + cmd[count]);
            }
            count++;
        }
    }
    exit(0);
}

/*--------------------------------------------------------
  print_linked_list()
  Displays stopped background jobs
--------------------------------------------------------*/
void print_linked_list()
{
    if(head == NULL)
    {
        printf("No jobs\n");
        return;
    }

    Slist *temp = head;
    int count = 1;

    while(temp)
    {
        printf("[%d]   Stopped             %s\n",
               count++, temp->cmd);
        temp = temp->link;
    }
}

/*--------------------------------------------------------
  delete_first()
  Removes first job from job list
--------------------------------------------------------*/
void delete_first()
{
    Slist *temp = head;
    head = head->link;
    free(temp);
}
