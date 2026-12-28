#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_ARGS 64
#define MAX_HISTORY 100

char *history[MAX_HISTORY];
int history_count = 0;

void add_history(const char *line) {
    if (history_count == MAX_HISTORY) {     // doluysa en eskiyi sil
        free(history[0]);
        memmove(&history[0], &history[1],
                (MAX_HISTORY - 1) * sizeof(char *));
        history_count--;
    }
    char *kopya = strdup(line);
    if (kopya != NULL)
        history[history_count++] = kopya;
}

int main(void) {
    char *line = NULL;
    size_t cap = 0;

    while (1) {
        printf("tmshell> ");
        fflush(stdout);

        // 1. readline
        if (getline(&line, &cap, stdin) == -1)
            break;                      // Ctrl+D

        line[strcspn(line, "\n")] = '\0';   // remove trailing newline
        if (line[0] != '\0')
            add_history(line);

        // 2. Separate the line into arguments
        char *args[MAX_ARGS];
        int n = 0;
        char *word = strtok(line, " \t\n");
        while (word != NULL && n < MAX_ARGS - 1) {
            args[n++] = word;
            word = strtok(NULL, " \t\n");
        }
        args[n] = NULL;                 // execvp understand NULL-terminated array
        if (n == 0)
            continue;                   // null command, just enter pressed

        // Handle built-in commands
        if (strcmp(args[0], "cd") == 0) {
            char *target = args[1];
            if (target == NULL)
                target = getenv("HOME");
            if (target == NULL)
                fprintf(stderr, "cd: HOME tanimli degil\n");
            else if (chdir(target) != 0)
                perror("cd");
            continue;
        }
    
        if (strcmp(args[0], "exit") == 0)
            break;
        

        if (strcmp(args[0], "history") == 0) {
            for (int k = 0; k < history_count; k++)
                printf("%d  %s\n", k + 1, history[k]);
            continue;
        }
    
        // 3. fork and execvp
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
        } else if (pid == 0) {          // child
            execvp(args[0], args);
            perror(args[0]);
            _exit(127);
        } else {                        // parent
            waitpid(pid, NULL, 0);
        }
    }

    free(line);
    printf("\n");
    return 0;
}
