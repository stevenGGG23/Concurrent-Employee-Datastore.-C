/*
 * server.c - Concurrent employee datastore server for CSCI3240 Project 4
 * Handles multiple clients using threads and a reader-writer lock for
 * safe access to records.csv.
 */
#include "csapp.h"

#define RECORDS_FILE "records.csv"
#define MAXBUF 8192

/* Reader-writer lock struct — prioritizes writers over readers */
typedef struct {
    sem_t mutex;
    sem_t write_lock;
    sem_t read_try;
    int   readers;
    int   writers_waiting;
} rwlock_t;

rwlock_t rw;

void rwlock_init(rwlock_t *rw) {
    Sem_init(&rw->mutex,      0, 1);
    Sem_init(&rw->write_lock, 0, 1);
    Sem_init(&rw->read_try,   0, 1);
    rw->readers         = 0;
    rw->writers_waiting = 0;
}

void read_lock(rwlock_t *rw) {
    P(&rw->read_try);           /* block if a writer is waiting */
    P(&rw->mutex);
    rw->readers++;
    if (rw->readers == 1)
        P(&rw->write_lock);     /* first reader locks out writers */
    V(&rw->mutex);
    V(&rw->read_try);
}

void read_unlock(rwlock_t *rw) {
    P(&rw->mutex);
    rw->readers--;
    if (rw->readers == 0)
        V(&rw->write_lock);     /* last reader lets a writer in */
    V(&rw->mutex);
}

void write_lock(rwlock_t *rw) {
    P(&rw->mutex);
    rw->writers_waiting++;
    if (rw->writers_waiting == 1)
        P(&rw->read_try);       /* block new readers while writers are waiting */
    V(&rw->mutex);
    P(&rw->write_lock);
}

void write_unlock(rwlock_t *rw) {
    V(&rw->write_lock);
    P(&rw->mutex);
    rw->writers_waiting--;
    if (rw->writers_waiting == 0)
        V(&rw->read_try);       /* no more writers, readers can go again */
    V(&rw->mutex);
}

/* Append a new record — needs write lock since we're modifying the file */
void add_record(int connfd, char *data) {
    write_lock(&rw);

    FILE *fp = fopen(RECORDS_FILE, "a");
    if (!fp) {
        write_unlock(&rw);
        Rio_writen(connfd, "Error: could not open records file\n", 36);
        Rio_writen(connfd, "END\n", 4);
        return;
    }
    fprintf(fp, "%s\n", data);
    fclose(fp);

    write_unlock(&rw);

    Rio_writen(connfd, "Record added Successfully!!\n", 28);
    Rio_writen(connfd, "END\n", 4);
}

/* Search by first and last name */
void search_by_name(int connfd, char *fname, char *lname) {
    char line[MAXBUF], result[MAXBUF * 10];
    int found = 0;
    result[0] = '\0';

    read_lock(&rw);

    FILE *fp = fopen(RECORDS_FILE, "r");
    if (!fp) {
        read_unlock(&rw);
        Rio_writen(connfd, "Error: could not open records file\n", 36);
        Rio_writen(connfd, "END\n", 4);
        return;
    }
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = '\0';

        char tmp[MAXBUF];
        strncpy(tmp, line, sizeof(tmp));

        char *f = strtok(tmp, ",");
        char *l = strtok(NULL, ",");
        if (f && l && strcmp(f, fname) == 0 && strcmp(l, lname) == 0) {
            strcat(result, line);
            strcat(result, "\n");
            found = 1;
        }
    }
    fclose(fp);

    read_unlock(&rw);

    if (found) Rio_writen(connfd, result, strlen(result));
    else       Rio_writen(connfd, "No record found!!\n", 18);
    Rio_writen(connfd, "END\n", 4);
}

/* Search by zip code */
void search_by_zip(int connfd, char *zip) {
    char line[MAXBUF], result[MAXBUF * 10];
    int found = 0;
    result[0] = '\0';

    read_lock(&rw);

    FILE *fp = fopen(RECORDS_FILE, "r");
    if (!fp) {
        read_unlock(&rw);
        Rio_writen(connfd, "Error: could not open records file\n", 36);
        Rio_writen(connfd, "END\n", 4);
        return;
    }
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = '\0';

        char tmp[MAXBUF];
        strncpy(tmp, line, sizeof(tmp));

        strtok(tmp, ",");
        strtok(NULL, ",");
        char *z = strtok(NULL, ",");
        if (z && strcmp(z, zip) == 0) {
            strcat(result, line);
            strcat(result, "\n");
            found = 1;
        }
    }
    fclose(fp);

    read_unlock(&rw);

    if (found) Rio_writen(connfd, result, strlen(result));
    else       Rio_writen(connfd, "No record found!!\n", 18);
    Rio_writen(connfd, "END\n", 4);
}

