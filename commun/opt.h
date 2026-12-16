#ifndef COMMUN_OPT_H
#define COMMUN_OPT_H
#include <getopt.h>


struct option options_client[] = {
    {.name="help",.has_arg=0,.flag=0,.val='h'},
    {.name="serveur",.has_arg=1,.flag=0,.val='s'},
    {.name="port",.has_arg=1,.flag=0,.val='P'},//si l'option pas appellé -> port par défault utilisé (2121)
    {.name="password",.has_arg=2,.flag=0,.val='p'},//si pas fournit à demander interactivement
    {.name="source",.has_arg=1,.flag=0,.val='f'},
    {.name="upload",.has_arg=2,.flag=0,.val='u'},
    {.name="compress",.has_arg=2,.flag=0,.val='z'},
    {.name="download",.has_arg=1,.flag=0,.val='d'},
    {.name="remove",.has_arg=1,.flag=0,.val='r'},
    {.name="interactive",.has_arg=0,.flag=0,.val='i'},
    {.name=0,.has_arg=0,.flag=0,.val=0}
};


struct option options_serveur[] = {
    {.name="help",.has_arg=0,.flag=0,.val='h'},
    {.name="port",.has_arg=1,.flag=0,.val='P'},
    {.name="password",.has_arg=1,.flag=0,.val='p'},
    {.name="root",.has_arg=1,.flag=0,.val='r'},
    {.name="multi",.has_arg=0,.flag=0,.val='m'},
    {.name=0,.has_arg=0,.flag=0,.val=0}
};

#endif