CC = gcc
CPPFLAGS += -I.
CFLAGS += -std=gnu99 -Wall -Wextra -pedantic

.PHONY: all clean

all: client-bin serveur-bin

client-bin: client/main.c client/client.c client/client.h transfer/transfer.h commun/opt.h
	$(CC) $(CPPFLAGS) $(CFLAGS) client/main.c client/client.c $(LDFLAGS) -o $@ $(LDLIBS)

serveur-bin: serveur/main.c serveur/server.c serveur/server.h commun/opt.h
	$(CC) $(CPPFLAGS) $(CFLAGS) serveur/main.c serveur/server.c $(LDFLAGS) -o $@ $(LDLIBS)

clean:
	rm -f client-bin serveur-bin
