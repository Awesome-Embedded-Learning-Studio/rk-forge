/* 仅供 rk3568-lite 的内存根文件系统使用。 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/wait.h>
#include <unistd.h>

/* 只在模拟机里监督自己的子进程。第一次注入异常，第二次检查能否重新读串口。 */
static int service_test(void)
{
    if (mount("devpts", "/dev/pts", "devpts", 0, "ptmxmode=0666") < 0)
        return -1;
    int master = open("/dev/pts/ptmx", O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (master < 0 || grantpt(master) || unlockpt(master))
        return -1;
    char *tty = ptsname(master);
    if (!tty)
        return -1;
    for (int attempt = 1; attempt <= 2; attempt++) {
        pid_t pid = fork();
        if (pid < 0)
            return -1;
        if (pid == 0) {
            execl("/collector", "collector", tty, "--log", "/data", (char *)NULL);
            _exit(127);
        }
        /* 单帧：序号 1，测量值 10，校验和 11。 */
        const unsigned char frame[] = {0xa5, 0x5a, 1, 10, 0, 11};
        struct stat st;
        for (int i = 0; i < 100 && stat("/data", &st); i++)
            usleep(50000);
        if (write(master, frame, sizeof frame) != sizeof frame)
            return -1;
        for (int i = 0; i < 100 && (stat("/data", &st) || !st.st_size); i++)
            usleep(50000);
        if (stat("/data", &st) || !st.st_size)
            return -1;
        int status;
        if (kill(pid, attempt == 1 ? SIGKILL : SIGTERM) || waitpid(pid, &status, 0) != pid)
            return -1;
        if (attempt == 1) {
            if (!WIFSIGNALED(status) || WTERMSIG(status) != SIGKILL || unlink("/data"))
                return -1;
            puts("collector: signal 9, restarting once");
        } else if (status != 0) {
            return -1;
        }
    }
    close(master);
    puts("collector: new sample after restart, clean stop");
    return 0;
}

int main(void)
{
    if (getpid() != 1)
        return 1;
    setbuf(stdout, NULL);
    if (mount("proc", "/proc", "proc", 0, NULL) < 0) {
        perror("mount proc");
    } else {
        pid_t child = fork();
        if (child == 0) {
            execl("/uptime", "uptime", (char *)NULL);
            perror("exec uptime");
            _exit(1);
        }
        int status;
        if (child > 0 && waitpid(child, &status, 0) == child && status == 0) {
            puts("uptime exited successfully");
            if (service_test())
                puts("collector experiment failed");
        }
    }
    reboot(RB_POWER_OFF);
    return 1;
}
