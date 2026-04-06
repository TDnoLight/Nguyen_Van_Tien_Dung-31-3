#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <fcntl.h>

#define BUFFER_SIZE 1024

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Su dung: %s <port_s> <ip_d> <port_d>\n", argv[0]);
        exit(1);
    }

    int port_s = atoi(argv[1]);
    char *ip_d = argv[2];
    int port_d = atoi(argv[3]);

    int sockfd;
    struct sockaddr_in servaddr, destaddr;
    char buffer[BUFFER_SIZE];

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(port_s);

    memset(&destaddr, 0, sizeof(destaddr));
    destaddr.sin_family = AF_INET;
    destaddr.sin_port = htons(port_d);
    inet_pton(AF_INET, ip_d, &destaddr.sin_addr);

    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    printf("UDP Chat. Port nhan: %d. Dang ket noi den %s:%d\n", port_s, ip_d, port_d);
    printf("Nhap tin nhan de gui...\n--------------------------\n");

    fd_set readfds;
    int stdin_fd = fileno(stdin);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);   
        FD_SET(stdin_fd, &readfds); 

        int max_fd = (sockfd > stdin_fd) ? sockfd : stdin_fd;

        int activity = select(max_fd + 1, &readfds, NULL, NULL, NULL);

        if (activity < 0) {
            perror("Select error");
            break;
        }
        if (FD_ISSET(stdin_fd, &readfds)) {
            if (fgets(buffer, BUFFER_SIZE, stdin) != NULL) {
                sendto(sockfd, buffer, strlen(buffer), 0, 
                       (const struct sockaddr *)&destaddr, sizeof(destaddr));
            }
        }
        if (FD_ISSET(sockfd, &readfds)) {
            struct sockaddr_in from_addr;
            socklen_t len = sizeof(from_addr);
            int n = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, 
                             (struct sockaddr *)&from_addr, &len);
            
            if (n > 0) {
                buffer[n] = '\0';
                printf("[Partner]: %s", buffer);
            }
        }
    }
    close(sockfd);
    return 0;
}