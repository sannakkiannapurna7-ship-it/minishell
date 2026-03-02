/*Name:Annapurna Sannakki
  Reg_no: 25021_187
Date: 08/02/2026
Project: minishell
description:  inishell is a simplified Unix-like command-line shell written in C. It supports basic command execution, job control, and simple piping. The shell allows users to execute both builtin commands (like `cd*/



#include "main.h"

void insert_first(struct node **head, pid_t pid, const char *cmd);
char *get_command(char *input_string);
int check_command_type(char *command);
void echo(char *input_string, int status);
void fg_command();
void bg_command();
void jobs_command();
void execute_pipe(char *input_string);
pid_t shell_pgid;

int main()
{
    char prompt_string[50] = "minishell$: ";
    char input_string[1024];
    char *command;
    int type;
    int last_job_num;
    int last_status = 0;

    char *args[20];
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);

    system("clear");

    while(1)
    {
        printf("%s", prompt_string);
        fflush(stdout);

        if(fgets(input_string, sizeof(input_string), stdin) == NULL)
            continue;

        input_string[strcspn(input_string, "\n")] = '\0';

        if(strcmp(input_string, "exit") == 0)
            break;
        if (strcmp(input_string, "fg") == 0) 
	{
            fg_command();
            continue;
        }
        if(strcmp(input_string, "bg") == 0) 
	{
            bg_command();
            continue;
        }
        if(strcmp(input_string, "jobs") == 0) 
	{
            jobs_command();
            continue;
        }
	//PS1 HANDLING
        if((strncmp(input_string, "PS1=  ", 4) == 0) || (strncmp(input_string, "PS1 =", 4) == 0))	
	{
            if(strchr(input_string , ' ') != NULL) 
	    {
                printf("Error: space not allowed in PS1\n");
                continue;
            }
            if(strlen(input_string + 4) == 0) 
	    {
                printf("Error: empty prompt\n");
                continue;
            }
            strcpy(prompt_string, input_string + 4);
            strcat(prompt_string, "> ");
            continue;
        }
        //CHECK COMMAND TYPE
        command = get_command(input_string);
        if(command == NULL) 
	{
            printf("NO_COMMAND\n");
            continue;
        }
        type = check_command_type(command);
        if(type == BUILTIN)
        {
            if(strncmp(command, "echo", 4) == 0)
	    {
                echo(input_string, last_status);
	    }
            else if (strcmp(command, "pwd") == 0) 
	    {
                char cwd[1024];
                getcwd(cwd, sizeof(cwd));
                printf("%s\n", cwd);
            }
            else
	    {
                printf("BUILTIN command\n");
	    }
        }
	else if(type == EXTERNAL)
        {
		//N-PIPE
                char input_copy[1024];
                strcpy(input_copy, input_string);
                if(strchr(input_copy, '|') != NULL)
                {
                        execute_pipe(input_string);
                        continue;
                }
                int i = 0;
                char *tok = strtok(input_string, " ");
                while (tok)
               {
                    args[i++] = tok;
                    tok = strtok(NULL, " ");
               }
               args[i] = NULL;
               pid_t pid = fork();
               if(pid == 0)
               {
                    setpgid(0, 0);
                    signal(SIGINT, SIG_DFL);
                    signal(SIGTSTP,SIG_DFL);

                    execvp(args[0], args);
                    perror("exec failed");
                    exit(1);
               }
               else
               {
                    int status;

                   setpgid(pid, pid);
                   fg_pid = pid;
                   strcpy(cur_cmd, input_copy);

                   tcsetpgrp(STDIN_FILENO,getpid());
                   waitpid(pid, &status, WUNTRACED);

                   tcsetpgrp(STDIN_FILENO, shell_pgid);
                   pid = last_job_num;

                  if(WIFSTOPPED(status))
                  {
                         insert_first(&head, pid, input_copy);
                         printf("stopped : %s    [%d]\n",cur_cmd, last_job_num);
                  }
              }
         }
         else
         {
            printf("NO_COMMAND\n");
         }
     }
}

