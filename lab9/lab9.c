/*
Questions to answer at top of client.c:
(You should not need to change the code in client.c)

1. What is the address of the server it is trying to connect to (IP address and port number).
127.0.0.1:8000

2. Is it UDP or TCP? How do you know?
TCP because of SOCK_STREAM

3. The client is going to send some data to the server. Where does it get this data from? How can
you tell in the code?
It gets the data from STDIN_FILENO. Whatever the user types it sends.
 can tell from the while(num_read = ...) line.

4. How does the client program end? How can you tell that in the code?
The client program ends when it send empty num_read.
if (write(sfd, buf, num_read) != num_read) {
This line checks to see it if is not empty.

*/

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8000
#define BUF_SIZE 64
#define ADDR "127.0.0.1"

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

int main() {
  struct sockaddr_in addr;
  int sfd;
  ssize_t num_read;
  char buf[BUF_SIZE];

  sfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sfd == -1) {
    handle_error("socket");
  }

  memset(&addr, 0, sizeof(struct sockaddr_in));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(PORT);
  if (inet_pton(AF_INET, ADDR, &addr.sin_addr) <= 0) {
    handle_error("inet_pton");
  }

  int res = connect(sfd, (struct sockaddr *)&addr, sizeof(struct sockaddr_in));
  if (res == -1) {
    handle_error("connect");
  }

  while ((num_read = read(STDIN_FILENO, buf, BUF_SIZE)) > 1) {
    if (write(sfd, buf, num_read) != num_read) {
      handle_error("write");
    }
    printf("Just sent %zd bytes.\n", num_read);
  }

  if (num_read == -1) {
    handle_error("read");
  }

  close(sfd);
  exit(EXIT_SUCCESS);
}
#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 64
#define PORT 8000
#define LISTEN_BACKLOG 32

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

// Shared counters for: total # messages, and counter of clients (used for
// assigning client IDs)
int total_message_count = 0;
int client_id_counter = 1;

// Mutexs to protect above global state.
pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t client_id_mutex = PTHREAD_MUTEX_INITIALIZER;

struct client_info {
  int cfd;
  int client_id;
};

void *handle_client(void *arg) {
  struct client_info *client = (struct client_info *)arg;

  // TODO: print the message received from client
  // TODO: increase total_message_count per message
  printf("New client created! ID %d on socket FD %d\n", client->client_id, client->cfd);

  char buf[BUF_SIZE];

  for (;;) {
    ssize_t valread = read(client->cfd, buf, BUF_SIZE - 1);
    if (valread > 0) {
      buf[valread] = '\0';
      pthread_mutex_lock(&count_mutex);
      printf("Msg #   %d; Client ID %d: %s", total_message_count, client->client_id, buf);
      total_message_count++;
      pthread_mutex_unlock(&count_mutex);
    } else {
      printf("Ending thread for client %d\n", client->client_id);
      close(client->cfd);
      free(client);
      return NULL;
    }
  }
  return NULL;
}

int main() {
  struct sockaddr_in addr;
  int sfd;
  socklen_t addrlen = sizeof(addr);

  sfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sfd == -1) {
    handle_error("socket");
  }

  memset(&addr, 0, sizeof(struct sockaddr_in));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(PORT);
  addr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(sfd, (struct sockaddr *)&addr, sizeof(struct sockaddr_in)) == -1) {
    handle_error("bind");
  }

  if (listen(sfd, LISTEN_BACKLOG) == -1) {
    handle_error("listen");
  }

  for (;;) {
    // TODO: create a new thread when a new connection is encountered
    // TODO: call handle_client() when launching a new thread, and provide
    // client_info

    int new_socket = accept(sfd, (struct sockaddr *)&addr, &addrlen);
    if (new_socket == -1) {
      handle_error("accept");
    }

    pthread_t thread_id;

    struct client_info *args = malloc(sizeof(struct client_info));
    args->cfd = new_socket;
    pthread_mutex_lock(&client_id_mutex);
    args->client_id = client_id_counter;
    client_id_counter++;
    pthread_mutex_unlock(&client_id_mutex);

    pthread_create(&thread_id, NULL, handle_client, (void *)args);
    pthread_detach(thread_id);
  }

  if (close(sfd) == -1) {
    handle_error("close");
  }

  return 0;
}
