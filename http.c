#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#define BUFFER_SIZE 4096
#define DEFAULT_PORT 8080

void log_msg(const char *msg) {
    time_t now = time(NULL);
    char *time_str = ctime(&now);
    time_str[strlen(time_str) - 1] = '\0';
    printf("[%s] %s\n", time_str, msg);
}

void send_response(int client_fd, const char *status, const char *content_type, const char *body) {
    char response[BUFFER_SIZE];
    snprintf(response, sizeof(response),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status, content_type, strlen(body), body);
    
    send(client_fd, response, strlen(response), 0);
    printf("[VERBOSE] Sent response: %s\n", status);
}

void handle_client(int client_fd, struct sockaddr_in *client_addr) {
    char buffer[BUFFER_SIZE] = {0};
    char client_ip[INET_ADDRSTRLEN];
    
    inet_ntop(AF_INET, &(client_addr->sin_addr), client_ip, INET_ADDRSTRLEN);
    printf("[VERBOSE] Connection from %s:%d\n", client_ip, ntohs(client_addr->sin_port));
    
    int bytes_read = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
    if (bytes_read < 0) {
        log_msg("ERROR: Failed to read from socket");
        return;
    }
    
    printf("[VERBOSE] Received %d bytes\n", bytes_read);
    printf("[REQUEST]\n%s\n", buffer);
    
    char method[16], path[256], version[16];
    sscanf(buffer, "%s %s %s", method, path, version);
    
    printf("[VERBOSE] Parsed: Method=%s, Path=%s, Version=%s\n", method, path, version);
    
    const char *html = 
        "<!DOCTYPE html>\n"
        "<html>\n"
        "<head><title>Simple C HTTP Server</title></head>\n"
        "<body>\n"
        "<h1>Hello from C HTTP Server!</h1>\n"
        "<p>Request path: %s</p>\n"
        "<p>Method: %s</p>\n"
        "</body>\n"
        "</html>\n";
    
    char body[BUFFER_SIZE];
    snprintf(body, sizeof(body), html, path, method);
    
    send_response(client_fd, "200 OK", "text/html", body);
    
    close(client_fd);
    printf("[VERBOSE] Connection closed\n\n");
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--port") == 0) {
            if (i + 1 < argc) {
                port = atoi(argv[i + 1]);
                i++;
            } else {
                fprintf(stderr, "Error: --port requires an argument\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s [options]\n", argv[0]);
            printf("Options:\n");
            printf("  -p, --port PORT    Port to listen on (default: %d)\n", DEFAULT_PORT);
            printf("  -h, --help         Show this help message\n");
            return 0;
        }
    }
    
    printf("=== Simple HTTP Server in C ===\n");
    printf("[VERBOSE] Initializing server on port %d\n", port);
    
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("ERROR: Socket creation failed");
        return 1;
    }
    printf("[VERBOSE] Socket created: fd=%d\n", server_fd);
    
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("ERROR: setsockopt failed");
        return 1;
    }
    printf("[VERBOSE] Socket options set (SO_REUSEADDR)\n");
    
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("ERROR: Bind failed");
        return 1;
    }
    printf("[VERBOSE] Socket bound to 0.0.0.0:%d\n", port);
    
    if (listen(server_fd, 10) < 0) {
        perror("ERROR: Listen failed");
        return 1;
    }
    
    log_msg("Server started successfully");
    printf("Listening on http://localhost:%d/\n", port);
    printf("Press Ctrl+C to stop\n\n");
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        printf("[VERBOSE] Waiting for connections...\n");
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        
        if (client_fd < 0) {
            perror("ERROR: Accept failed");
            continue;
        }
        
        handle_client(client_fd, &client_addr);
    }
    
    close(server_fd);
    return 0;
}
