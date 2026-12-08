#ifndef COMMUN_OPT_H
#define COMMUN_OPT_H
#include <getopt.h>


// rectification, bel et bien utilisé
static const struct option client_options_longues[] = {
    {"help", no_argument, 0, 'h'},
    {"server", required_argument, 0, 's'},
    {"serveur", required_argument, 0, 's'},
    {"port", required_argument, 0, 'P'},
    {"password", required_argument, 0, 'p'},
    {"source", required_argument, 0, 'f'},
    {"upload", no_argument, 0, 'u'},
    {"compress", no_argument, 0, 'z'},
    {"download", no_argument, 0, 'd'},
    {"remove", no_argument, 0, 'r'},
    {"interactive", no_argument, 0, 'i'},
    {0, 0, 0, 0}
};

static const struct option serveur_options_longues[] = {
    {"help", no_argument, 0, 'h'},
    {"port", required_argument, 0, 'P'},
    {"password", required_argument, 0, 'p'},
    {"root", required_argument, 0, 'r'},
    {"multi", no_argument, 0, 'm'},
    {0, 0, 0, 0}
};

#endif