#include "dserver.h"

int main(int argc, char *argv[]) {
    if(argc < 2) {
        printf("Invalid number of arguments\n");
        printf("Usage:\n");
        printf("  Add document: %s -a \"title\" \"authors\" \"year\" \"path\"\n", argv[0]);
        printf("  Consult document: %s -c key\n", argv[0]);
        printf("  Delete document: %s -d key\n", argv[0]);
        printf("  Count lines with keyword: %s -l key \"keyword\"\n", argv[0]);
        printf("  Search keyword: %s -s \"keyword\" [nr_processes]\n", argv[0]);
        printf("  Shutdown server: %s -f\n", argv[0]);
        return 1;
    }

    char fifo_client[64];
    sprintf(fifo_client, CLIENT_FIFO_TEMPLATE, getpid());
    
    if (mkfifo(fifo_client, 0666) == -1) {
        perror("mkfifo");
        return 1;
    }

    char msg[MAX_BUFFER];
    memset(msg, 0, sizeof(msg));

    if(strcmp(argv[1], "-a") == 0 && argc == 6) {
        sprintf(msg, "ADD;%s;%s;%s;%s;%d", argv[2], argv[3], argv[4], argv[5], getpid());
    } else if(strcmp(argv[1], "-c") == 0 && argc == 3) {
        sprintf(msg, "CONSULT;%s;%d", argv[2], getpid());
    } else if(strcmp(argv[1], "-d") == 0 && argc == 3) {
        sprintf(msg, "DEL;%s;%d", argv[2], getpid());
    } else if(strcmp(argv[1], "-l") == 0 && argc == 4) {
        sprintf(msg, "LINES;%s;%s;%d", argv[2], argv[3], getpid());
    } else if(strcmp(argv[1], "-s") == 0 && argc == 3) {
        sprintf(msg, "SEARCH;%s;1;%d", argv[2], getpid());
    } else if(strcmp(argv[1], "-s") == 0 && argc == 4) {
        sprintf(msg, "SEARCH;%s;%s;%d", argv[2], argv[3], getpid());
    } else if(strcmp(argv[1], "-f") == 0 && argc == 2) {
        sprintf(msg, "CLOSE;%d", getpid());
    } else {
        printf("Invalid command\n");
        unlink(fifo_client);
        return 1;
    }

    int dserver_fd = open(SERVER_FIFO, O_WRONLY);
    if (dserver_fd == -1) {
        perror("open server fifo");
        unlink(fifo_client);
        return 1;
    }

    if (write(dserver_fd, msg, strlen(msg)+1) == -1) {
        perror("write");
        close(dserver_fd);
        unlink(fifo_client);
        return 1;
    }
    close(dserver_fd);

    int dclient_fd = open(fifo_client, O_RDONLY);
    if (dclient_fd == -1) {
        perror("open client fifo");
        unlink(fifo_client);
        return 1;
    }

    char reply[MAX_BUFFER];
    int bytes_read = read(dclient_fd, reply, MAX_BUFFER-1);
    if (bytes_read > 0) {
        reply[bytes_read] = '\0';
        printf("%s", reply);
    } else {
        perror("read");
    }

    close(dclient_fd);
    unlink(fifo_client);

    return 0;
}