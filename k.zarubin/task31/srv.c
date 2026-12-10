#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/select.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/tmp/socket31"

int main(){
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1){
        perror("socket");
        return 1;
    }
    if (fd >= FD_SETSIZE){
        fprintf(stderr, "Socket descriptor is too large\n");
        close(fd);
        return 1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    unlink(SOCKET_PATH); /* если адрес с прошлого запуска останется, то при повторном запуске выпадет -1 и EADDRINUSE */
    
    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1){
        perror("bind");
        close(fd);
        return 1;
    }
    if (listen(fd, 10) == -1){
        perror("listen");
        close(fd);
        return 1;
    }
    printf("Waiting for client connection..\n\n");

    fd_set active, ready;
    FD_ZERO(&active); FD_SET(fd, &active);

    char buf[101];
    ssize_t n;
    int max_fd = fd;
    while(1) {
        ready = active;
        if (select(max_fd+1, &ready, NULL, NULL, NULL) == -1){
            if (errno == EINTR) continue;
            perror("select");
            break;
        }

        for (int i = 0; i <= max_fd; i++){
            if (!FD_ISSET(i, &ready)) continue;
            if (i == fd){
                int cfd = accept(fd, NULL, NULL);
                if (cfd == -1){
                    perror("accept");
                    continue;
                }
                if (cfd >= FD_SETSIZE){
                    fprintf(stderr, "Too many clients!\n\n");
                    close(cfd);
                    continue;
                }
                FD_SET(cfd, &active);
                if (cfd > max_fd) max_fd = cfd;
                printf("Client connected (%d)\n", cfd);

            } else {
                n = read(i, buf, sizeof(buf));
                if (n > 0){
                    for (ssize_t k = 0; k < n; k++){
                        buf[k] = (char)toupper((unsigned char)buf[k]);
                    }
                    write(1, buf, (size_t)n);
                } else {
                    if (n == -1) perror("read");
                    printf("Client disconnected (%d)\n", i);
                    close(i);
                    FD_CLR(i, &active);
                }
            }
        }
    }
    close(fd);
    unlink(SOCKET_PATH);
    return 0;
}
