#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUFFERSIZE 1024

int main(int argc, char *argv[]) {
    int ret = EXIT_FAILURE;
    int socket_fd = -1;
    char *formula = NULL;
    char *query = NULL;
    char *buffer = NULL;

    if (argc != 1 && argc != 3) {
        fprintf(stderr, "argument error");
        goto cleanup;
    }

    char IP_addr[INET_ADDRSTRLEN] = "127.0.0.1";
    int port = 8080;
    if (argc == 3) {
        snprintf(IP_addr, sizeof(IP_addr), "%s", argv[1]);
        port = atoi(argv[2]);
    }

    socket_fd = socket(PF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        perror("Could not open socket");
        goto cleanup;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (inet_aton(IP_addr, &server_addr.sin_addr) == 0) {
        perror("Invald IP address");
        goto cleanup;
    }

    if (connect(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("Could not connect");
        goto cleanup;
    }
    
    formula = calloc(256, sizeof(char));
    if (!formula) {
        perror("calloc failed");
        goto cleanup;
    }
    
    if (fgets(formula, 256, stdin) == NULL) {
        perror("input error");
        goto cleanup;
    }
    formula[strcspn(formula, "\n")] = '\0';


    query = calloc(256, sizeof(char));
    if (!query) {
        perror("calloc failed");
        goto cleanup;
    }
    snprintf(query, 256, "GET /calc?query=%s HTTP/1.1\r\n\r\n", formula);

    if (write(socket_fd, query, strlen(query)) == -1){
        perror("Could not write");
        goto cleanup;
    }

    buffer = calloc(BUFFERSIZE, sizeof(char));
    if (!buffer) {
        perror("calloc failed");
        goto cleanup;
    }
    
    int n = read(socket_fd, buffer, BUFFERSIZE);
    if (n == -1) {
        perror("Could not read");
        goto cleanup;
    }
    if (write(STDOUT_FILENO, buffer, n) == -1) {
        perror("Could not write");
        goto cleanup;
    }

    ret = EXIT_SUCCESS;

cleanup:
    free(buffer);
    free(query);
    free(formula);
    if (socket_fd != -1){
        close(socket_fd);
    }
    
    return ret;
}
