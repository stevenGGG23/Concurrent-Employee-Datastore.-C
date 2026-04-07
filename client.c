/*
 * client.c - Interactive employee search client for CSCI3240 Project 3
 * Connects to the server and lets the user add/search employee records.
 */
#include "csapp.h"

#define MAXBUF 8192

void print_menu() {
    printf("(1) Add record\n");
    printf("(2) Search by Name\n");
    printf("(3) Search by Zip Code\n");
    printf("(4) Search by Salary\n");
    printf("(5) Terminate\n");
}

void read_input(char *buf, int size) {
    fgets(buf, size, stdin);
    buf[strcspn(buf, "\n")] = '\0';
}

/* Read lines from server until END sentinel */
void recv_and_print(rio_t *rio) {
    char buf[MAXBUF];
    printf("Message From Server:\n");
    while (Rio_readlineb(rio, buf, MAXBUF) > 0) {
        if (strncmp(buf, "END", 3) == 0)
            break;
        printf("%s", buf);
    }
    printf("\n");
}

int main(int argc, char **argv) {
    int clientfd;
    rio_t rio;
    char choice[8];

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <host> <port>\n", argv[0]);
        exit(0);
    }

    clientfd = Open_clientfd(argv[1], argv[2]);
    Rio_readinitb(&rio, clientfd);

    while (1) {
        print_menu();
        printf("Select an option [1,2,3,4 or 5]: ");
        read_input(choice, sizeof(choice));

        if (strcmp(choice, "1") == 0) {
            char fname[MAXBUF], lname[MAXBUF], zip[MAXBUF];
            char dept[MAXBUF], sal[MAXBUF], record[MAXBUF], buf[MAXBUF];

            printf("Enter First Name: ");  read_input(fname, sizeof(fname));
            printf("Enter Last Name: ");   read_input(lname, sizeof(lname));
            printf("Enter Zip Code: ");    read_input(zip,   sizeof(zip));
            printf("Enter Department: ");  read_input(dept,  sizeof(dept));
            printf("Enter Salary: ");      read_input(sal,   sizeof(sal));

            snprintf(record, sizeof(record), "%s,%s,%s,%s,%s", fname, lname, zip, dept, sal);
            snprintf(buf, sizeof(buf), "1\n%s\n", record);
            Rio_writen(clientfd, buf, strlen(buf));
            recv_and_print(&rio);

        } else if (strcmp(choice, "2") == 0) {
            char fname[MAXBUF], lname[MAXBUF], buf[MAXBUF];

            printf("Enter first name: "); read_input(fname, sizeof(fname));
            printf("Enter last name: ");  read_input(lname, sizeof(lname));

            snprintf(buf, sizeof(buf), "2\n%s\n%s\n", fname, lname);
            Rio_writen(clientfd, buf, strlen(buf));
            recv_and_print(&rio);

        } else if (strcmp(choice, "3") == 0) {
            char zip[MAXBUF], buf[MAXBUF];

            printf("Enter Zip Code: "); read_input(zip, sizeof(zip));

            snprintf(buf, sizeof(buf), "3\n%s\n", zip);
            Rio_writen(clientfd, buf, strlen(buf));
            recv_and_print(&rio);

        } else if (strcmp(choice, "4") == 0) {
            char sal[MAXBUF], op[MAXBUF], buf[MAXBUF];

            printf("Enter Salary: ");
            read_input(sal, sizeof(sal));
            printf("Enter Comparision Type ['>','<','==','>=','<=']: ");
            read_input(op, sizeof(op));

            snprintf(buf, sizeof(buf), "4\n%s\n%s\n", sal, op);
            Rio_writen(clientfd, buf, strlen(buf));
            recv_and_print(&rio);

        } else if (strcmp(choice, "5") == 0) {
            char rbuf[MAXBUF];
            Rio_writen(clientfd, "5\n", 2);
            Rio_readlineb(&rio, rbuf, MAXBUF);
            printf("Message From Server:\n%s\n", rbuf);
            break;

        } else {
            printf("Invalid option.\n\n");
        }
    }

    Close(clientfd);
    return 0;
}