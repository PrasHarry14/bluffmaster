
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 4096


// Send the complete response, even if send()
// transmits only part of it.

int sendAll(int client, const char *data, size_t length) {

    size_t total = 0;

    while (total < length) {

        ssize_t sent = send(
            client,
            data + total,
            length - total,
            0
        );

        if (sent < 0 && errno == EINTR) {
            continue;
        }

        if (sent <= 0) {
            return 0;
        }

        total += (size_t)sent;
    }

    return 1;
}
void serveFile(int client, const char *path,
               const char *contentType) {

    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        const char *error =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(client, error, strlen(error));
        return;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return;
    }

    long fileSize = ftell(file);

    if (fileSize < 0) {
        fclose(file);
        return;
    }

    rewind(file);

    char header[512];

    int length = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n"
        "Connection: close\r\n\r\n",
        contentType,
        fileSize
    );

    if (length <= 0 ||
        (size_t)length >= sizeof(header)) {
        fclose(file);
        return;
    }

    if (!sendAll(client, header, (size_t)length)) {
        fclose(file);
        return;
    }

    char data[4096];
    size_t bytes;

    while ((bytes = fread(data, 1, sizeof(data), file)) > 0) {
        if (!sendAll(client, data, bytes)) {
            break;
        }
    }

    fclose(file);
}


int main(void) {

    int serverSocket;
    int clientSocket;

    struct sockaddr_in address = {0};

    char buffer[BUFFER_SIZE];

    // Prevent a disconnected client from
    // terminating the server.

    signal(SIGPIPE, SIG_IGN);


    // STEP 1: Create the socket.

    serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (serverSocket < 0) {

        perror("Socket creation failed");

        return EXIT_FAILURE;
    }


    // STEP 2: Allow the port to be reused.

    int option = 1;

    if (setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        &option,
        sizeof(option)
    ) < 0) {

        perror("setsockopt failed");

        close(serverSocket);

        return EXIT_FAILURE;
    }


    // STEP 3: Configure the server address.

    address.sin_family = AF_INET;

    address.sin_port = htons(PORT);

    // Only allow connections from this computer.
    address.sin_addr.s_addr = inet_addr("127.0.0.1");


    // STEP 4: Bind the socket to port 8080.

    if (bind(
        serverSocket,
        (struct sockaddr *)&address,
        sizeof(address)
    ) < 0) {

        perror("Bind failed");

        close(serverSocket);

        return EXIT_FAILURE;
    }


    // STEP 5: Listen for incoming connections.

    if (listen(serverSocket, 10) < 0) {

        perror("Listen failed");

        close(serverSocket);

        return EXIT_FAILURE;
    }


    printf("\n====================================\n");
    printf("      BLUFFMASTER SERVER\n");
    printf("====================================\n");
    printf("Server running successfully!\n");
    printf("Open: http://localhost:%d\n", PORT);
    printf("Press Ctrl+C to stop the server.\n\n");

    fflush(stdout);


    // STEP 6: Keep accepting browser requests.

    while (1) {

        clientSocket = accept(
            serverSocket,
            NULL,
            NULL
        );

        if (clientSocket < 0) {

            if (errno == EINTR) {
                continue;
            }

            perror("Connection failed");

            break;
        }


        // Prevent inactive clients from
        // blocking the server indefinitely.

        struct timeval timeout = {3, 0};

        if (setsockopt(
            clientSocket,
            SOL_SOCKET,
            SO_RCVTIMEO,
            &timeout,
            sizeof(timeout)
        ) < 0 || setsockopt(
            clientSocket,
            SOL_SOCKET,
            SO_SNDTIMEO,
            &timeout,
            sizeof(timeout)
        ) < 0) {

            close(clientSocket);

            continue;
        }


        // STEP 7: Receive the browser request.

        ssize_t received = recv(
            clientSocket,
            buffer,
            BUFFER_SIZE - 1,
            0
        );

        if (received <= 0) {

            close(clientSocket);

            continue;
        }

        buffer[received] = '\0';

        printf("Browser request received!\n");

        // STEP 8: Determine which file the browser wants.

char method[16];
char path[256];

if (sscanf(buffer, "%15s %255s", method, path) == 2) {
    // Remove URL query parameters.
char *query = strchr(path, '?');

if (query != NULL) {
    *query = '\0';
}

    if (strcmp(method, "GET") != 0) {

        const char *error =
            "HTTP/1.1 405 Method Not Allowed\r\n"
            "Allow: GET\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));

    } else if (strcmp(path, "/") == 0 ||
               strcmp(path, "/index.html") == 0) {

        serveFile(clientSocket,
                  "public/index.html",
                  "text/html; charset=UTF-8");

    } else if (strcmp(path, "/style.css") == 0) {

        serveFile(clientSocket,
                  "public/style.css",
                  "text/css");

    } else if (strcmp(path, "/script.js") == 0) {

        serveFile(clientSocket,
                  "public/script.js",
                  "application/javascript");

    } else {

        const char *error =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));
    }
}

        // STEP 9: Close the client connection.

        close(clientSocket);
    }

    close(serverSocket);

    return EXIT_FAILURE;
}
