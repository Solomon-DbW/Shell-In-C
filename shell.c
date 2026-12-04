#include <sys/wait.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define LSH_TOK_BUFSIZE 64
#define LSH_TOKEN_DELIM " \t\r\n\a"

/*
 * Function prototypes
 */
void lsh_loop(void);
char *lsh_read_line(void);
char **lsh_split_line(char *line);
int lsh_launch(char **args);
int lsh_execute(char **args);

int lsh_cd(char **args);
int lsh_help(char **args);
int lsh_exit(char **args);

/*
 * Built-in shell commands
 */
char *builtin_str[] = {
    "cd",
    "help",
    "exit"
};

int (*builtin_func[]) (char **) = {
    &lsh_cd,
    &lsh_help,
    &lsh_exit
};

int lsh_num_builtins(void)
{
    return sizeof(builtin_str) / sizeof(char *);
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    lsh_loop();

    return EXIT_SUCCESS;
}

void lsh_loop(void)
{
    char *line;
    char **args;
    int status;

    do {
        printf("|>");

        line = lsh_read_line();
        args = lsh_split_line(line);
        status = lsh_execute(args);

        free(line);
        free(args);
    } while (status);
}

char *lsh_read_line(void)
{
    char *line = NULL;
    size_t bufsize = 0;
    ssize_t length = getline(&line, &bufsize, stdin);

    if (length == -1) {
        free(line);

        if (feof(stdin)) {
            exit(EXIT_SUCCESS);
        }

        perror("lsh");
        exit(EXIT_FAILURE);
    }

    return line;
}

char **lsh_split_line(char *line)
{
    int bufsize = LSH_TOK_BUFSIZE;
    int position = 0;
    char **tokens = malloc(bufsize * sizeof(char *));
    char *token;

    if (!tokens) {
        fprintf(stderr, "lsh: allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, LSH_TOKEN_DELIM);

    while (token != NULL) {
        tokens[position] = token;
        position++;

        if (position >= bufsize) {
            bufsize += LSH_TOK_BUFSIZE;

            char **new_tokens =
                realloc(tokens, bufsize * sizeof(char *));

            if (!new_tokens) {
                free(tokens);
                fprintf(stderr, "lsh: allocation error\n");
                exit(EXIT_FAILURE);
            }

            tokens = new_tokens;
        }

        token = strtok(NULL, LSH_TOKEN_DELIM);
    }

    tokens[position] = NULL;
    return tokens;
}

int lsh_launch(char **args)
{
    pid_t pid;
    pid_t wpid;
    int status;

    pid = fork();

    if (pid == 0) {
        /* Child process */
        if (execvp(args[0], args) == -1) {
            perror("lsh");
        }

        exit(EXIT_FAILURE);
    } else if (pid < 0) {
        /* Error while forking */
        perror("lsh");
    } else {
        /* Parent process */
        do {
            wpid = waitpid(pid, &status, WUNTRACED);
        } while (wpid == -1 && errno == EINTR);

        if (wpid == -1) {
            perror("lsh");
        }
    }

    return 1;
}

int lsh_cd(char **args)
{
    if (args[1] == NULL) {
        fprintf(stderr, "lsh: expected argument to \"cd\"\n");
    } else if (chdir(args[1]) != 0) {
        perror("lsh");
    }

    return 1;
}

int lsh_help(char **args)
{
    (void)args;

    int i;

    printf("Stephen Brennan's LSH\n");
    printf("Type program names and arguments, and hit enter.\n");
    printf("The following are built in:\n");

    for (i = 0; i < lsh_num_builtins(); i++) {
        printf("  %s\n", builtin_str[i]);
    }

    printf("Use the man command for information about other programs.\n");
    return 1;
}

int lsh_exit(char **args)
{
    (void)args;
    return 0;
}

int lsh_execute(char **args)
{
    if (args[0] == NULL) {
        return 1;
    }

    int i;

    for (i = 0; i < lsh_num_builtins(); i++) {
        if (strcmp(args[0], builtin_str[i]) == 0) {
            return (*builtin_func[i])(args);
        }
    }

    return lsh_launch(args);
}
