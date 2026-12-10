#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stropts.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "/tmp/socket32"
#define MAX_CLIENTS 64

static volatile sig_atomic_t got_io = 0;

static void on_sigpoll(int sig){
    (void)sig;
    got_io = 1;
}

static int make_async(int fd){
    int fl = fcntl(fd, F_GETFL);
    if (fl == -1) return -1;
    if (fcntl(fd, F_SETFL, fl | O_NONBLOCK) == -1) return -1;
    return ioctl(fd, I_SETSIG, S_INPUT | S_RDNORM | S_HANGUP);
}

static int drain_client(int cfd){
    char buf[101];
    while (1){
        ssize_t n = read(cfd, buf, sizeof(buf));
        if (n > 0){
            for (ssize_t k = 0; k < n; k++)
                buf[k] = (char)toupper((unsigned char)buf[k]);
            write(1, buf, (size_t)n);
            continue;
        }
        if (n == 0) return 1;
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) return 0;
        perror("read");
        return 1;
    }
}

int main(void){
    int clients[MAX_CLIENTS];
    for (int i = 0; i < MAX_CLIENTS; i++) clients[i] = -1;

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigpoll;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGPOLL, &sa, NULL) == -1){
        perror("sigaction");
        return 1;
    }

    sigset_t block, old;
    sigemptyset(&block);
    sigaddset(&block, SIGPOLL);
    sigprocmask(SIG_BLOCK, &block, &old);

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1){ perror("socket"); return 1; }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    unlink(SOCKET_PATH);
    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1){
        perror("bind");
        close(fd);
        return 1;
    }
    if (listen(fd, 5) == -1){
        perror("listen");
        close(fd);
        unlink(SOCKET_PATH);
        return 1;
    }
    if (make_async(fd) == -1){
        perror("make_async");
        close(fd);
        unlink(SOCKET_PATH);
        return 1;
    }
    printf("Waiting for client connection..\n\n");

    while (1){
        while (!got_io) { sigsuspend(&old); }
        got_io = 0;

        while (1){
            int cfd = accept(fd, NULL, NULL);
            if (cfd == -1){
                if (errno == EINTR || errno == ECONNABORTED) continue;
                if (errno != EAGAIN && errno != EWOULDBLOCK) perror("accept");
                break;
            }
            int slot = -1;
            for (int i = 0; i < MAX_CLIENTS; i++){
                if (clients[i] == -1){ slot = i; break; }
            }
            if (slot == -1 || make_async(cfd) == -1){
                fprintf(stderr, "Cannot serve client\n");
                close(cfd);
                continue;
            }
            clients[slot] = cfd;
            printf("Client connected (%d)\n", cfd);
            if (drain_client(cfd)){
                printf("Client disconnected (%d)\n\n", cfd);
                close(cfd);
                clients[slot] = -1;
            }
        }

        for (int i = 0; i < MAX_CLIENTS; i++){
            if (clients[i] == -1) continue;
            if (drain_client(clients[i])){
                printf("Client disconnected (%d)\n\n", clients[i]);
                close(clients[i]);
                clients[i] = -1;
            }
        }
    }

    close(fd);
    unlink(SOCKET_PATH);
    return 0;
}
