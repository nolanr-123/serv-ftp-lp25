CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -Wpedantic -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700
LDFLAGS ?=

NETWORK_SOURCES = network/tcp.c network/protocole.c
TRANSFER_SOURCES = transfer/transfer.c

CLIENT_SOURCES = client/main.c client/client.c client/interface.c \
                 $(NETWORK_SOURCES) $(TRANSFER_SOURCES)
SERVER_SOURCES = server/main.c server/server.c server/authentification.c \
                 server/droits.c server/fichiers.c \
                 $(NETWORK_SOURCES) $(TRANSFER_SOURCES)

.PHONY: all clean

all: client_app server_app

client_app: $(CLIENT_SOURCES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(CLIENT_SOURCES) -lncurses -lz -lm

server_app: $(SERVER_SOURCES)
	$(CC) $(CFLAGS) $(LDFLAGS) -pthread -o $@ $(SERVER_SOURCES) -lz

clean:
	rm -f client_app server_app
