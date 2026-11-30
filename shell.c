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

    ssize_t length = getline(&line, &bufsize, stdin);

    if (length == -1) {
        free(line);

        if (feof(stdin))
            exit(EXIT_SUCCESS);

        perror("lsh");
        exit(EXIT_FAILURE);
    }

    return line;
}
