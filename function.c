#include "main.h"

// Global variables
struct node *head = NULL;
pid_t pid;                 
char cur_cmd[1024];             
int last_job_num = 0;
int job_count = 0;
int job_num;
pid_t fg_pid = 0;

//check command internal external builtin
int check_command_type(char *command)
{
    if (command == NULL)
        return NO_COMMAND;

    while (*command == ' ')
        command++;

    if (*command == '\0')
        return NO_COMMAND;

    if (strncmp(command, "cd", 2) == 0 &&  (command[2] == ' ' || command[2] == '\0'))
    {
        return BUILTIN;
    }
    if (strncmp(command, "exit", 4) == 0 && (command[4] == ' ' || command[4] == '\0'))
    {
        return BUILTIN;
    }
    if (strncmp(command, "pwd", 3) == 0 && (command[3] == ' ' || command[3] == '\0'))
    {
        return BUILTIN;
    }
    if(strncmp(command, "echo", 4) == 0 && (command[4] == ' ' || command[4] == '\0'))
    {
        return BUILTIN;
    }
    return EXTERNAL;
}

//PS1 VALIDATION AND HANDLING
void scan_input(char *prompt, char *input_string)
{
    system("clear");

    while (1)
    {
        printf("%s", prompt);
        fflush(stdout);

        if (fgets(input_string, 1024, stdin) == NULL)
            continue;

        input_string[strcspn(input_string, "\n")] = '\0';

        if (strcmp(input_string, "exit") == 0)
            break;

        if ((strncmp(input_string, "PS1=  ", 4) == 0) || (strncmp(input_string, "PS1 =", 4) == 0))
        {
            if (strchr(input_string, ' ') != NULL)
            {
                printf("Error: space not allowed in PS1\n");
                continue;
            }

            if (strlen(input_string + 4) == 0)
            {
                printf("Error: empty prompt\n");
                continue;
            }

            strcpy(prompt, input_string + 4);
            strcat(prompt, "> ");
            continue;
        }
    }
}
//get command like ls and ls -l output
char *get_command(char *input_string)
{
    static char command[50];
    int i = 0;

    if (input_string == NULL)
        return NULL;

    
    while(*input_string == ' ')
        input_string++;

  
    while(*input_string != ' ' && *input_string != '\0')
    {
        command[i++] = *input_string;
        input_string++;
    }
    command[i] = '\0';
    return command;
}

//echo commands op checking
void echo(char *input_string, int status)
{
    char *arg = strchr(input_string, ' ');
    if(arg == NULL)
    {
        printf("\n");
        return;
    }
    arg++;
    if(strcmp(arg, "$$") == 0)
    {
        printf("%d\n", getpid());
    }
    else if(strcmp(arg, "$?") == 0)
    {
        printf("%d\n", status);
    }
    else if(!strcmp(arg, "$SHELL") == 0)
    {
        printf("%s\n", getenv("SHELL"));
    }
}

// command output checking pwd cd echo and exit
void execute_internal_commands(char *input_string)
{
    int last_status = 0;
    if(strncmp(input_string, "cd", 2) == 0)
    {
        char *path = input_string + 2;

        while(*path == ' ')
            path++;

        if(*path == '\0')
        {
            printf("cd: missing argument\n");
            return;
        }
        if(chdir(path) != 0)
        {
            perror("cd");
            return;
        }
        else
        {
            last_status = 0;
        }
    }
    else if(strcmp(input_string, "pwd") == 0)
    {
        char cwd[1024];

        if(getcwd(cwd, sizeof(cwd)) != NULL)
        {
            printf("%s\n", cwd);
            last_status = 0;
        }
        else
        {
            perror("pwd");
            last_status = 1;
        }
    }
    else if(strncmp(input_string, "echo", 4) == 0)
    {
        char *msg = input_string + 4;

        while(*msg == ' ')
            msg++;
        if(strcmp(msg, "$?") == 0)
        {
            printf("%d\n", WEXITSTATUS(last_status));
        }
        else
        {
            printf("%s\n", msg);
        }
        last_status = 0;
    }
    else if(strcmp(input_string, "exit") == 0)
    {
        exit(0);
  }
}

