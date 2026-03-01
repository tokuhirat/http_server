#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define LISTEN_BACKLOG 50
#define BUFFERSIZE 1024

int parse_query(char* query, int* out);
int parse_request(char* request, int* out);
int parse_formula(char* formula, const int formula_len, int* out);
int build_http_response(int value, char *out, const int out_size);

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "argument error");
        return EXIT_FAILURE;
    }
    int port = 8080;
    if (argc == 2) {
        port = atoi(argv[1]);
    }

    int socket_fd = socket(PF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        perror("Could not open socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(socket_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("Could not bind");
        return EXIT_FAILURE;
    }
    
    if (listen(socket_fd, LISTEN_BACKLOG) == -1) {
        perror("Could not listen");
        return EXIT_FAILURE;
    }

    while (1) {
        int conn_fd = -1;
        char *buffer = NULL;
        char *result = NULL;

        conn_fd = accept(socket_fd, NULL, NULL);
        if (conn_fd == -1) {
            perror("Could not accept");
            continue;
        }

        buffer = calloc(BUFFERSIZE, sizeof(char));
        if (!buffer) {
            perror("calloc failed");
            goto fatal;
        }

        int n = read(conn_fd, buffer, BUFFERSIZE);
        if (n == -1) {
            perror("Could not read");
            goto cleanup;
        }

        int value = 0;
        if (parse_query(buffer, &value) != 0) {
            goto cleanup;
        }
        
        result = calloc(BUFFERSIZE, sizeof(char));
        if (!result) {
            perror("calloc failed");
            goto fatal;
        }
        if (build_http_response(value, result, BUFFERSIZE) != 0) {
            fprintf(stderr, "HTTP response build error");
            goto cleanup;
        }

        if (write(conn_fd, result, strlen(result)) == -1) {
            perror("Could not write");
            goto cleanup;
        }
cleanup:
        free(result);
        free(buffer);
        if (conn_fd != -1) {
            close(conn_fd);
        }
        continue;
fatal:
        close(socket_fd);
        free(result);
        free(buffer);
        if (conn_fd != -1) {
            close(conn_fd);
        }
        return EXIT_FAILURE;
    }

    close(socket_fd);
    return EXIT_SUCCESS;
}

int parse_query(char* query, int *out) {
    char method[16], request[256], version[16];
    char *token;
    token = strtok(query, " ");
    if (token == NULL) {
        fprintf(stderr, "HTTP header error");
        return EXIT_FAILURE;
    }
    strcpy(method, token);

    token = strtok(NULL, " ");
    if (token == NULL) {
        fprintf(stderr, "HTTP header error");
        return EXIT_FAILURE;
    }
    strcpy(request, token);

    token = strtok(NULL, " ");
    if (token == NULL) {
        fprintf(stderr, "HTTP header error");
        return EXIT_FAILURE;
    }
    strcpy(version, token);

    if (strtok(NULL, " ") != NULL) {
        fprintf(stderr, "HTTP header error");
        return EXIT_FAILURE;
    }

    if (strcmp(method, "GET") != 0) {
        fprintf(stderr, "Unsupported method: %s (only GET is supported)\n", method);
        return EXIT_FAILURE;
    }

    if (strcmp(version, "HTTP/1.1\r\n\r\n") != 0) {
        fprintf(stderr, "Unsupported HTTP version: %s (only HTTP/1.1 is supported)\n", version);
    }

    return parse_request(request, out);
}

int parse_request(char* request, int* out) {
    const char request_prefix[] = "/calc?query=";
    if (strncmp(request, request_prefix, strlen(request_prefix)) != 0) {
        fprintf(stderr, "Invalid format");
        return EXIT_FAILURE;
    }

    char formula[256];
    strcpy(formula, request + strlen(request_prefix));
    return parse_formula(formula, strlen(formula), out);
}

int parse_formula(char* formula, const int formula_len, int* out) {
    char *p = formula;
    int value = strtol(p, &p, 10);
    while (*p) {
        if (*p == '+') {
            ++p;
            if (!*p) {
                fprintf(stderr, "Invalid formula format");
                return EXIT_FAILURE;
            }
            value += strtol(p, &p, 10);
            continue;
        }
        if (*p == '-') {
            ++p;
            if (!*p) {
                fprintf(stderr, "Invalid formula format");
                return EXIT_FAILURE;
            }
            value -= strtol(p, &p, 10);
            continue;
        }
        fprintf(stderr, "Invalid formula format");
        return EXIT_FAILURE;
    }
    
    *out = value;
    return EXIT_SUCCESS;
}

int build_http_response(int value, char *out, const int out_size) {
    char body[64];
    int body_len = snprintf(body, sizeof(body), "%d\r\n", value);
    if (body_len < 0 || body_len >= sizeof(body)) {
        fprintf(stderr, "body buffer too small\n");
        return EXIT_FAILURE;
    }

    int len = snprintf(
        out,
        out_size,
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: %d\r\n"
        "\r\n"
        "%s",
        body_len,
        body
    );

    if (len < 0 || len >= out_size) {
        fprintf(stderr, "respose buffer too small\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
