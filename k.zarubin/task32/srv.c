#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/tmp/socket30"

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
    if (listen(fd, 1) == -1){
        perror("listen");
        close(fd);
        return 1;
    }
    printf("Waiting for client connection..\n\n");

    int cfd = accept(fd, NULL, NULL);
    if (cfd == -1){
        perror("accept");
        close(fd);
        return 1;
    }
    printf("Client connected to server!\n\n");

    char buf[101];
    ssize_t n;
    while((n = read(cfd, buf, sizeof(buf))) > 0){
        for (int i = 0; i < n; i++){
            buf[i] = (char)toupper(buf[i]);
        }
        write(1, buf, (size_t)n);
    }
    if (n == -1) perror("read");
    close(cfd); close(fd);
    unlink(SOCKET_PATH);
    return 0;
}
