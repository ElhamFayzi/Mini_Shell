#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

char *get_input(void);
char *format_input(char *input);
void execute_command(char ***commands, int commandc, int background);

int main() {
    char *input;
    char *formatted_input;
    char *token;
    char **argv;
    char ***commands;

    int argc;
    int argv_capacity;
    int commandc;
    int pipe_valid;

    int background_process;
    int last_arg_len;
    char *last_arg;

    signal(SIGINT, SIG_IGN);        /* Ignore SIGINT signals so that the program doesn't terminate with ^c */

    while (1) {
        printf("Enter data: ");
        input = get_input();
        
        if (input == NULL) {
            break;
        }

        formatted_input = format_input(input);
        free(input);

        if (formatted_input == NULL) {
            return 1;
        }

        input = formatted_input;

        argc = 0;
        argv_capacity = 4;          /* This is just an initial capacity. argv will resize dynamically once the capacity is reached. */

        /* argv stores pointers to tokens within the input buffer. */
        argv = malloc(argv_capacity * sizeof(char *));

        if (argv == NULL) {
            free(input);
            return 1;
        }

        /* Treat spaces and tabs as delimeters */
        token = strtok(input, " \t");
        
        while (token) {
            /* Grow argv when the capacity is reached, leaving one extra position for the terminating NULL pointer at the end. */
            if (argc >= argv_capacity - 1) {
                argv_capacity *= 2;
                argv = realloc(argv, argv_capacity * sizeof(char *));

                if (argv == NULL) {
                    free(argv);
                    free(input);
                    return 1;
                }
            }

            argv[argc] = token;
            argc++;

            token = strtok(NULL, " \t");
        }

        /* Mark the ending of the array to be NULL. */
        argv[argc] = NULL;

        /* Handle the empty-line case */
        if (argc == 0) {
            free(argv);
            free(input);
            continue;
        }

        /* Check if the command should run in the background */
        background_process = 0;
        last_arg = argv[argc - 1];
        last_arg_len = strlen(last_arg);

        if (last_arg[last_arg_len - 1] == '&') {
            background_process = 1;

            /* Remove the & character */
            last_arg[last_arg_len - 1] = '\0';

            /* If & was a separate argument, remove that argument */
            if (last_arg_len == 1) {
                argv[argc - 1] = NULL;
                argc--;
            }
        }
        
        /* Handle a command consisting only of & */
        if (argc == 0) {
            free(argv);
            free(input);
            continue;
        }

        /* Handle the case where the 'exit' token is the only command typed. */
        if (strcmp(argv[0], "exit") == 0 && argc == 1) {
            printf("OK close shop and go home\n");

            free(argv);
            free(input);
            break;
        }

        commands = malloc(argc * sizeof(char **));
        if (commands == NULL) {
            free(argv);
            free(input);
            return 1;
        }

        commandc = 1;
        commands[0] = argv;

        for (int i = 0; i < argc; i++) {
            if (strcmp(argv[i], "|") == 0) {
                argv[i] = NULL;
                commands[commandc] = &argv[i + 1];
                commandc++;
            }
        }

        pipe_valid = 1;
        for (int i = 0; i < commandc; i++) {
            if (commands[i][0] == NULL) {
                pipe_valid = 0;
                break;
            }
        }

        if (!pipe_valid) {
            fprintf(stderr, "Invalid pipe syntax");
            free(commands);
            free(argv);
            free(input);
            continue;
        }

        execute_command(commands, commandc, background_process);

        free(commands);
        free(argv);
        free(input);
    }

    return 0;
}

/* Reads a complete line from stdin and expands the input buffer dynamically as needed. */
char *get_input(void) {
    char *input;
    
    int input_capacity;
    int input_parsed_length;

    input_capacity = 64;

    input = malloc(input_capacity * sizeof(char));

    if (input == NULL) {
        return NULL;
    }

    if (fgets(input, input_capacity, stdin) == NULL) {
        free(input);
        return NULL;
    }

    input_parsed_length = strlen(input);

    /* If no newline \n character was read, then the input left in stdin may be longer than the current buffer. */
    while(input_parsed_length > 0 && input[input_parsed_length - 1] != '\n') {        
        input_capacity *= 2;
        input = realloc(input, input_capacity * sizeof(char));

        /* Continues reading from stdin into input, starting immediately after the characters already read by the previous fgets(). */
        if (fgets(input + input_parsed_length, input_capacity - input_parsed_length, stdin) == NULL) { 
            break;
        }

        input_parsed_length = strlen(input);
    }

    /* Remove the newline added by fgets() and replace it with null terminator \0 so it is not part of the command. */
    if (input_parsed_length > 0 && input[input_parsed_length - 1] == '\n') {
        input[input_parsed_length - 1] = '\0';          /* Replace the \n character with null terminator \0 */
    }

    return input;
}

/* Formats the input so that there is space around pipes since the tokenizer used in main requires space around pipes */
char *format_input(char *input) {
    char *formatted_input;
    int pipec = 0;
    int j;

    for (int i = 0; i < strlen(input); i++) {
        if (input[i] == '|') {
            pipec++;
        }
    }

    formatted_input = malloc(strlen(input) + 2 * pipec + 1);

    if (formatted_input == NULL) {
        return NULL;
    }

    j = 0;
    for (int i = 0; i < strlen(input); i++) {
        if (input[i] == '|') {
            formatted_input[j++] = ' ';
            formatted_input[j++] = '|';
            formatted_input[j++] = ' ';
        }
        else {
            formatted_input[j++] = input[i];
        }
    }

    formatted_input[j] = '\0';

    return formatted_input;
}

void execute_command(char ***commands, int commandc, int background_process) {
    int pipec = commandc - 1;   /* Count of the pipes needed */
    int pipes[pipec][2];        /* An array of all the pipes needed */

    pid_t pids[commandc];       /* all pids created */
    int childrenc;              /* Count of children created */
    
    int status[commandc];

    for (int i = 0; i < pipec; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe() failed");

            /* Close previously created pipes */
            for (int j = 0; j < i; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);

            }

            return;
        }
    }

    childrenc = 0;

    for (int i = 0; i < commandc; i++) {
        pid_t pid = fork();

        if (pid == 0) {
            /* Child Process */
            if (background_process) {
                signal(SIGINT, SIG_IGN);            /* Ignore SIGINT for background processes */
            }
            else {
                signal(SIGINT, SIG_DFL);            /* Restore SIGINT signal behavior so that the foreground child processes can be terminated by ^c */
            }

            if (i > 0) {                /* Redirect stdin only if this isn't the first command */
                if (dup2(pipes[i - 1][0], fileno(stdin)) == -1) {
                    perror("dup2() failed");
                    _exit(1);
                }
            }

            if (i < commandc - 1) {     /* Redirect stdout only if this isn't the last command */
                if (dup2(pipes[i][1], fileno(stdout)) == -1) {
                    perror("dup2() failed");
                    _exit(1);
                }
            }

            for (int j = 0; j < pipec; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            execvp(commands[i][0], commands[i]);
            perror("execvp() failed");
            _exit(1);
        }
        else if (pid < 0) {
            perror("fork() failed");
            break;
        }

        pids[childrenc] = pid;
        childrenc++;
    }

    for (int i = 0; i < pipec; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    if (!background_process) {
        for (int i = 0; i < childrenc; i++) {
            waitpid(pids[i], &status[i], 0);
        }
    }
}