/* Search by salary with a comparison operator */
void search_by_salary(int connfd, int sal, char *op) {
    char line[MAXBUF], result[MAXBUF * 10];
    int found = 0;
    result[0] = '\0';

    read_lock(&rw);

    FILE *fp = fopen(RECORDS_FILE, "r");
    if (!fp) {
        read_unlock(&rw);
        Rio_writen(connfd, "Error: could not open records file\n", 36);
        Rio_writen(connfd, "END\n", 4);
        return;
    }
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = '\0';

        char tmp[MAXBUF];
        strncpy(tmp, line, sizeof(tmp));

        strtok(tmp, ",");
        strtok(NULL, ",");
        strtok(NULL, ",");
        strtok(NULL, ",");
        char *s = strtok(NULL, ",");
        if (!s) continue;

        int emp_sal = atoi(s);
        int match   = 0;

        if      (strcmp(op, ">")  == 0) match = emp_sal >  sal;
        else if (strcmp(op, "<")  == 0) match = emp_sal <  sal;
        else if (strcmp(op, ">=") == 0) match = emp_sal >= sal;
        else if (strcmp(op, "<=") == 0) match = emp_sal <= sal;
        else if (strcmp(op, "==") == 0) match = emp_sal == sal;

        if (match) {
            strcat(result, line);
            strcat(result, "\n");
            found = 1;
        }
    }
    fclose(fp);

    read_unlock(&rw);

    if (found) Rio_writen(connfd, result, strlen(result));
    else       Rio_writen(connfd, "No record found!!\n", 18);
    Rio_writen(connfd, "END\n", 4);
}

/* Each client gets its own thread */
void *handle_client(void *vargp) {
    int connfd = *((int *)vargp);
    Free(vargp);
    Pthread_detach(pthread_self());

    rio_t rio;
    char buf[MAXBUF];
    Rio_readinitb(&rio, connfd);

    while (Rio_readlineb(&rio, buf, MAXBUF) > 0) {
        buf[strcspn(buf, "\n")] = '\0';

        if (strcmp(buf, "1") == 0) {
            char data[MAXBUF];
            Rio_readlineb(&rio, data, MAXBUF);
            data[strcspn(data, "\n")] = '\0';
            add_record(connfd, data);

        } else if (strcmp(buf, "2") == 0) {
            char fname[MAXBUF], lname[MAXBUF];
            Rio_readlineb(&rio, fname, MAXBUF);
            fname[strcspn(fname, "\n")] = '\0';
            Rio_readlineb(&rio, lname, MAXBUF);
            lname[strcspn(lname, "\n")] = '\0';
            search_by_name(connfd, fname, lname);

        } else if (strcmp(buf, "3") == 0) {
            char zip[MAXBUF];
            Rio_readlineb(&rio, zip, MAXBUF);
            zip[strcspn(zip, "\n")] = '\0';
            search_by_zip(connfd, zip);

        } else if (strcmp(buf, "4") == 0) {
            char sal_str[MAXBUF], op[MAXBUF];
            Rio_readlineb(&rio, sal_str, MAXBUF);
            sal_str[strcspn(sal_str, "\n")] = '\0';
            Rio_readlineb(&rio, op, MAXBUF);
            op[strcspn(op, "\n")] = '\0';
            search_by_salary(connfd, atoi(sal_str), op);

        } else if (strcmp(buf, "5") == 0) {
            Rio_writen(connfd, "Connection Closed!!\n", 20);
            break;
        }
    }

    Close(connfd);
    return NULL;
}

int main(int argc, char **argv) {
    int listenfd, *connfdp;
    socklen_t clientlen;
    struct sockaddr_storage clientaddr;
    char hostname[MAXLINE], port[MAXLINE];
    pthread_t tid;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(0);
    }

    rwlock_init(&rw);

    listenfd = Open_listenfd(argv[1]);
    printf("Server listening on port %s\n", argv[1]);

    while (1) {
        clientlen = sizeof(struct sockaddr_storage);

        /* malloc so each thread gets its own connfd copy */
        connfdp  = Malloc(sizeof(int));
        *connfdp = Accept(listenfd, (SA *)&clientaddr, &clientlen);

        Getnameinfo((SA *)&clientaddr, clientlen,
                    hostname, MAXLINE, port, MAXLINE, 0);
        printf("Connected to (%s, %s)\n", hostname, port);

        Pthread_create(&tid, NULL, handle_client, connfdp);
    }
}