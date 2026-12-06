
/**********************************************
* Filename: Server.c
* Description: TCP Banking Server
* Author: Jackie Herrick and Ava Latoria
* Date: 12/05/26
* gcc Server.c -o Server
* ./Server
* ./Client
**********************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX 256
#define SERVER_PORT 1234
#define MAX_ACCOUNTS 20

typedef struct
{
    int number;
    double balance;
} account;

account mybanking[MAX_ACCOUNTS] = {0};
int accountCount = 0;
FILE *transactionLog = NULL;

void TimeStamp(char buffer[], size_t size)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    if (tm_info != NULL)
        strftime(buffer, size, "%a %b %d %H:%M:%S %Y", tm_info);
    else
        snprintf(buffer, size, "Unknown time");
}

int findAccount(account accounts[], int *count, int accountNumber)
{
    int i;

    for (i = 0; i < *count; i++)
    {
        if (accounts[i].number == accountNumber)
            return i;
    }

    if (*count < MAX_ACCOUNTS)
    {
        accounts[*count].number = accountNumber;
        accounts[*count].balance = 0.0;

        (*count)++;

        return (*count) - 1;
    }

    return -1;
}

/* Read one complete command from the TCP connection */
int receiveLine(int sock, char buffer[], int size)
{
    int i = 0;
    char ch;
    ssize_t n;

    while (i < size - 1)
    {
        n = recv(sock, &ch, 1, 0);

        if (n <= 0)
        {
            if (i == 0)
                return (int)n;
            break;
        }

        if (ch == '\n')
            break;

        if (ch != '\r')
            buffer[i++] = ch;
    }

    buffer[i] = '\0';
    return 1;
}

/* Send a complete response */
int sendLine(int sock, const char *message)
{
    char buffer[MAX];

    snprintf(buffer, sizeof(buffer), "%s\n", message);

    size_t length = strlen(buffer);
    size_t sent = 0;

    while (sent < length)
    {
        ssize_t n = send(sock, buffer + sent,
                         length - sent, 0);

        if (n <= 0)
            return -1;

        sent += n;
    }

    return 0;
}

void logTransaction(const char *timestamp, int accountNumber,
                    const char *action, double amount, double balance)
{
    if (transactionLog == NULL)
        return;

    fprintf(transactionLog,
            "%s | Account %d | %s | Amount: $%.2f | Ending balance: $%.2f\n",
            timestamp, accountNumber, action, amount, balance);
    fflush(transactionLog);
}

/* Process the banking command */
int processCommand(char input[], char response[], size_t size)
{
    int accountNumber;
    int index;
    int fields;
    double amount = 0.0;
    char command[20];
    char timestamp[50];

    fields = sscanf(input, "%d %19s %lf",
                    &accountNumber, command, &amount);

    /* exit is the only command that does not include an account number. */
    if (strcasecmp(input, "exit") == 0)
    {
        snprintf(response, size, "Goodbye.");
        return 1;
    }

    if (fields < 2)
    {
        snprintf(response, size, "Invalid input.");
        return 0;
    }

    if (strcasecmp(command, "balance") != 0 &&
        strcasecmp(command, "deposit") != 0 &&
        strcasecmp(command, "withdraw") != 0)
    {
        snprintf(response, size, "Command '%s' not recognized.", command);
        return 0;
    }

    if (strcasecmp(command, "balance") == 0 && fields != 2)
    {
        snprintf(response, size, "Balance requires an account number only.");
        return 0;
    }

    if ((strcasecmp(command, "deposit") == 0 ||
         strcasecmp(command, "withdraw") == 0) &&
        (fields != 3 || amount <= 0))
    {
        snprintf(response, size, "Transaction amount must be greater than zero.");
        return 0;
    }

    index = findAccount(mybanking, &accountCount, accountNumber);

    if (index == -1)
    {
        snprintf(response, size, "Maximum number of accounts reached.");
        return 0;
    }

    TimeStamp(timestamp, sizeof(timestamp));

    if (strcasecmp(command, "balance") == 0)
    {
        snprintf(response, size,
                "%s | Account %d has a balance of $%.2f",
                 timestamp,
                 mybanking[index].number,
                 mybanking[index].balance);
        logTransaction(timestamp, accountNumber, "balance", 0.0,
                       mybanking[index].balance);
    }
    else if (strcasecmp(command, "deposit") == 0)
    {
        mybanking[index].balance += amount;

        snprintf(response, size,
                 "%s | Account %d new balance is $%.2f",
                 timestamp,
                 mybanking[index].number,
                 mybanking[index].balance);
        logTransaction(timestamp, accountNumber, "deposit", amount,
                       mybanking[index].balance);
    }
    else if (strcasecmp(command, "withdraw") == 0)
    {
        if (mybanking[index].balance >= amount)
        {
            mybanking[index].balance -= amount;

            snprintf(response, size,
                     "%s | Account %d new balance is $%.2f",
                     timestamp,
                     mybanking[index].number,
                     mybanking[index].balance);
            logTransaction(timestamp, accountNumber, "withdraw", amount,
                           mybanking[index].balance);
        }
        else
        {
            snprintf(response, size,
                     "Insufficient funds. Account %d only has a balance of $%.2f",
                     mybanking[index].number,
                     mybanking[index].balance);
            logTransaction(timestamp, accountNumber, "withdraw rejected",
                           amount, mybanking[index].balance);
        }
    }

    return 0;
}

int main(void)
{
    int mysock, csock;
    int reuse = 1;
    struct sockaddr_in server_addr, client_addr;
    socklen_t len;

    char line[MAX];
    char response[MAX];

    printf("Create stream socket\n");

    mysock = socket(AF_INET, SOCK_STREAM, 0);

    if (mysock < 0)
    {
        perror("Socket failed");
        return 1;
    }

    setsockopt(mysock, SOL_SOCKET, SO_REUSEADDR,
               &reuse, sizeof(reuse));

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);

    printf("Binding server socket\n");

    if (bind(mysock, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(mysock);
        return 1;
    }

    if (listen(mysock, 5) < 0)
    {
        perror("Listen failed");
        close(mysock);
        return 1;
    }

    printf("Server is listening on port %d\n", SERVER_PORT);

    transactionLog = fopen("transactions.log", "a");
    if (transactionLog == NULL)
    {
        perror("Unable to open transaction log");
        close(mysock);
        return 1;
    }

    while (1)
    {
        printf("\nServer: accepting new connection...\n");

        len = sizeof(client_addr);

        csock = accept(mysock,
                       (struct sockaddr *)&client_addr,
                       &len);

        if (csock < 0)
        {
            perror("Accept failed");
            continue;
        }

        printf("Client connected: %s port %d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        printf("Welcome to my banking program.\n");

        while (1)
        {
            int n = receiveLine(csock, line, MAX);

            if (n <= 0)
            {
                printf("Client disconnected.\n");
                break;
            }

            printf("Server received: %s\n", line);

            int quit = processCommand(line, response,
                                      sizeof(response));

            printf("Server response: %s\n", response);

            if (sendLine(csock, response) < 0)
            {
                printf("Error sending response.\n");
                break;
            }

            if (quit)
                break;
        }

        close(csock);
        printf("Connection closed. Waiting for next client.\n");
    }

    close(mysock);
    fclose(transactionLog);
    return 0;
}
