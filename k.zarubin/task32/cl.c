#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/tmp/socket32"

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
    
    char txt[128];
    snprintf(txt, sizeof(txt), "HeyyYyyyyYYYy! Imma CLIent wIth pId == %d\n", (int)getpid());
    if (write(fd, txt, strlen(txt)) == -1){
        perror("write");
        close(fd);
        return 1;
    }
    sleep(5);
    close(fd);
    return 0;
}
