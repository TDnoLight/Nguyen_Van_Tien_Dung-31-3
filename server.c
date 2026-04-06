#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define PORT 8080
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

void to_lowercase(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower(str[i]);
    }
}

void generate_email(char *input, char *output) {
    char name[512], mssv[50];
    char *token;
    char *names[20];
    int n = 0;

    char *comma = strchr(input, ',');
    if (!comma) {
        strcpy(output, "Sai dinh dang. [Ho ten, MSSV]\n");
        return;
    }

    *comma = '\0';
    strcpy(name, input);
    strcpy(mssv, comma + 1);

    char *short_mssv = mssv;
    while (*short_mssv == ' ') short_mssv++; 
    short_mssv += 2; 

    to_lowercase(name);
    token = strtok(name, " \t\n");
    while (token != NULL) {
        names[n++] = token;
        token = strtok(NULL, " \t\n");
    }

    if (n > 0) {
        strcat(output, names[n-1]);
        strcat(output, ".");
        for (int i = 0; i < n - 1; i++) {
            strncat(output, names[i], 1);
        }
        strcat(output, short_mssv);
        strcat(output, "@sis.hust.edu.vn\n");
    }
}

int main() {
    int server_fd, new_socket, client_sockets[MAX_CLIENTS], max_sd, sd;
    struct sockaddr_in address;
    fd_set readfds;
    char buffer[BUFFER_SIZE];

    for (int i = 0; i < MAX_CLIENTS; i++) client_sockets[i] = 0;
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 3);

    printf("Server dang chay tai port %d...\n", PORT);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        max_sd = server_fd;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            sd = client_sockets[i];
            if (sd > 0) FD_SET(sd, &readfds);
            if (sd > max_sd) max_sd = sd;
        }

        select(max_sd + 1, &readfds, NULL, NULL, NULL);

        if (FD_ISSET(server_fd, &readfds)) {
            new_socket = accept(server_fd, NULL, NULL);
            printf("Co ket noi moi, socket fd: %d\n", new_socket);
            send(new_socket, "Nhap Ho ten, MSSV: ", 19, 0);
            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = new_socket;
                    break;
                }
            }
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            sd = client_sockets[i];
            if (FD_ISSET(sd, &readfds)) {
                int valread = read(sd, buffer, BUFFER_SIZE);
                if (valread == 0) {
                    close(sd);
                    client_sockets[i] = 0;
                } else {
                    buffer[valread] = '\0';
                    char result[BUFFER_SIZE] = "";
                    generate_email(buffer, result);
                    send(sd, result, strlen(result), 0);
                }
            }
        }
    }
    return 0;
}