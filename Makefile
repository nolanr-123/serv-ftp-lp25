CC = gcc
CPPFLAGS += -I.
CFLAGS += -std=gnu99 -Wall -Wextra -pedantic

.PHONY: all clean

all: client_app serveur_app

client_app: client/main.c client/client.c client/client.h \
	transfer/transfer.c transfer/transfer.h network/communication.c \
	network/communication.h \
	commun/action.h commun/opt.h
	$(CC) $(CPPFLAGS) $(CFLAGS) client/main.c client/client.c \
		transfer/transfer.c network/communication.c $(LDFLAGS) \
		-o $@ $(LDLIBS)

serveur_app: serveur/main.c serveur/server.c serveur/server.h \
	transfer/transfer.c transfer/transfer.h \
	network/communication.c network/communication.h commun/action.h \
	commun/opt.h
	$(CC) $(CPPFLAGS) $(CFLAGS) serveur/main.c serveur/server.c \
		transfer/transfer.c network/communication.c $(LDFLAGS) \
		-o $@ $(LDLIBS)

clean:
	rm -f client_app serveur_app
