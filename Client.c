


/**********************************************
* Filename: Client.c
* Description: TCP Banking Client
* Author: Jackie Herrick and Ava Latoria
* Date: 12/05/26
* gcc Client.c -o Client
* ./Server
* ./Client
**********************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX 256
#define SERVER_PORT 1234
#define SERVER_IP "127.0.0.1"

int sendLine(int sock, const char *message)
{
    size_t length = strlen(message);
    size_t sent = 0;

    while (sent < length)
    {
        ssize_t n = send(sock, message + sent,
                         length - sent, 0);

        if (n <= 0)
            return -1;

        sent += n;
    }

    return 0;
}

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

void trimWhitespace(char *text)
{
    char *start = text;
    char *end;

    while (*start == ' ' || *start == '\t')
        start++;

    if (start != text)
        memmove(text, start, strlen(start) + 1);

    end = text + strlen(text);
    while (end > text && (end[-1] == ' ' || end[-1] == '\t'))
        *--end = '\0';
}

int main(void)
{
    int sock;
    int r;

    struct sockaddr_in server_addr;

    char line[MAX];
    char ans[MAX];

    printf("Create stream socket\n");

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, SERVER_IP,
                  &server_addr.sin_addr) != 1)
    {
        printf("Invalid server IP address.\n");
        close(sock);
        return 1;
    }

    printf("Connecting to server...\n");

    r = connect(sock, (struct sockaddr *)&server_addr,
                sizeof(server_addr));

    if (r < 0)
    {
        perror("Connect failed");
        close(sock);
        return 1;
    }

    printf("Connected to banking server.\n");
    printf("Welcome to my banking program.\n");

    printf("Account_Number withdraw <amount>\n");
    printf("Account_Number deposit <amount>\n");
    printf("Account_Number balance\n");
    printf("Type exit to quit.\n");

    while (1)
    {
        printf("\n>> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL)
            break;

        line[strcspn(line, "\r\n")] = '\0';
        trimWhitespace(line);

        if (strlen(line) == 0)
            continue;

        /* Send command to server */
        if (sendLine(sock, line) < 0 ||
            sendLine(sock, "\n") < 0)
        {
            printf("Error sending data to server.\n");
            break;
        }

        printf("Client sent: %s\n", line);

        /* Receive server response */
        r = receiveLine(sock, ans, MAX);

        if (r <= 0)
        {
            printf("Server disconnected.\n");
            break;
        }

        printf("\nServer response:\n%s\n", ans);

        if (strcasecmp(line, "exit") == 0)
        {
            break;
        }
    }

    close(sock);

    printf("Client disconnected.\n");

    return 0;
}

