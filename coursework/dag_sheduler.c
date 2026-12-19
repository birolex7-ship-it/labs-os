#define _POSIX_C_SOURCE 200809L

#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

#define MAX_FILE 16384
#define MAX_JOBS 32
#define MAX_NAME 64
#define MAX_COMMAND 512
#define MAX_DEPS 32

typedef struct {
    char name[MAX_NAME];
    char command[MAX_COMMAND];
    char dep_names[MAX_DEPS][MAX_NAME];
    int deps[MAX_DEPS];
    int dep_count;
    int command_set;
    int depends_set;
} job_t;

job_t jobs[MAX_JOBS];
int job_count = 0;

void str_copy(char *dest, const char *src, size_t size) {
    if (size == 0) {
        return;
    }
    strncpy(dest, src, size - 1);
    dest[size - 1] = '\0';
}

void print_error(const char *msg) {
    write(STDERR_FILENO, msg, strlen(msg));
}

void trim(char *str) {
    size_t start = 0;
    size_t len = strlen(str);
    size_t i;

    while (start < len &&
           (str[start] == ' ' || str[start] == '\t' || str[start] == '\r')) {
        start++;
    }
    while (len > start &&
           (str[len - 1] == ' ' || str[len - 1] == '\t' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
    if (start > 0) {
        i = 0;
        while (str[start + i] != '\0') {
            str[i] = str[start + i];
            i++;
        }
        str[i] = '\0';
    }
}

int find_job(const char *name) {
    int i;
    for (i = 0; i < job_count; i++) {
        if (strcmp(jobs[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int add_job(const char *name) {
    int i;
    size_t len = strlen(name);
    if (job_count >= MAX_JOBS || len == 0 || len >= MAX_NAME) {
        return -1;
    }
    if (find_job(name) != -1) {
        return -1;
    }
    i = job_count++;
    str_copy(jobs[i].name, name, MAX_NAME);
    jobs[i].command[0] = '\0';
    jobs[i].dep_count = 0;
    jobs[i].command_set = 0;
    jobs[i].depends_set = 0;
    return i;
}

int add_dependency(int job, const char *name) {
    int i;
    size_t len = strlen(name);
    if (len == 0) {
        return 0;
    }
    if (jobs[job].dep_count >= MAX_DEPS || len >= MAX_NAME) {
        return -1;
    }
    for (i = 0; i < jobs[job].dep_count; i++) {
        if (strcmp(jobs[job].dep_names[i], name) == 0) {
            return -1;
        }
    }
    str_copy(jobs[job].dep_names[jobs[job].dep_count], name, MAX_NAME);
    jobs[job].dep_count++;
    return 0;
}

int parse_dependencies(int job, char *value) {
    char *token = value;
    char *comma;
    int has_comma;

    if (strlen(value) == 0) {
        return -1;
    }

    while (1) {
        comma = token;
        while (*comma != '\0' && *comma != ',') {
            comma++;
        }

        has_comma = (*comma == ',');
        if (has_comma) {
            *comma = '\0';
        }

        trim(token);
        if (strlen(token) == 0 || add_dependency(job, token) == -1) {
            return -1;
        }

        if (!has_comma) {
            break;
        }

        token = comma + 1;
        if (*token == '\0') {
            return -1;
        }
    }

    return 0;
}

int parse_config(char *data) {
    char *line = data;
    char *next;
    char *equal;
    char *value;
    int current_job = -1;
    int i;
    size_t length;

    while (*line != '\0') {
        next = line;
        while (*next != '\0' && *next != '\n') {
            next++;
        }
        if (*next == '\n') {
            *next = '\0';
            next++;
        } else {
            next = line + strlen(line);
        }

        trim(line);
        length = strlen(line);

        if (length > 0 && line[0] != '#' && line[0] != ';') {
            if (line[0] == '[' && line[length - 1] == ']') {
                line[length - 1] = '\0';
                trim(line + 1);
                current_job = add_job(line + 1);
                if (current_job == -1) {
                    return -1;
                }
            } else {
                if (current_job == -1) {
                    return -1;
                }
                equal = line;
                while (*equal != '\0' && *equal != '=') {
                    equal++;
                }
                if (*equal != '=') {
                    return -1;
                }
                *equal = '\0';
                value = equal + 1;
                trim(line);
                trim(value);

                if (strcmp(line, "command") == 0) {
                    size_t val_len = strlen(value);
                    if (jobs[current_job].command_set || val_len == 0 ||
                        val_len >= MAX_COMMAND) {
                        return -1;
                    }
                    str_copy(jobs[current_job].command, value, MAX_COMMAND);
                    jobs[current_job].command_set = 1;
                } else if (strcmp(line, "depends") == 0) {
                    if (jobs[current_job].depends_set ||
                        parse_dependencies(current_job, value) == -1) {
                        return -1;
                    }
                    jobs[current_job].depends_set = 1;
                } else {
                    return -1;
                }
            }
        }
        line = next;
    }

    if (job_count == 0) {
        return -1;
    }
    for (i = 0; i < job_count; i++) {
        if (!jobs[i].command_set) {
            return -1;
        }
    }
    return 0;
}

int build_graph(void) {
    int i, j, k;
    for (i = 0; i < job_count; i++) {
        for (j = 0; j < jobs[i].dep_count; j++) {
            k = find_job(jobs[i].dep_names[j]);
            if (k == -1 || k == i) {
                return -1;
            }
            jobs[i].deps[j] = k;
        }
    }
    return 0;
}

int check_connected(void) {
    int visited[MAX_JOBS] = {0};
    int queue[MAX_JOBS];
    int head = 0;
    int tail = 0;
    int i, j, current;

    queue[tail++] = 0;
    visited[0] = 1;

    while (head < tail) {
        current = queue[head++];
        for (i = 0; i < job_count; i++) {
            for (j = 0; j < jobs[i].dep_count; j++) {
                if (jobs[i].deps[j] == current && !visited[i]) {
                    visited[i] = 1;
                    queue[tail++] = i;
                }
                if (i == current && !visited[jobs[i].deps[j]]) {
                    visited[jobs[i].deps[j]] = 1;
                    queue[tail++] = jobs[i].deps[j];
                }
            }
        }
    }

    for (i = 0; i < job_count; i++) {
        if (!visited[i]) {
            return -1;
        }
    }
    return 0;
}

int check_dag(int *order) {
    int indegree[MAX_JOBS] = {0};
    int used[MAX_JOBS] = {0};
    int outdegree[MAX_JOBS] = {0};
    int i, j, count = 0;
    int start_count = 0;
    int end_count = 0;
    int current;

    for (i = 0; i < job_count; i++) {
        indegree[i] = jobs[i].dep_count;
        if (indegree[i] == 0) {
            start_count++;
        }
    }

    for (i = 0; i < job_count; i++) {
        for (j = 0; j < jobs[i].dep_count; j++) {
            outdegree[jobs[i].deps[j]]++;
        }
    }

    for (i = 0; i < job_count; i++) {
        if (outdegree[i] == 0) {
            end_count++;
        }
    }

    if (start_count == 0 || end_count == 0) {
        return -1;
    }

    while (count < job_count) {
        current = -1;
        for (i = 0; i < job_count; i++) {
            if (!used[i] && indegree[i] == 0) {
                current = i;
                break;
            }
        }
        if (current == -1) {
            return -1;
        }

        used[current] = 1;
        order[count++] = current;

        for (i = 0; i < job_count; i++) {
            for (j = 0; j < jobs[i].dep_count; j++) {
                if (jobs[i].deps[j] == current) {
                    indegree[i]--;
                }
            }
        }
    }
    return 0;
}

int run_job(int index) {
    pid_t pid;
    int status;

    pid = fork();
    if (pid == -1) {
        print_error("error: fork failed\n");
        return -1;
    }

    if (pid == 0) {
        if (setpgid(0, 0) == -1) {
            print_error("error: setpgid failed\n");
            _exit(127);
        }
        execl("/bin/sh", "sh", "-c", jobs[index].command, (char *)NULL);
        print_error("error: execl failed\n");
        _exit(127);
    }

    if (waitpid(pid, &status, 0) == -1) {
        kill(-pid, SIGTERM);
        print_error("error: waitpid failed\n");
        return -1;
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        kill(-pid, SIGTERM);
        print_error("error: job failed, DAG execution stopped\n");
        return -1;
    }
    return 0;
}

int main(int argc, char **argv) {
    int fd;
    int bytes;
    int total = 0;
    char buffer[MAX_FILE];
    int order[MAX_JOBS];
    int i;

    if (argc != 2) {
        print_error("error: usage: ./scheduler config.ini\n");
        return 1;
    }

    fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        print_error("error: open failed\n");
        return 1;
    }

    while ((bytes = read(fd, buffer + total, MAX_FILE - total - 1)) > 0) {
        total += bytes;
        if (total >= MAX_FILE - 1) {
            close(fd);
            print_error("error: configuration file is too large\n");
            return 1;
        }
    }
    if (bytes < 0) {
        close(fd);
        print_error("error: read failed\n");
        return 1;
    }
    close(fd);
    buffer[total] = '\0';

    if (parse_config(buffer) == -1) {
        print_error("error: invalid configuration file\n");
        return 1;
    }

    if (build_graph() == -1) {
        print_error("error: invalid job dependency\n");
        return 1;
    }

    if (check_connected() == -1) {
        print_error("error: DAG must contain one connected component\n");
        return 1;
    }

    if (check_dag(order) == -1) {
        print_error("error: DAG contains a cycle or has no start/end jobs\n");
        return 1;
    }

    for (i = 0; i < job_count; i++) {
        if (run_job(order[i]) == -1) {
            return 1;
        }
    }

    return 0;
}
