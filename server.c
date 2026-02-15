
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>

#define BUFFER_SIZE 1024
#define MAX_ARGS 64

/* Parse cmd into args array for execvp(); modifies cmd in place. */
int parse_command(char *cmd, char *args[]) {
    int i = 0;
    cmd[strcspn(cmd, "\n")] = '\0';
    args[i] = strtok(cmd, " \t");
    while (args[i] && i < MAX_ARGS - 1)
        args[++i] = strtok(NULL, " \t");
    args[i] = NULL;
    return i;
}

/* Handle one client: receive commands, exec via fork, send stdout/stderr to socket. */
void handle_client(int client_sock, struct sockaddr_in *addr) {
    char buf[BUFFER_SIZE], copy[BUFFER_SIZE], *args[MAX_ARGS];
    char client_ip[INET_ADDRSTRLEN];
    int port = ntohs(addr->sin_port);
    inet_ntop(AF_INET, &addr->sin_addr, client_ip, INET_ADDRSTRLEN);
    printf("Client (%s: %d) Connected to the server successfully\n", client_ip, port);

    /* Command loop: receive, parse, fork child to exec, wait, signal end */
    while (1) {
        int n = recv(client_sock, buf, BUFFER_SIZE - 1, 0);
        if (n <= 0) break;
        buf[n] = '\0';
        if (strncmp(buf, "quit", 4) == 0 && (buf[4] == '\n' || buf[4] == '\0' || buf[4] == ' ')) break;

        strcpy(copy, buf);
        int argc = parse_command(copy, args);
        if (argc == 0) continue;

        pid_t pid = fork();
        if (pid == 0) {
            dup2(client_sock, STDOUT_FILENO);
            dup2(client_sock, STDERR_FILENO);
            close(client_sock);
            execvp(args[0], args);
            fprintf(stderr, "Error: %s failed\n", args[0]);
            _exit(1);
        }
        waitpid(pid, NULL, 0);
        /* end marker so client knows output is complete */
        send(client_sock, "\n<<<END>>>\n", 11, 0);
    }
    close(client_sock);
}

/* Main: bind, listen, fork per client. */
int main(int argc, char *argv[]) {
    int port = argc >= 2 ? atoi(argv[1]) : 8080;
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);

    /* Disable nagle - elijah added to fix the issue with pwd not working */
    struct sockaddr_in server_addr = {.sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY, .sin_port = htons(port)};
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_sock);
        exit(1);
    }
    if (listen(server_sock, 5) < 0) {
        perror("listen");
        close(server_sock);
        exit(1);
    }
    printf("Server listening on port %d...\n", port);

    /* Accept loop. forks child per client, parent waits for more */
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &len);
        if (client_sock < 0) continue;

        if (fork() == 0) {
            close(server_sock);
            handle_client(client_sock, &client_addr);
            exit(0);
        }
        close(client_sock);
    }
}
