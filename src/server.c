
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "game.h"
#include <time.h>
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
void sendJSON(int client, const char *json){

    char header[512];

    int length = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n",
        strlen(json)
    );

    if(length <= 0 ||
       (size_t)length >= sizeof(header)){
        return;
    }

    if(!sendAll(client, header, (size_t)length)){
        return;
    }

    sendAll(client, json, strlen(json));
}
int receiveRequest(int client, char *buffer, size_t size) {

    size_t total = 0;
    size_t expected = 0;
    int headerFound = 0;

    while (total < size - 1) {

        ssize_t received = recv(
            client,
            buffer + total,
            size - total - 1,
            0
        );

        if (received < 0 && errno == EINTR) {
            continue;
        }

        if (received <= 0) {
            return 0;
        }

        total += (size_t)received;
        buffer[total] = '\0';

        if (!headerFound) {

            char *headerEnd = strstr(buffer, "\r\n\r\n");

            if (headerEnd != NULL) {

                headerFound = 1;

                size_t headerSize =
                    (size_t)(headerEnd - buffer) + 4;

                size_t contentLength = 0;
                int lengthFound = 0;

                char *line = strstr(buffer, "\r\n");

                if (line == NULL) {
                    return 0;
                }

                line += 2;

                while (line < headerEnd) {

                    char *end = strstr(line, "\r\n");

                    if (end == NULL) {
                        return 0;
                    }

                    if (strncasecmp(line,
                        "Transfer-Encoding:", 18) == 0) {
                        return 0;
                    }

                    if (strncasecmp(line,
                        "Content-Length:", 15) == 0) {

                        if (lengthFound) {
                            return 0;
                        }

                        lengthFound = 1;

                        char *value = line + 15;

                        while (*value == ' ' || *value == '\t') {
                            value++;
                        }

                        if (*value < '0' || *value > '9') {
                            return 0;
                        }

                        errno = 0;
                        char *numberEnd;

                        unsigned long length =
                            strtoul(value, &numberEnd, 10);

                        while (*numberEnd == ' ' ||
                               *numberEnd == '\t') {
                            numberEnd++;
                        }

                        if (errno != 0 ||
                            numberEnd != end ||
                            length > size - 1 - headerSize) {
                            return 0;
                        }

                        contentLength = (size_t)length;
                    }

                    line = end + 2;
                }

                expected = headerSize + contentLength;
            }
        }

        if (headerFound && total >= expected) {
            buffer[expected] = '\0';
            return 1;
        }
    }

    return 0;
}

int main(void) {
    srand((unsigned int)time(NULL));
    initializeWebGame();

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
    const char *host = getenv("BLUFFMASTER_HOST");

address.sin_addr.s_addr = inet_addr(
    host != NULL ? host : "127.0.0.1"
);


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
        if (!receiveRequest(clientSocket, buffer, sizeof(buffer))) {

    const char *error =
        "HTTP/1.1 400 Bad Request\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n\r\n";

    sendAll(clientSocket, error, strlen(error));

    close(clientSocket);

    continue;
}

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

    if(strcmp(method, "POST")==0 && strcmp(path, "/api/start")==0){
        initializeWebGame();

    char json[4096];

    if (getWebState(json, sizeof(json))) {
        sendJSON(clientSocket, json);
    }
    else {
        const char *error =
            "HTTP/1.1 500 Internal Server Error\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));
    }

} else if (strcmp(method, "POST") == 0 &&
           strcmp(path, "/api/rank") == 0) {

    char *body = strstr(buffer, "\r\n\r\n");
    int rank;
    int consumed = 0;

    if (body != NULL &&
        sscanf(body + 4, " { \"rank\" : %2d } %n",
               &rank, &consumed) == 1 &&
        consumed > 0 &&
        body[4 + consumed] == '\0' &&
        chooseWebRank(rank)) {

        char json[4096];

        if (getWebState(json, sizeof(json))) {
            sendJSON(clientSocket, json);
        }
        else {
            const char *error =
                "HTTP/1.1 500 Internal Server Error\r\n"
                "Content-Length: 0\r\n"
                "Connection: close\r\n\r\n";

            sendAll(clientSocket, error, strlen(error));
        }
    }
    else {
        const char *error =
            "HTTP/1.1 400 Bad Request\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));
    }

} else if (strcmp(method, "POST") == 0 &&
           strcmp(path, "/api/play") == 0) {

    char *body = strstr(buffer, "\r\n\r\n");

    int selected[4];
    int count = 0;
    int valid = 0;

    if(body != NULL){

        char *p = body + 4;

        while(*p == ' ') p++;

        if(*p == '['){

            p++;

            while(count < 4){

                while(*p == ' ') p++;

                if(*p < '0' || *p > '9'){
                    break;
                }

                char *end;
                errno = 0;

                long index = strtol(p, &end, 10);

                if(errno != 0 || index < 0 ||
                   index >= MAX_HANDS){
                    break;
                }

                selected[count++] = (int)index;

                p = end;

                while(*p == ' ') p++;

                if(*p == ']'){

                    p++;

                    while(*p == ' ') p++;

                    valid = (*p == '\0');
                    break;
                }

                if(*p != ','){
                    break;
                }

                p++;
            }
        }
    }

    if(valid && playWebCards(selected, count)){

        char json[4096];

        if(getWebState(json, sizeof(json))){
            sendJSON(clientSocket, json);
        }
        else{
            const char *error =
                "HTTP/1.1 500 Internal Server Error\r\n"
                "Content-Length: 0\r\n"
                "Connection: close\r\n\r\n";

            sendAll(clientSocket, error, strlen(error));
        }
    }
    else{
        const char *error =
            "HTTP/1.1 400 Bad Request\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));
    }

} else if (strcmp(method, "POST") == 0 &&
           strcmp(path, "/api/bluff") == 0) {

    char *body = strstr(buffer, "\r\n\r\n");

    int playId;
    int consumed = 0;

    if(body != NULL &&
       sscanf(body + 4, " { \"playId\" : %9d } %n",
              &playId, &consumed) == 1 &&
       consumed > 0 &&
       body[4 + consumed] == '\0' &&
       playId > 0 &&
       callWebBluff(playId)){

        char json[4096];

        if(getWebState(json, sizeof(json))){

            sendJSON(clientSocket, json);
        }
        else{

            const char *error =
                "HTTP/1.1 500 Internal Server Error\r\n"
                "Content-Length: 0\r\n"
                "Connection: close\r\n\r\n";

            sendAll(clientSocket, error, strlen(error));
        }
    }
    else{

        const char *error =
            "HTTP/1.1 400 Bad Request\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));
    }

} else if (strcmp(method, "GET") != 0) {

        const char *error =
            "HTTP/1.1 405 Method Not Allowed\r\n"
            "Allow: GET\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));

    } else if (strcmp(path, "/api/state") == 0) {

    char json[4096];

    if(getWebState(json, sizeof(json))){
        sendJSON(clientSocket, json);
    }
    else{
        const char *error =
            "HTTP/1.1 500 Internal Server Error\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        sendAll(clientSocket, error, strlen(error));
    }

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

