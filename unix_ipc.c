// Non-blocking background Unix domain socket worker for HEMOCORE (/run/hemocore.sock).
// Eliminates all UI-thread blocking and subprocess spawning during 60-144Hz slider/canvas drags.
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define SOCK_PATH "/run/hemocore.sock"
#define MAX_MSG   8192
#define NUM_SLOTS 5

static pthread_once_t g_once = PTHREAD_ONCE_INIT;
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cv = PTHREAD_COND_INITIALIZER;

typedef struct {
    char buf[MAX_MSG];
    size_t len;
    int dirty;
} cmd_slot_t;

// 0 = fan mode/pct, 1 = fan curve, 2 = rgb, 3 = profile/preset/misc
static cmd_slot_t g_slots[NUM_SLOTS];
static char g_status[MAX_MSG];
static size_t g_status_len = 0;

static int unix_exchange(const char *req, size_t req_len, char *resp, size_t resp_cap) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 600000; // 600ms timeout
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }

    size_t sent = 0;
    while (sent < req_len) {
        ssize_t n = send(fd, req + sent, req_len - sent, MSG_NOSIGNAL);
        if (n <= 0) {
            close(fd);
            return -1;
        }
        sent += (size_t)n;
    }
    if (req_len == 0 || req[req_len - 1] != '\n') {
        if (send(fd, "\n", 1, MSG_NOSIGNAL) <= 0) {
            close(fd);
            return -1;
        }
    }

    size_t got = 0;
    while (got + 1 < resp_cap) {
        ssize_t n = recv(fd, resp + got, resp_cap - 1 - got, 0);
        if (n <= 0) break;
        got += (size_t)n;
        if (memchr(resp, '\n', got) != NULL) break;
    }
    resp[got] = '\0';
    close(fd);
    return (int)got;
}

static void *worker_main(void *arg) {
    (void)arg;
    const char *poll_req = "{\"cmd\":\"get_status\",\"args\":{}}\n";
    char local_req[MAX_MSG];
    char local_resp[MAX_MSG];

    // Initial immediate status fetch
    int n0 = unix_exchange(poll_req, strlen(poll_req), local_resp, sizeof(local_resp));
    pthread_mutex_lock(&g_mu);
    if (n0 > 0) {
        memcpy(g_status, local_resp, (size_t)n0 + 1);
        g_status_len = (size_t)n0;
    }
    pthread_mutex_unlock(&g_mu);

    for (;;) {
        int did_work = 0;
        for (int s = 0; s < NUM_SLOTS; s++) {
            size_t len = 0;
            pthread_mutex_lock(&g_mu);
            if (g_slots[s].dirty) {
                len = g_slots[s].len;
                memcpy(local_req, g_slots[s].buf, len);
                g_slots[s].dirty = 0;
            }
            pthread_mutex_unlock(&g_mu);

            if (len > 0) {
                (void)unix_exchange(local_req, len, local_resp, sizeof(local_resp));
                did_work = 1;
            }
        }

        // Poll fresh status either after commands or every ~650ms
        int n = unix_exchange(poll_req, strlen(poll_req), local_resp, sizeof(local_resp));
        pthread_mutex_lock(&g_mu);
        if (n > 0) {
            memcpy(g_status, local_resp, (size_t)n + 1);
            g_status_len = (size_t)n;
        } else {
            g_status[0] = '\0';
            g_status_len = 0;
        }

        if (!did_work) {
            int any_dirty = 0;
            for (int s = 0; s < NUM_SLOTS; s++) {
                if (g_slots[s].dirty) any_dirty = 1;
            }
            if (!any_dirty) {
                struct timespec ts;
                clock_gettime(CLOCK_REALTIME, &ts);
                ts.tv_nsec += 650000000L; // 650ms
                if (ts.tv_nsec >= 1000000000L) {
                    ts.tv_sec += 1;
                    ts.tv_nsec -= 1000000000L;
                }
                pthread_cond_timedwait(&g_cv, &g_mu, &ts);
            }
        }
        pthread_mutex_unlock(&g_mu);
    }
    return NULL;
}

static void start_worker(void) {
    pthread_t th;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&th, &attr, worker_main, NULL) == 0) {
        // Give initial status poll up to 25ms on startup so first frame already has live data
        usleep(25000);
    }
    pthread_attr_destroy(&attr);
}

// Blood slice [u8] passes (const uint8_t *ptr, size_t len)
int32_t hc_ipc_fire(int32_t slot, const uint8_t *ptr, size_t len) {
    pthread_once(&g_once, start_worker);
    if (!ptr || len == 0 || len >= MAX_MSG - 2) return -1;
    int idx = (slot >= 0 && slot < NUM_SLOTS) ? slot : (NUM_SLOTS - 1);
    pthread_mutex_lock(&g_mu);
    if (!g_status_len) { pthread_mutex_unlock(&g_mu); return -1; }
    memcpy(g_slots[idx].buf, ptr, len);
    g_slots[idx].buf[len] = '\n';
    g_slots[idx].buf[len + 1] = '\0';
    g_slots[idx].len = len + 1;
    g_slots[idx].dirty = 1;
    pthread_cond_signal(&g_cv);
    pthread_mutex_unlock(&g_mu);
    return 0;
}

// Blood mut [u8] passes (uint8_t *out, size_t cap); returns byte length copied (0 if offline)
int32_t hc_ipc_latest_status(uint8_t *out, size_t cap) {
    pthread_once(&g_once, start_worker);
    if (!out || cap == 0) return 0;
    int32_t n = 0;
    pthread_mutex_lock(&g_mu);
    if (g_status_len > 0 && g_status_len < cap) {
        memcpy(out, g_status, g_status_len);
        n = (int32_t)g_status_len;
    }
    pthread_mutex_unlock(&g_mu);
    return n;
}