//extract external command pipe n-pipe without pipe
void extract_external_commands(char **external_commands)
{
    char input[1024];
    char temp[1024];
    char *args[64];
    char *commands[16];
    char *path = NULL;
    char *token;
    int i, j;

    /* GET PATH*/
    for(j = 0; environ[j] != NULL; j++)
    {
        if (strncmp(environ[j], "PATH=", 5) == 0)
        {
            path = environ[j] + 5;
            break;
        }
    }

    if(path)
    {
        char *copy = strdup(path);
        i = 0;
        token = strtok(copy, ":");
        while(token)
        {
            external_commands[i++] = strdup(token);
            token = strtok(NULL, ":");
        }
        external_commands[i] = NULL;
        free(copy);
    }

    /*  READ INPUT*/
    if(!fgets(input, sizeof(input), stdin))
        return;

    input[strcspn(input, "\n")] = '\0';
    strcpy(temp, input);

    /*NO PIPE  */
    if(strchr(temp, '|') == NULL)
    {
        pid_t pid;
        int k = 0;

        args[k] = strtok(temp, " ");
        while(args[k] != NULL)
	{
		k++;
                args[++k] = strtok(NULL, " ");
	}

	if(args[0] == NULL)
		return;

        pid = fork();
        if(pid < 0)
        {
            perror("fork");
            return;
        }
        if(pid == 0)
        {
            execvp(args[0], args);
            perror("execvp");
            exit(1);
        }
        else
        {
            waitpid(pid, NULL, 0);
        }
        return;
    }
     /*  PIPE LOGIC */

    char input_string[1024];
    strcpy(temp, input_string);

    int n = 0;
    commands[n++] = strtok(temp, "|");
    while ((commands[n] = strtok(NULL, "|")) != NULL)
    n++;
    int fd[n - 1][2];
    for(int i = 0; i < n - 1; i++)
    {
        if(pipe(fd[i]) < 0)
        {
             perror("pipe");
             return;
        }
    }
     for(int i = 0; i < n; i++)
     {
        pid_t pid = fork();
        if(pid < 0)
        {
             perror("fork");
             return;
        }
        if(pid == 0)
        {
             int k = 0;
             args[k] = strtok(commands[i], " ");
             while(args[k])
             {
                  args[++k] = strtok(NULL, " ");
             }
             if(args[0] == NULL)
              exit(0);
             if(i == 0)
             {
                  dup2(fd[i][1], STDOUT_FILENO);
             }
             else if (i == n - 1)
             {
                  dup2(fd[i - 1][0], STDIN_FILENO);
             }
             else
             {
                   dup2(fd[i - 1][0], STDIN_FILENO);
                   dup2(fd[i][1], STDOUT_FILENO);
             }
             for(int j = 0; j < n - 1; j++)
             {
                   close(fd[j][0]);
                   close(fd[j][1]);
             }
             execvp(args[0], args);
             perror("execvp");
             exit(1);
      }
   }
   /* parent closes pipes */
   for(int i = 0; i < n - 1; i++)
   {
        close(fd[i][0]);
        close(fd[i][1]);
   }
   /* wait for all children */
    for(int i = 0; i < n; i++)
    wait(NULL);
}   

//insert first using linkedlist
void insert_first(struct node **head, pid_t pid, const char *cmd)
{
    struct node *new_node = malloc(sizeof(struct node));
    if(!new_node)
    {
        perror("malloc failed");
        return;
    }
    job_count++;
    new_node->job_num = job_count;
     
    new_node->pgid = pid;
    new_node->state = STOPPED;

    strncpy(new_node->cmd, cmd, sizeof(new_node->cmd)-1);
    new_node->cmd[sizeof(new_node->cmd)-1] = '\0';

    new_node->next = *head;
    *head = new_node;

    last_job_num = new_node->job_num;
}
//signal handling
void signal_handler(int sig_num)
{
    if (fg_pid > 0)  
    {
        if (sig_num == SIGINT)
	{
            kill(fg_pid, SIGINT); 
	}  
        else if(sig_num == SIGTSTP)
	{
            kill(fg_pid, SIGTSTP);  
	}
    }
    else if (sig_num == SIGINT)
    {
        write(STDOUT_FILENO, "\n", 1);
    }
}

//jobs control
void jobs_command()
{
    struct node *temp = head;

    while (temp)
    {
      printf("[%d] %s %s [%d]\n", temp->job_num,(temp->state == STOPPED) ? "Stopped" : "Running",temp->cmd,temp->pgid);
        temp = temp->next;
    }
}

//fg command
void fg_command()
{
    if (head == NULL)
    {
        printf("fg: no current job\n");
        return;
    }
    struct node *job = head;
    pid_t pgid = job->pgid;
    int status;
    fg_pid = pgid;

    tcsetpgrp(STDIN_FILENO, pgid);

    kill(-pgid, SIGCONT);
    printf("%s   %d\n",job->cmd, job->pgid);
    head = head->next;    
    free(job);
  
}

//bg command 
void bg_command()
{
    if(head == NULL) 
    {
	    printf("No stopped jobs\n"); 
	    return; 
    }
    struct node *temp = head;
    kill(temp->pgid, SIGCONT);
    printf("[%d]+ %s &\n", temp->job_num, temp->cmd);
}

//pipe execution
void execute_pipe(char *input)
{
    char temp[1024];
    strcpy(temp, input);
    char *commands[10];
    char *args[20];
    int n = 0;

    /* split commands by | */
    commands[n++] = strtok(temp, "|");
    while ((commands[n] = strtok(NULL, "|")) != NULL)
        n++;

    /* create pipes */
    int fd[n - 1][2];
    for (int i = 0; i < n - 1; i++)
    {
        if (pipe(fd[i]) < 0)
        {
            perror("pipe");
            return;
        }
    }
    /* fork for each command */
    for (int i = 0; i < n; i++)
    {
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
            return;
        }
        if (pid == 0)
        {
            /* tokenize command */
            int k = 0;
            args[k] = strtok(commands[i], " ");
            while (args[k])
                args[++k] = strtok(NULL, " ");

            if (args[0] == NULL)
                exit(0);

            /* first command */
            if (i == 0)
            {
                dup2(fd[i][1], STDOUT_FILENO);
            }
            /* last command */
            else if (i == n - 1)
            {
                dup2(fd[i - 1][0], STDIN_FILENO);
            }
            /* middle command */
            else
            {
                dup2(fd[i - 1][0], STDIN_FILENO);
                dup2(fd[i][1], STDOUT_FILENO);
            }

            /* close all pipe fds */
            for (int j = 0; j < n - 1; j++)
            {
                close(fd[j][0]);
                close(fd[j][1]);
            }
            execvp(args[0], args);
            perror("execvp");
            exit(1);
        }
    }
    /* parent closes pipes */
    for (int i = 0; i < n - 1; i++)
    {
        close(fd[i][0]);
        close(fd[i][1]);
    }
    for (int i = 0; i < n; i++)
        wait(NULL);
}

