
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#define BUFFER_SIZE 1024

/**
 * Main: resolve host, connect to server, then loop: read command from user,
 * send to server, receive output until end marker, display to stdout.
 */
int main(int argc, char *argv[]) {
    if (argc < 2) { fprintf(stderr, "Usage: %s <host> [port] [command...]\n", argv[0]); exit(1); }
    int port = 8080;
    int cmd_start = 2;  /* first command arg: 2 if no port, 3 if port given */
    if (argc >= 3) {
        int p = atoi(argv[2]);
        if (p > 0 && p <= 65535) { port = p; cmd_start = 3; }
    }

    struct hostent *he = gethostbyname(argv[1]);
    if (!he) { fprintf(stderr, "Unknown host\n"); exit(1); }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {.sin_family = AF_INET};
    memcpy(&addr.sin_addr, he->h_addr, he->h_length);
    addr.sin_port = htons(port);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect"); exit(1);
    }

    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr.sin_addr, ip, INET_ADDRSTRLEN);
    printf("Connected to the server (%s: %d) successfully\n", ip, port);

    /* command loop: prompt send command, receive output until <<<END>>>, display */
    char buf[BUFFER_SIZE], out[BUFFER_SIZE * 8];
    int first_cmd_done = 0;
    while (1) {
        if (cmd_start < argc && !first_cmd_done) {
            /* First command from command line: join argv[cmd_start]... with spaces */
            buf[0] = '\0';
            for (int i = cmd_start; i < argc; i++) {
                if (i > cmd_start) strcat(buf, " ");
                strncat(buf, argv[i], BUFFER_SIZE - strlen(buf) - 2);
            }
            strcat(buf, "\n");
            first_cmd_done = 1;
        } else {
            printf("> ");
            fflush(stdout);
            if (!fgets(buf, BUFFER_SIZE, stdin)) break;
        }
        send(sock, buf, strlen(buf), 0);

        if (strncmp(buf, "quit", 4) == 0 && (buf[4] == '\n' || buf[4] == '\0')) break;

        /* Read output until server sends end marker */
        out[0] = '\0';
        while (1) {
            int n = recv(sock, buf, BUFFER_SIZE - 1, 0);
            if (n <= 0) break;
            buf[n] = '\0';
            strncat(out, buf, sizeof(out) - strlen(out) - 1);
            if (strstr(out, "\n<<<END>>>\n")) break;
        }
        char *end = strstr(out, "\n<<<END>>>\n");
        if (end) *end = '\0';
        printf("%s", out);
        fflush(stdout);
    }
    close(sock);
    printf("Disconnected from server.\n");
    return 0;
}
