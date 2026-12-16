
# Stage 1: Compile the C server
FROM gcc:14-bookworm AS builder

WORKDIR /app

COPY src/game.c src/game.h src/server.c ./src/

RUN gcc -Wall -Wextra -Werror -std=c11 \
    src/server.c src/game.c -o server


# Stage 2: Run the application
FROM debian:bookworm-slim

WORKDIR /app

COPY --from=builder /app/server ./server
COPY public/ ./public/

ENV BLUFFMASTER_HOST=0.0.0.0

EXPOSE 8080

USER 10001:10001

CMD ["./server"]
