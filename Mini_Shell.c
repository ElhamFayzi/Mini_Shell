#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *get_input(void);

int main() {
    char *input;
    char *token;
    char **argv;

    int argc;
    int argv_capacity;

    while (1) {
        printf("Enter data: ");
        input = get_input();
        
        if (input == NULL) {
            break;
        }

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

        /* Handle the case where the 'exit' token is typed. */
        if (strcmp(argv[0], "exit") == 0) {
            printf("OK close shop and go home\n");

            free(argv);
            free(input);
            break;
        }

        for (int i = 0; i < argc; i++) {
            printf("argv[%d] %s\n", i, argv[i]);
        }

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