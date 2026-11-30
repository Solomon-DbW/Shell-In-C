int main(int argc, char **argv) {

    // Load config files, if any

    // Run command loop
    lsh_loop();

    // Perform any shutdown / cleanup
    return EXIT_SUCCESS;
}

void lsh_loop(void) {

    char *line;
    char **args;
    int  status;

    do {
        printf("|>");
        line   = lsh_read_line();
        args   = lsh_split_line(line);
        status = lsh_execute(args);

        free(line);
        free(args);
    }   
        while (status);
}

char *lsh_read_line(void)
{
    char *line = NULL;
    size_t bufsize = 0;

    size_t length = getline(&line, &bufsize, stdin);

    if (length == -1) {
        free(line);

        if (feof(stdin))
            exit(EXIT_SUCCESS);

        perror("lsh");
        exit(EXIT_FAILURE);
    }

    return line;
}

#define LSH_TOK_BUFSIZE 64
#DEFINE LSH_TOKEN_DELIM " \t\r\n\a"

char **lsh_split_line(char *line) {
    int bufsize = LSH_TOK_BUFSIZE, position = 0;
    char **tokens = malloc(bufsize * sozeOf(char*));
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
            tokens = realloc(tokens, bufsize * sizeof(char*));
            if (!tokens) {
                fprintf(stderr, "lsh: allocation error\n");
                exit(EXIT_FAILURE);
            }
        }

        token = strtok(NULL, LSH_TOKEN_DELIM);
    }
    tokens[position] = NULL;
    return tokens;
}

int lsh_launch(char **args) {
    pid_t pid, wpid;
    int status;

    pid = fork();
    if (pid == 0) {
        // Child process
        if (execvp(args[0], args) == -1) {
            perrpr("lsh");
        }
        exit(EXIT_FAILURE)
    } else if (pid < 0) {
        // Error forking
        perror("lsh");
    } else {
        // Parent process
        do {
            wpid = waitpid(pid, &status, WUNTRACED);
        }   while (!WIFEXIT(status) && !WIFSIGNALED(status));
    }
    return 1;
}

/*
    Function declaration for builtin shell commands
*/
int lsh_cd(char **args);
int lsh_help(char **args);
int lsh_exit(char **args);


