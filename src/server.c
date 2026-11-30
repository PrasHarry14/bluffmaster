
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


        // STEP 8: Create an HTTP response.

        const char *body =
            "<html>"
            "<head><title>BLUFFMASTER</title></head>"
            "<body style='background:#0b1c15;"
            "color:#edc46b;text-align:center;"
            "padding-top:100px;font-family:Arial;'>"
            "<h1>BLUFFMASTER</h1>"
            "<h2>C Backend Connected Successfully!</h2>"
            "<p>Powered by native C sockets.</p>"
            "</body>"
            "</html>";

        char response[BUFFER_SIZE];

        int length = snprintf(
            response,
            sizeof(response),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=UTF-8\r\n"
            "Content-Length: %zu\r\n"
            "Connection: close\r\n"
            "\r\n"
            "%s",
            strlen(body),
            body
        );


        // STEP 9: Send the response.

        if (length > 0 &&
            (size_t)length < sizeof(response)) {

            sendAll(
                clientSocket,
                response,
                (size_t)length
            );
        }


        // STEP 10: Close the client connection.

        close(clientSocket);
    }

    close(serverSocket);

    return EXIT_FAILURE;
}
