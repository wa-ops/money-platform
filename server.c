
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>

#define PORT 8080
#define MAX_CLIENTS 10

typedef struct {
    int id;
    int balance;
} Account;

Account accounts[MAX_CLIENTS];

void init_accounts() {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        accounts[i].id = i;
        accounts[i].balance = 1000; // default balance
    }
}

void handle_client(int new_socket) {
    char buffer[1024] = {0};
    int valread;

    while ((valread = read(new_socket, buffer, 1024)) > 0) {
        int sender, receiver, amount;
        char command[100];
        sscanf(buffer, "%s", command);

        if (strcmp(command, "BALANCE") == 0) {
            sscanf(buffer, "%*s %d", &sender);
            if (sender >= 0 && sender < MAX_CLIENTS) {
                sprintf(buffer, "Account %d balance: %d\n", sender, accounts[sender].balance);
            } else {
                sprintf(buffer, "Invalid account ID\n");
            }
        } else if (strcmp(command, "SEND") == 0) {
            sscanf(buffer, "%*s %d %d %d", &sender, &receiver, &amount);
            if (sender >= 0 && sender < MAX_CLIENTS && receiver >= 0 && receiver < MAX_CLIENTS) {
                if (accounts[sender].balance >= amount) {
                    accounts[sender].balance -= amount;
                    accounts[receiver].balance += amount;
                    sprintf(buffer, "Transferred %d from %d to %d\n", amount, sender, receiver);
                } else {
                    sprintf(buffer, "Insufficient funds\n");
                }
            } else {
                sprintf(buffer, "Invalid sender or receiver ID\n");
            }
        } else {
            sprintf(buffer, "Unknown command\n");
        }

        send(new_socket, buffer, strlen(buffer), 0);
        memset(buffer, 0, sizeof(buffer));
    }

    close(new_socket);
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1, addrlen = sizeof(address);

    init_accounts();

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 3);

    printf("Server is running on port %d...\n", PORT);

    while (1) {
        new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (new_socket >= 0) {
            if (fork() == 0) {
                close(server_fd);
                handle_client(new_socket);
                exit(0);
            } else {
                close(new_socket);
            }
        }
    }

    return 0;
}
