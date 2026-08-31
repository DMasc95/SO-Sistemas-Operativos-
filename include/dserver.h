#ifndef DSERVER_H
#define DSERVER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>

#define MAX_DOCS 1000
#define MAX_BUFFER 512 
#define SERVER_FIFO "/tmp/doc_server_fifo"
#define CLIENT_FIFO_TEMPLATE "/tmp/doc_client_%d_fifo"
#define NEXT_ID_FILE "next_id.txt"

typedef struct {
    int id;
    char title[200];
    char authors[200];
    char year[5];
    char path[64];
} Doc;

extern Doc documents[MAX_DOCS];
extern int num_docs;
extern char document_folder[256];

// Function declarations
int save();
int load();
int rewrite_all();
int save_next_id(int doc_id);
int load_next_id();
int handle_add(char *title, char *authors, char *year, char *path);
char *handle_consult(int doc_id);
int handle_delete(int doc_id);
int handle_lines(int doc_id, const char *keyword);
int handle_search(const char *keyword, int max_processes,int *found_ids);

#endif