#include "dserver.h"

Doc documents[MAX_DOCS];
int num_docs = 0;
char document_folder[256] = "";

int save() {
    char all_meta[MAX_DOCS * MAX_BUFFER] = "";
    for(int i = 0; i < num_docs; i++) { //juntar os dados todos
        char meta[MAX_BUFFER];
        snprintf(meta, sizeof(meta), "Id: %d,\nTitle: %s,\nAuthors: %s,\nYear: %s,\nPath: %s;\n\n", 
                documents[i].id, documents[i].title, documents[i].authors, 
                documents[i].year, documents[i].path);
        strcat(all_meta, meta);
        printf("DEBUG - Saving year: '%s'\n", documents[i].year);
    }
    int fd = open("data.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (write(fd, all_meta, strlen(all_meta)) == -1) close(fd);
    close(fd);
    return 0;
}

int load() {
    int fd = open("data.txt", O_RDWR | O_CREAT, 0644);
    char buffer[MAX_DOCS * MAX_BUFFER];
    int bytes_read = read(fd, buffer, sizeof(buffer)-1);
    close(fd);
    buffer[bytes_read] = '\0';
    num_docs = 0;
    char *doc_start = buffer;
    while (doc_start && num_docs < MAX_DOCS) {
        char *id_line = strstr(doc_start, "Id: "); //próxima linha
        if (!id_line) break;
        int id;
        char title[200], authors[200], year[5], path[64];
        if (sscanf(id_line, "Id: %d,", &id) != 1) break;
        char *title_line = strstr(id_line, "Title: ");
        if (!title_line || sscanf(title_line, "Title: %199[^,],", title) != 1) break;
        char *authors_line = strstr(title_line, "Authors: ");
        if (!authors_line || sscanf(authors_line, "Authors: %199[^,],", authors) != 1) break;
        char *year_line = strstr(authors_line, "Year: ");
        if (!year_line || sscanf(year_line, "Year: %4[^,],", year) != 1) break;
        char *path_line = strstr(year_line, "Path: ");
        if (!path_line || sscanf(path_line, "Path: %63[^;];", path) != 1) break;
        documents[num_docs].id = id;
        strncpy(documents[num_docs].title, title, sizeof(documents[num_docs].title));
        strncpy(documents[num_docs].authors, authors, sizeof(documents[num_docs].authors));
        strncpy(documents[num_docs].year, year, sizeof(documents[num_docs].year));
        strncpy(documents[num_docs].path, path, sizeof(documents[num_docs].path));
        num_docs++;
        doc_start = strstr(path_line, "\n\n");
    }

    return 0;
}

int rewrite_all() { //função para o delete
    int fd = open("data.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd == -1) {
        perror("Erro ao abrir arquivo para reescrita");
        return -1;
    }
    for(int i = 0; i < num_docs; i++) {
        char meta[MAX_BUFFER];
        int len = snprintf(meta, sizeof(meta),
            "Id: %d,\nTitle: %s,\nAuthors: %s,\nYear: %s,\nPath: %s;\n\n",
            documents[i].id, documents[i].title, documents[i].authors,
            documents[i].year, documents[i].path);
        if(write(fd, meta, len) != len) {
            perror("Erro ao escrever metadados");
            close(fd);
            return -1;
        }
    }
    close(fd);
    return 0;
}

int save_next_id(int doc_id) {
    int fd = open(NEXT_ID_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd == -1) return -1;
    char buffer[MAX_BUFFER];
    int next_id = snprintf(buffer, sizeof(buffer), "%d\n", doc_id);
    if(write(fd, buffer, next_id) != next_id) {
        perror("Erro ao gravar próximo id.");
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

int load_next_id() {
    int fd = open(NEXT_ID_FILE, O_RDONLY);
    if(fd == -1) return 1; // Se ficheiro for criado do 0, next_id começa com 1
    char buffer[32];
    ssize_t n = read(fd, buffer, sizeof(buffer)-1);
    if (n <= 0) {
        close(fd);
        return 1;
    }
    buffer[n] = '\0';
    close(fd);
    return atoi(buffer);
}

int handle_add(char *title, char *authors, char *year, char *path) {
    if(num_docs >= MAX_DOCS) return -1;
    for (int i = 0; i < num_docs; i++) {
        if (strcmp(documents[i].path, path) == 0) {
            return -1;
        }
    }
    Doc novo_documento;
    int doc_id = load_next_id();
    novo_documento.id = doc_id;
    strncpy(novo_documento.title, title, sizeof(novo_documento.title));
    strncpy(novo_documento.authors, authors, sizeof(novo_documento.authors));
    strncpy(novo_documento.year, year, sizeof(novo_documento.year));
    strncpy(novo_documento.path, path, sizeof(novo_documento.path));
    documents[num_docs++] = novo_documento;
    save();
    if(save_next_id(doc_id+1) != 0) return -1;
    return novo_documento.id;
}

char *handle_consult(int doc_id) {
    static char info[MAX_BUFFER];
    load();
    for (int i = 0; i < num_docs; i++) {
        if (documents[i].id == doc_id) {
            snprintf(info, MAX_BUFFER, "Title: %s\nAuthors: %s\nYear: %s\nPath: %s\n", 
                    documents[i].title, documents[i].authors, 
                    documents[i].year, documents[i].path);
            return info;
        }
    }
    snprintf(info, MAX_BUFFER, "Document %d does not exist.\n", doc_id);
    return info;
}

int handle_delete(int doc_id) {
    int found_index = -1;
    load();
    for (int i = 0; i < num_docs; i++) {
        if (documents[i].id == doc_id) {
            found_index = i;
            break;
        }
    }
    if (found_index == -1) return -1; //se não existir não acontece nada
    for (int i = found_index; i < num_docs - 1; i++) {
        documents[i] = documents[i + 1];
    }
    num_docs--;
    rewrite_all();
    return 0;
}

int handle_lines(int doc_id, const char *keyword) {
    load();
    Doc *doc = NULL;
    for (int i = 0; i < num_docs; i++) {
        if (documents[i].id == doc_id) {
            doc = &documents[i];
            break;
        }
    }
    if (doc == NULL) {
        fprintf(stderr, "Documento %d não encontrado\n", doc_id);
        return -1;
    }
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", document_folder, doc->path);
    int pfd[2];
    if (pipe(pfd) == -1) {
        perror("pipe");
        return -1;
    }
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    } else if (pid == 0) { // Processo filho
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[1]);
        execlp("grep", "grep", "-c", "-w", keyword, full_path, NULL);
        _exit(1);
    } else { // Processo pai
        close(pfd[1]);
        char result[32] = {0};
        ssize_t bytes_read = read(pfd[0], result, sizeof(result) - 1);
        int status;
        waitpid(pid, &status, 0);
        close(pfd[0]);
        if (bytes_read <= 0) return 0;
        return atoi(result);
    }
}

int handle_search(const char *keyword, int max_processes, int *found_ids) {
    int pids[num_docs];
    int active_processes = 0;
    int result_count = 0;
    load();
    for(int i = 0; i < num_docs; i++) {      
        while(active_processes >= max_processes) {
            int status;
            pid_t done_pid = wait(&status);
            for(int j = 0; j < num_docs; j++) {
                if(pids[j] == done_pid) {
                    if(WEXITSTATUS(status) == 0) found_ids[result_count++] = documents[j].id;                   
                    active_processes--;
                    break;
                }
            }
        }      
        pid_t pid = fork();        
        if(pid == 0) { // Processo filho
            char full_path[512];
            snprintf(full_path, sizeof(full_path), "%s/%s", document_folder, documents[i].path);
            access(full_path, R_OK);
            execlp("grep", "grep", "-q", "-w", "--", keyword, full_path, NULL);
            _exit(1);
        } else { // Processo pai
            pids[i] = pid;
            active_processes++;
        }
    }
    while(active_processes > 0) {
        int status;
        pid_t done_pid = wait(&status);
        for(int j = 0; j < num_docs; j++) {
            if(pids[j] == done_pid && WIFEXITED(status)) {
                if(WEXITSTATUS(status) == 0) {
                    found_ids[result_count++] = documents[j].id;
                }
                active_processes--;
                break;
            }
        }
    }
    return result_count;
}

int main(int argc, char *argv[]) {
    strncpy(document_folder, argv[1], sizeof(document_folder));
    unlink(SERVER_FIFO);
    if (mkfifo(SERVER_FIFO, 0666) == -1) { //executa a função, e se der erro, mostra o erro
        perror("mkfifo");
        return 1;
    }
    printf("Server inicialized. Waiting for connections...\n");
    int server_fd = open(SERVER_FIFO, O_RDWR);
    if (server_fd == -1) {
        perror("open");
        unlink(SERVER_FIFO);
        return 1;
    }
    while (1) {
        char buffer[MAX_BUFFER];
        int bytes_read = read(server_fd, buffer, MAX_BUFFER);
        if (bytes_read <= 0) {
            continue;
        }
        buffer[bytes_read] = '\0';
        printf("Message recieved: %s\n", buffer);
        pid_t pid = fork();
        if(pid < 0) continue;
        if(pid == 0) {
            int client_pid;
            char buffer_cpy[MAX_BUFFER];
            strncpy(buffer_cpy, buffer, MAX_BUFFER);
            char reply[MAX_BUFFER];
            char *command[6];
            int i = 0;
            char *cmd = strtok(buffer_cpy, ";");
            while(cmd != NULL && i < 6) {
                command[i++] = cmd;
                cmd = strtok(NULL, ";");
            }
            client_pid = atoi(command[i-1]);
            if(strcmp(command[0], "ADD") == 0) {
                if(i != 6) {
                    snprintf(reply, MAX_BUFFER, "Invalid number of arguments for ADD\n");
                } else {
                    int newdoc_id = handle_add(command[1], command[2], command[3], command[4]);
                    if (newdoc_id == -1) {
                        snprintf(reply, MAX_BUFFER, "Failed to add document\n");
                    } else {
                        snprintf(reply, MAX_BUFFER, "Document %d indexed\n", newdoc_id);
                    }
                }
            } else if(strcmp(command[0], "CONSULT") == 0) {
                if(i != 3) {
                    snprintf(reply, MAX_BUFFER, "Invalid number of arguments for CONSULT\n");
                } else {
                    int doc_id = atoi(command[1]);
                    snprintf(reply, MAX_BUFFER, "%s", handle_consult(doc_id));
                }
            } else if(strcmp(command[0], "DEL") == 0) {
                if(i != 3) {
                    snprintf(reply, MAX_BUFFER, "Invalid number of arguments for DEL\n");
                } else {
                    int doc_id = atoi(command[1]);
                    if(handle_delete(doc_id) == 0) {
                        snprintf(reply, MAX_BUFFER, "Index entry %d deleted\n", doc_id);
                    } else {
                        snprintf(reply, MAX_BUFFER, "Failed to delete document %d\n", doc_id);
                    }
                }
            } else if(strcmp(command[0], "LINES") == 0) {
                if(i != 4) {
                    snprintf(reply, MAX_BUFFER, "Invalid number of arguments for LINES\n");
                } else {
                    int doc_id = atoi(command[1]);
                    int contador = handle_lines(doc_id, command[2]);
                    if(contador == -1) {
                        snprintf(reply, MAX_BUFFER, "Document %d does not contain keyword '%s'\n", doc_id, command[2]);
                    } else {
                        snprintf(reply, MAX_BUFFER, "%d\n", contador);
                    }
                }
            } else if(strcmp(command[0], "SEARCH") == 0) {
                if(i != 4) {
                    snprintf(reply, MAX_BUFFER, "Invalid number of arguments for SEARCH\n");
                } else {
                    int found_ids[num_docs];
                    int count = handle_search(command[1], atoi(command[2]), found_ids);
                    if(count == 0) {
                        snprintf(reply, MAX_BUFFER, "[]\n");
                    } else {
                        char ids_list[MAX_BUFFER] = "[";
                        for(int j = 0; j < count; j++) {
                            char temp[16];
                            snprintf(temp, sizeof(temp), "%d%s", found_ids[j], (j < count-1) ? ", " : "");
                            strcat(ids_list, temp);
                        }
                        strcat(ids_list, "]");
                        snprintf(reply, MAX_BUFFER, "%s\n", ids_list);
                    }
                }
            } else if(strcmp(command[0], "CLOSE") == 0) {
                if(i != 2) {
                    snprintf(reply, MAX_BUFFER, "Invalid number of arguments for CLOSE\n");
                } else {
                    snprintf(reply, MAX_BUFFER, "Server is shutting down\n");
                    char client_fifo[64];
                    sprintf(client_fifo, CLIENT_FIFO_TEMPLATE, client_pid);
                    int client_fd = open(client_fifo, O_WRONLY);
                    if (client_fd == -1) {
                        perror("open client fifo");
                        _exit(1);
                    }
                    write(client_fd, reply, strlen(reply) + 1);
                    close(client_fd);
                    kill(getppid(), SIGTERM);  // sinal para o processo pai em como vai desligar servidor
                    _exit(0);
                }
            }
            char client_fifo[64];
            sprintf(client_fifo, CLIENT_FIFO_TEMPLATE, client_pid);
            int client_fd = open(client_fifo, O_WRONLY);
            if (client_fd == -1) {
                perror("open client fifo");
                _exit(1);
            }
            write(client_fd, reply, strlen(reply) + 1);
            close(client_fd);
            _exit(0);
        }
    }
    close(server_fd);
    unlink(SERVER_FIFO);
    return 0;
}