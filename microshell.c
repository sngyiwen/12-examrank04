#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

#define CHILD 0
#define FAIL -1
#define SAME 0

#define BAD_ARG 0
#define FATAL 1
#define EXE_ERR 2
#define DIR_ERR 3

#define WRITE 1
#define READ 0

void err(int token, char* path)
{
    write(STDERR_FILENO, "error: ", 7);
    if(token == BAD_ARG)
        write(STDERR_FILENO, "cd: bad arguments", 17);
    if(token == FATAL)
        write(STDERR_FILENO, "fatal", 5);
    if(token == DIR_ERR || token == EXE_ERR)
    {
        if (token == DIR_ERR)
            write(STDERR_FILENO, "cd: cannot change directory to ", 31);
        else
            write(STDERR_FILENO, "cannot execute ", 15);
        while (*path)
            write(STDERR_FILENO, path++, 1);
    }
    write(STDERR_FILENO, "\n", 1);
}

int cd(char** argv, int i)
{
    if (i != 2)
        return (err(BAD_ARG, NULL), 1);
    if(chdir(argv[1]) == FAIL)
        return(err(DIR_ERR, argv[1]), 1);
    return 0;
}

void set_pipe(int has_pipe, int*fd, int end)
{
    if ( has_pipe &&   (dup2(fd[end], end)==FAIL || close(fd[READ])== FAIL ||  close(fd[WRITE])== FAIL) )
        err(FATAL, NULL), exit(1);
}

int exe(char** argv, int i, char** envp)
{
    int status, fd[2], pid, has_pipe;

    has_pipe = argv[i] && (strcmp(argv[i], "|") == SAME);
    if (!has_pipe && strcmp(*argv, "cd") == SAME)
        return (cd(argv, i));
    if(has_pipe && pipe(fd) == FAIL)
        err(FATAL, NULL), exit(1);
    if((pid = fork()) == FAIL)
        err(FATAL, NULL), exit(1);
    if (pid == CHILD)
    {
        argv[i] = 0;
        set_pipe(has_pipe, fd, WRITE);
        if(strcmp(*argv, "cd")== SAME)
            exit(cd(argv, i));
        execve(*argv, argv, envp);
        err(EXE_ERR, *argv), exit(1);
    }
    waitpid(pid, &status, 0);
    set_pipe(has_pipe, fd, READ);
    return WIFEXITED(status) && WEXITSTATUS(status);
}

int main (int argc, char** argv, char** envp)
{
    (void) argc;
    int status = 0, i = 0;

    while (argv[i])
    {
        argv += i + 1;
        i = 0;
        while (argv[i] && strcmp(argv[i], "|")!= SAME && strcmp(argv[i], ";")!= SAME)
            i++;
        if (i)
            status = exe(argv, i, envp);
    }
    return (status);
}
