#include <stdio.h>
#include <unistd.h>
#include <string.h>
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
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1){
        perror("connect");
        close(fd);
        return 1;
    }
    printf("Status: OK\n");
    
    const char *txt = "Aaaaa WHat a niCE TExT here sdgjhFDJHSncncncncOOOOOO;;;..\n";
    if (write(fd, txt, strlen(txt)) == -1){
        perror("write");
        close(fd);
        return 1;
    }
    close(fd);
    return 0;
}
